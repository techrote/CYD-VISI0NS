#include "internal.h"
namespace visions::kernel_scenes {
class Warp final : public Scene {
 public:
  const SceneInfo& info() const override { return infos[2]; }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    if (preset >= kPresetCount) return false;
    horizontal_ = arena.array<int16_t>(kWidth);
    vertical_ = arena.array<int16_t>(kHeight);
    if (!horizontal_ || !vertical_) return false;
    seed_ = seed; phase_ = seed; preset_ = preset;
    FrameContext initial; initial.dt = 0; update(initial);
    return true;
  }
  void update(const FrameContext& frame) override {
    phase_ += advance(frame.dt, 0.048);
    const double detail = 1.8 + 5.2 * control(frame.params.y);
    x_step_ = kernels::phaseFromTurns(detail / kWidth);
    y_step_ = kernels::phaseFromTurns(detail * (preset_ == 2 ? 1.0 : 0.83) / kHeight);
    strength_ = 5000 + static_cast<int>(control(frame.params.x) * 47000);
    kernels::sineLineUnrolled(horizontal_, kWidth, phase_, kernels::phaseFromTurns(detail * 0.71 / kWidth));
    kernels::sineLineUnrolled(vertical_, kHeight, 0u - phase_ * 2u, kernels::phaseFromTurns(detail * 0.63 / kHeight));
  }
  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& render) const override {
    uint32_t u = uint32_t(x) * x_step_ + uint32_t(int(vertical_[y]) * strength_);
    const uint32_t v0 = uint32_t(y) * y_step_;
    for (int i = 0; i < count; ++i, u += x_step_) {
      const uint32_t v = v0 + uint32_t(int(horizontal_[x + i]) * strength_);
      const int a = kernels::sineQ15(u + uint32_t(int(kernels::sineQ15(v + phase_)) * (strength_ / 2)));
      const int b = kernels::sineQ15(v - uint32_t(int(kernels::sineQ15(u - phase_)) * (strength_ / 2)));
      int index;
      if (preset_ == 0) {
        const uint32_t marble = u * 2u + v + uint32_t(a + b) * 16000u;
        index = 128 + kernels::sineQ15(marble) / 258;
      } else if (preset_ == 1) {
        const int lens = std::abs(a + b);
        index = 250 - lens / 258;
        index += kernels::sineQ15(u - v + phase_) / 2048;
      } else {
        const int weave = a * b / 32768;
        index = 128 + weave / 384 + kernels::sineQ15(u - v) / 1024;
      }
      dst[i] = render.palette[kernels::saturate8(index)];
    }
  }
  uint64_t stateHash() const override {
    uint64_t h = stateWords(phase_, seed_, preset_);
    const uint32_t words[] = {x_step_, y_step_, static_cast<uint32_t>(strength_)};
    h = hashBytes(words, sizeof(words), h);
    h = hashBytes(horizontal_, kWidth * sizeof(int16_t), h);
    return hashBytes(vertical_, kHeight * sizeof(int16_t), h);
  }
 private:
  int16_t* horizontal_ = nullptr;
  int16_t* vertical_ = nullptr;
  uint32_t phase_ = 0, seed_ = 0, x_step_ = 0, y_step_ = 0;
  unsigned preset_ = 0;
  int strength_ = 0;
};
Scene* makeWarp() { return new (std::nothrow) Warp; }
}
