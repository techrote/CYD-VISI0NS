#include "visions/population/common.h"

namespace visions { namespace population {
namespace {
class Attractor final : public Scene {
  uint16_t* exposure_ = nullptr;
  uint8_t* image_ = nullptr;
  float px_ = 0.1f, py_ = 0.1f;
  uint32_t phase_ = 0;
  unsigned preset_ = 0;
  void accumulate(unsigned points, float drift) {
    static constexpr float coefficients[3][4] = {
      {-2.0f, -2.0f, -1.2f, 2.0f},
      {1.4f, -2.3f, 2.4f, -2.1f},
      {2.01f, -2.53f, 1.61f, -0.33f}
    };
    const float* q = coefficients[preset_];
    const float a = q[0] + float(sine(phase_)) * (drift / 320000.0f);
    const float b = q[1], c = q[2], d = q[3];
    auto osc = [](float v) { return float(sine(uint32_t(int32_t(v * 10430.378f)))) / 32768.0f; };
    for (unsigned i = 0; i < points; ++i) {
      const float nx = osc(a * py_) - osc(b * px_ + 1.57079632679f);
      const float ny = osc(c * px_) - osc(d * py_ + 1.57079632679f);
      px_ = nx; py_ = ny;
      const int x = int(79.5f + nx * 36.5f), y = int(59.5f + ny * 27.0f);
      if (unsigned(x) < 160u && unsigned(y) < 120u) {
        uint16_t& value = exposure_[y * 160 + x];
        value = uint16_t(std::min(65535u, unsigned(value) + 24u));
      }
    }
  }
 public:
  const SceneInfo& info() const override { return kInfo[AttractorIndex]; }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    exposure_ = arena.array<uint16_t>(19200); image_ = arena.array<uint8_t>(19200);
    if (!exposure_ || !image_) return false;
    preset_ = preset % 3; phase_ = mix(seed) & 65535u;
    px_ = 0.03f + float(seed & 255u) / 1000.0f; py_ = 0.1f;
    FrameContext f;
    for (int i = 0; i < 32; ++i) update(f);
    return true;
  }
  void update(const FrameContext& f) override {
    phase_ += 13u;
    for (int i = 0; i < 19200; ++i) if (exposure_[i]) exposure_[i] = uint16_t(exposure_[i] - 1u - exposure_[i] / 48u);
    accumulate(384u + unsigned(unit(f.params.x) * 1664.0f), unit(f.params.y));
    // A bounded photographic shoulder preserves dense filaments instead of
    // clipping them to white. The accumulation itself retains 16-bit range.
    for (int i = 0; i < 19200; ++i) image_[i] = uint8_t(unsigned(exposure_[i]) * 236u / (unsigned(exposure_[i]) + 330u));
  }
  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& r) const override {
    for (int k = 0; k < count; ++k) {
      const unsigned light = sample2(image_, x + k, y);
      dst[k] = dim565(r.palette[light], std::min(255u, light * 3u));
    }
  }
  uint64_t stateHash() const override {
    uint64_t h = hashBytes(exposure_, 38400);
    h = hashBytes(&px_, sizeof(px_), h); h = hashBytes(&py_, sizeof(py_), h);
    return hashWord(h, phase_);
  }
  bool contentBounds(ContentBounds& out) const override {
    // Both trigonometric differences are in [-2,2]. Mapped field samples lie
    // in x=6..152/y=5..113; include reconstruction's neighbouring half pixels.
    out = {8, 6, 304, 226};
    return true;
  }
};
}
Scene* makeAttractor() { return new(std::nothrow) Attractor; }
}} // namespace visions::population
