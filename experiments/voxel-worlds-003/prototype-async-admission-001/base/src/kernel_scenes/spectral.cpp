#include "internal.h"
namespace visions::kernel_scenes {
class Spectral final : public Scene {
  static constexpr int Modes = 6;
 public:
  const SceneInfo& info() const override { return infos[3]; }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    if (preset >= kPresetCount) return false;
    horizontal_ = arena.array<int16_t>(Modes * kWidth);
    vertical_ = arena.array<int16_t>(Modes * kHeight);
    if (!horizontal_ || !vertical_) return false;
    seed_ = seed; phase_ = seed; preset_ = preset;
    for (int mode = 0; mode < Modes; ++mode) phase_modes_[mode] = seed + uint32_t(mode) * 715827883u;
    FrameContext initial; initial.dt = 0; update(initial);
    return true;
  }
  void update(const FrameContext& frame) override {
    phase_ += advance(frame.dt, 0.025);
    color_offset_ = 150u + static_cast<unsigned>(32767 + kernels::sineQ15(phase_)) * 70u / 65534u;
    const double tension = 0.7 + control(frame.params.x) * 1.3;
    width_ = 20 + static_cast<int>(control(frame.params.y) * 130.0f);
    static constexpr unsigned mx[3][Modes] = {{1,3,2,5,4,7},{2,4,6,3,5,8},{1,2,3,5,8,13}};
    static constexpr unsigned my[3][Modes] = {{3,1,4,2,5,3},{4,2,3,6,8,5},{2,3,5,8,13,1}};
    for (int mode = 0; mode < Modes; ++mode) {
      phase_modes_[mode] += advance(frame.dt, 0.023 + mode * 0.0083);
      const int amplitude = 19000 + kernels::sineQ15(phase_modes_[mode]) / 3;
      const uint32_t x_step = kernels::phaseFromTurns(mx[preset_][mode] * tension * 0.5 / (kWidth - 1));
      const uint32_t y_step = kernels::phaseFromTurns(my[preset_][mode] * tension * 0.5 / (kHeight - 1));
      const uint32_t x_phase = 0x40000000u + (preset_ == 2 ? phase_modes_[mode] : 0u);
      kernels::sineLineUnrolled(horizontal_ + mode * kWidth, kWidth, x_phase, x_step);
      uint32_t p = 0x40000000u;
      const int sign = mode & 1 ? -1 : 1;
      for (int y = 0; y < kHeight; ++y, p += y_step)
        vertical_[mode * kHeight + y] = static_cast<int16_t>(int(kernels::sineQ15(p)) * amplitude / 32768 * sign);
    }
  }
  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& render) const override {
    int row_modes[Modes];
    for (int mode = 0; mode < Modes; ++mode) row_modes[mode] = vertical_[mode * kHeight + y];
    for (int i = 0; i < count; ++i) {
      int field = 0;
      for (int mode = 0; mode < Modes; ++mode)
        field += int(horizontal_[mode * kWidth + x + i]) * row_modes[mode] / 32768;
      const int magnitude = std::abs(field);
      const unsigned ridge = static_cast<unsigned>(std::max(0, 256 - magnitude / width_));
      const unsigned gain = 12u + (ridge * ridge * 244u) / 65536u;
      const unsigned color = std::min(250u, color_offset_ + unsigned(magnitude / 1536));
      const uint16_t tint = render.palette[color];
      dst[i] = kernels::scale565(tint, gain);
      // Broad continuous core avoids a subpixel-width white threshold that
      // shimmered between adjacent raster samples in the first preview.
      const unsigned white = ridge * ridge * ridge * 96u / 16777216u;
      dst[i] = kernels::blend565(dst[i], 0xffffu, white);
    }
  }
  uint64_t stateHash() const override {
    uint64_t h = stateWords(phase_, seed_, preset_);
    h = hashBytes(phase_modes_, sizeof(phase_modes_), h);
    h = hashBytes(&width_, sizeof(width_), h);
    h = hashBytes(&color_offset_, sizeof(color_offset_), h);
    h = hashBytes(horizontal_, Modes * kWidth * sizeof(int16_t), h);
    return hashBytes(vertical_, Modes * kHeight * sizeof(int16_t), h);
  }
 private:
  int16_t* horizontal_ = nullptr;
  int16_t* vertical_ = nullptr;
  uint32_t phase_ = 0, seed_ = 0, phase_modes_[Modes] = {};
  unsigned preset_ = 0, color_offset_ = 0;
  int width_ = 0;
};
Scene* makeSpectral() { return new (std::nothrow) Spectral; }
}
