#include "internal.h"
namespace visions::kernel_scenes {
class Interference final : public Scene {
  static constexpr int W = 81, H = 61, N = W * H;
 public:
  const SceneInfo& info() const override { return infos[1]; }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    if (preset >= kPresetCount) return false;
    maps_ = arena.array<uint16_t>(5 * N);
    field_ = arena.array<uint8_t>(N);
    if (!maps_ || !field_) return false;
    seed_ = seed; phase_ = seed; slow_phase_ = seed / 3u; preset_ = preset;
    sources_ = preset == 0 ? 3 : (preset == 1 ? 5 : 2);
    std::fill_n(source_phases_, 5, 0u);
    uint32_t rng = seed;
    for (int source = 0; source < sources_; ++source) {
      source_phases_[source] = seed + uint32_t(source) * 679093861u;
      double sx, sy;
      if (preset == 2) { sx = 142.0; sy = 90.0 + source * 60.0; }
      else {
        const double angle = kernels::kTau * source / sources_ - kernels::kTau / 4;
        sx = 160.0 + std::cos(angle) * (preset == 1 ? 84.0 : 68.0);
        sy = 120.0 + std::sin(angle) * (preset == 1 ? 72.0 : 60.0);
      }
      sx += int(random32(rng) % 7) - 3; sy += int(random32(rng) % 7) - 3;
      for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        const double dx = x * 4.0 - sx, dy = y * 4.0 - sy;
        maps_[source * N + y * W + x] = static_cast<uint16_t>(std::lround(std::sqrt(dx * dx + dy * dy) * 128.0));
      }
    }
    FrameContext initial; initial.dt = 0; update(initial);
    return true;
  }
  void update(const FrameContext& frame) override {
    phase_ += advance(frame.dt, 0.18);
    slow_phase_ += advance(frame.dt, 0.06);
    const double frequency = 0.012 + 0.032 * control(frame.params.x);
    const uint32_t scale = static_cast<uint32_t>(frequency * 33554432.0);
    contrast_ = 192 + static_cast<int>(control(frame.params.y) * 320);
    // Fourth-order inverse tent-filter response, evaluated once per update.
    // The radial waves share one spatial frequency; this compensates much of
    // bilinear amplitude loss without introducing higher-frequency samples.
    const double omega = kernels::kTau * frequency * 4.0;
    const double omega2 = omega * omega;
    const int gain_q12 = static_cast<int>(std::lround(4096.0 * (1.0 + omega2 / 12.0 + omega2 * omega2 / 240.0)));
    contrast_gain_ = contrast_ * gain_q12;
    int amplitudes[5];
    for (int source = 0; source < sources_; ++source) {
      amplitudes[source] = 192 + kernels::sineQ15(slow_phase_ + uint32_t(source) * 858993459u) / 512;
      source_phases_[source] += advance(frame.dt, 0.18 * double(source + 3) / 3.0);
    }
    for (int i = 0; i < N; ++i) {
      int total = 0;
      for (int source = 0; source < sources_; ++source)
        total += kernels::sineQ15(uint32_t(maps_[source * N + i]) * scale - source_phases_[source]) * amplitudes[source];
      // Worst sum <=5*32767*256, safely in int32. Divide before contrast.
      const int amplitude = total / (sources_ * 256);
      // Preserve the signed, approximately band-limited wave sum on the
      // coarse grid. Contrast, clipping and rectification occur AFTER full
      // resolution reconstruction, keeping sub-grid nodal crossings intact.
      field_[i] = kernels::saturate8(128 + amplitude / 256);
    }
  }
  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& render) const override {
    kernels::Bilinear8Row reconstructed(field_, W, H, y * 64);
    for (int i = 0; i < count; ++i) {
      const int wave = int(reconstructed.sample((x + i) * 64)) - 128;
      int index = 128 + wave * contrast_gain_ / 524288;
      if (preset_ == 1) index = 24 + std::abs(index - 128) * 2;
      dst[i] = render.palette[kernels::saturate8(index)];
    }
  }
  uint64_t stateHash() const override {
    uint64_t h = hashBytes(&slow_phase_, sizeof(slow_phase_), stateWords(phase_, seed_, preset_));
    h = hashBytes(source_phases_, sizeof(source_phases_), h);
    h = hashBytes(maps_, 5 * N * sizeof(uint16_t), h);
    h = hashBytes(&contrast_, sizeof(contrast_), h);
    h = hashBytes(&contrast_gain_, sizeof(contrast_gain_), h);
    return hashBytes(field_, N, h);
  }
 private:
  uint16_t* maps_ = nullptr;
  uint8_t* field_ = nullptr;
  uint32_t phase_ = 0, seed_ = 0, slow_phase_ = 0, source_phases_[5] = {};
  unsigned preset_ = 0;
  int sources_ = 0, contrast_ = 0, contrast_gain_ = 0;
};
Scene* makeInterference() { return new (std::nothrow) Interference; }
}
