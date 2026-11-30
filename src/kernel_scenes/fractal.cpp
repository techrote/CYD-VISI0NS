#include "internal.h"
#include "visions/kernels/fractal.h"
namespace visions::kernel_scenes {
class Fractal final : public Scene {
  static constexpr int W = 160, H = 120, RowsPerStep = 12;
 public:
  const SceneInfo& info() const override { return infos[4]; }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    if (preset >= kPresetCount) return false;
    fields_ = arena.array<uint8_t>(3 * W * H);
    if (!fields_) return false;
    seed_ = seed; phase_ = seed; preset_ = preset;
    previous_ = 0; active_ = 1; pending_ = 2; pending_row_ = 0; completed_ = 0; blend_ = 0;
    begin({0.5f, 0.5f});
    // Fully seed the first completed image; transition instrumentation includes it.
    computeRows(fields_, 0, H);
    std::memcpy(fields_ + W * H, fields_, W * H);
    return true;
  }
  void update(const FrameContext& frame) override {
    phase_ += advance(frame.dt, 0.004);
    if (pending_row_ == 0) begin(frame.params);
    uint8_t* pending = fields_ + pending_ * W * H;
    computeRows(pending, pending_row_, std::min(H, pending_row_ + RowsPerStep));
    pending_row_ += RowsPerStep;
    if (pending_row_ >= H) {
      previous_ = active_;
      active_ = pending_;
      pending_ = 3 - previous_ - active_;
      pending_row_ = 0;
      blend_ = 0;
      ++completed_;
    } else blend_ = static_cast<unsigned>(pending_row_) * 255u / H;
  }
  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& render) const override {
    const uint8_t* complete = fields_ + active_ * W * H;
    const uint8_t* previous = fields_ + previous_ * W * H;
    kernels::Bilinear8Row current_row(complete, W, H, y * 128);
    kernels::Bilinear8Row previous_row(previous, W, H, y * 128);
    for (int i = 0; i < count; ++i) {
      const unsigned index = current_row.sample((x + i) * 128);
      const unsigned old_index = previous_row.sample((x + i) * 128);
      const uint16_t a = old_index ? kernels::scale565(render.palette[old_index], std::min(256u, old_index * 8u)) : 0;
      const uint16_t b = index ? kernels::scale565(render.palette[index], std::min(256u, index * 8u)) : 0;
      dst[i] = kernels::blend565(a, b, blend_);
    }
  }
  uint64_t stateHash() const override {
    uint64_t h = stateWords(phase_, seed_, preset_);
    const uint32_t words[] = {static_cast<uint32_t>(previous_), static_cast<uint32_t>(active_), static_cast<uint32_t>(pending_), static_cast<uint32_t>(pending_row_), completed_, static_cast<uint32_t>(iterations_), blend_};
    h = hashBytes(words, sizeof(words), h);
    const float parameters[] = {c_real_, c_imag_, scale_};
    h = hashBytes(parameters, sizeof(parameters), h);
    return hashBytes(fields_, 3 * W * H, h);
  }
 private:
  void begin(Parameters parameters) {
    const float breath = kernels::sineFloat(phase_);
    const float turn = kernels::sineFloat(phase_ + 0x40000000u);
    if (preset_ == 0) { c_real_ = -0.745f + 0.018f * breath; c_imag_ = 0.186f + 0.012f * turn; }
    else if (preset_ == 1) { c_real_ = -0.4f + 0.028f * breath; c_imag_ = 0.603f + 0.022f * turn; }
    else { c_real_ = -0.785f + 0.012f * breath; c_imag_ = 0.148f + 0.012f * turn; }
    scale_ = 0.58f + (1.0f - control(parameters.x)) * 1.18f;
    iterations_ = 32 + static_cast<int>(control(parameters.y) * 64.0f);
  }
  void computeRows(uint8_t* output, int first, int end) const {
    for (int y = first; y < end; ++y) {
      const float zy0 = ((float(y) + 0.5f) / float(H) * 2.0f - 1.0f) * scale_;
      for (int x = 0; x < W; ++x) {
        const float zx = ((float(x) + 0.5f) / float(W) * 2.0f - 1.0f) * scale_ * (4.0f / 3.0f);
        const auto sample = kernels::juliaFloat(zx, zy0, c_real_, c_imag_, static_cast<unsigned>(iterations_));
        if (sample.iterations == static_cast<unsigned>(iterations_)) output[y * W + x] = 0;
        else {
          // Interpolated log-log correction removes seven-code escape bands
          // without calling transcendental functions in the inner loop.
          const unsigned contour = static_cast<unsigned>(std::max(0.0f, 1.0f - std::min(1.0f, sample.orbit_trap)) * 31.0f);
          const int smooth = int(sample.iterations) * 256 + kernels::escapeCorrectionQ8(sample.magnitude_squared);
          const unsigned band = 22u + (static_cast<unsigned>(std::max(0, smooth * 7 / 256)) + contour * (preset_ + 1u)) % 228u;
          output[y * W + x] = static_cast<uint8_t>(band);
        }
      }
    }
  }
  uint8_t* fields_ = nullptr;
  uint32_t phase_ = 0, seed_ = 0, completed_ = 0;
  unsigned preset_ = 0, blend_ = 0;
  int previous_ = 0, active_ = 1, pending_ = 2, pending_row_ = 0, iterations_ = 0;
  float c_real_ = 0, c_imag_ = 0, scale_ = 1;
};
Scene* makeFractal() { return new (std::nothrow) Fractal; }
}
