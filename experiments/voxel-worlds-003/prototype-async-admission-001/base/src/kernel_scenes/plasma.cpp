#include "internal.h"
namespace visions::kernel_scenes {
class Plasma final : public Scene {
 public:
  const SceneInfo& info() const override { return infos[0]; }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    if (preset >= kPresetCount) return false;
    radial_ = arena.array<uint16_t>(160 * 120);
    horizontal_ = arena.array<int16_t>(kWidth);
    vertical_ = arena.array<int16_t>(kHeight);
    if (!radial_ || !horizontal_ || !vertical_) return false;
    seed_ = seed; phase_ = seed; half_phase_ = seed / 2u; third_phase_ = seed / 3u; preset_ = preset;
    for (int y = 0; y < 120; ++y) for (int x = 0; x < 160; ++x) {
      const double dx = x + 0.5, dy = y + 0.5;
      radial_[y * 160 + x] = static_cast<uint16_t>(std::lround(std::sqrt(dx * dx + dy * dy) * 256.0));
    }
    FrameContext initial; initial.dt = 0; update(initial);
    return true;
  }
  void update(const FrameContext& frame) override {
    const double speed = 0.055 + preset_ * 0.013;
    phase_ += advance(frame.dt, speed);
    half_phase_ += advance(frame.dt, speed * 0.5);
    third_phase_ += advance(frame.dt, speed / 3.0);
    const double frequency = 1.5 + 5.0 * control(frame.params.x);
    const double aspect = preset_ == 1 ? 1.41 : (preset_ == 2 ? 0.73 : 1.0);
    const uint32_t sx = kernels::phaseFromTurns(frequency / kWidth);
    const uint32_t sy = kernels::phaseFromTurns(frequency * aspect / kHeight);
    diagonal_step_ = kernels::phaseFromTurns(frequency * 0.65 / kWidth);
    radial_scale_ = static_cast<uint32_t>((frequency * (preset_ == 2 ? 1.8 : 1.1) / kWidth) * 16777216.0);
    fold_ = static_cast<unsigned>(control(frame.params.y) * 192.0f);
    kernels::sineLineUnrolled(horizontal_, kWidth, phase_, sx);
    kernels::sineLineUnrolled(vertical_, kHeight, 0u - phase_ * 2u, sy);
  }
  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& render) const override {
    const int ry = y < 120 ? 119 - y : y - 120;
    const uint16_t* radii = radial_ + ry * 160;
    uint32_t diagonal = uint32_t(x + y) * diagonal_step_ + half_phase_;
    for (int i = 0; i < count; ++i, diagonal += diagonal_step_) {
      const int xx = x + i;
      const int rx = xx < 160 ? 159 - xx : xx - 160;
      const int a = horizontal_[xx] + vertical_[y];
      const int b = kernels::sineQ15(diagonal) + kernels::sineQ15(uint32_t(radii[rx]) * radial_scale_ - phase_);
      int index = 128 + (a + b) / 1024;
      if (preset_ == 1) {
        const uint32_t f = uint32_t(a + b) * (7000u + fold_ * 55u) + third_phase_;
        index = 128 + kernels::sineQ15(f) / 258;
      } else if (preset_ == 2) {
        index += kernels::sineQ15(uint32_t(a - b) * (3000u + fold_ * 25u)) / 1024;
      } else {
        index += (kernels::sineQ15(uint32_t(a + b) * 5000u + phase_) / 512) * int(fold_) / 256;
      }
      dst[i] = render.palette[kernels::saturate8(index)];
    }
  }
  uint64_t stateHash() const override {
    uint64_t h = stateWords(phase_, seed_, preset_);
    const uint32_t p[] = {diagonal_step_, radial_scale_, fold_, half_phase_, third_phase_};
    h = hashBytes(p, sizeof(p), h);
    h = hashBytes(radial_, 160 * 120 * sizeof(uint16_t), h);
    h = hashBytes(horizontal_, sizeof(int16_t) * kWidth, h);
    return hashBytes(vertical_, sizeof(int16_t) * kHeight, h);
  }
 private:
  uint16_t* radial_ = nullptr;
  int16_t* horizontal_ = nullptr;
  int16_t* vertical_ = nullptr;
  uint32_t seed_ = 0, phase_ = 0, half_phase_ = 0, third_phase_ = 0, diagonal_step_ = 0, radial_scale_ = 0;
  unsigned preset_ = 0, fold_ = 0;
};
Scene* makePlasma() { return new (std::nothrow) Plasma; }
}
