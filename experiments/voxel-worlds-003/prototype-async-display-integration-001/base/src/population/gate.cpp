#include "visions/population/common.h"

namespace visions { namespace population {
namespace {
class Gate final : public Scene {
  uint16_t* depth_ = nullptr;
  uint8_t* angle_ = nullptr;
  uint8_t* light_ = nullptr;
  uint32_t phase_ = 0, seed_ = 0;
  unsigned preset_ = 0;
  int twist_ = 0;
 public:
  const SceneInfo& info() const override { return kInfo[GateIndex]; }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    depth_ = arena.array<uint16_t>(19200);
    angle_ = arena.array<uint8_t>(19200);
    light_ = arena.array<uint8_t>(19200);
    if (!depth_ || !angle_ || !light_) return false;
    seed_ = seed; preset_ = preset % 3; phase_ = mix(seed) & 65535u; twist_ = 0;
    // Cache a quadrant at native pixel centres. Mirroring reconstructs all
    // 76,800 output positions without a full framebuffer or per-pixel sqrt.
    for (int y = 0; y < 120; ++y) for (int x = 0; x < 160; ++x) {
      const float fx = float(x) + 0.5f, fy = float(y) + 0.5f;
      const float radius = std::sqrt(fx * fx + fy * fy);
      const int i = y * 160 + x;
      depth_[i] = uint16_t(std::min(65535.0f, 500000.0f / radius));
      angle_[i] = uint8_t(std::atan2(fy, fx) * (512.0f / kTau) + 0.5f);
      light_[i] = uint8_t(std::min(255.0f, radius * radius / 28.0f));
    }
    return true;
  }
  void update(const FrameContext& frame) override {
    phase_ += uint32_t(90.0f + 430.0f * unit(frame.params.x));
    twist_ = int((unit(frame.params.y) - 0.5f) * 7.0f * 256.0f);
  }
  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& r) const override {
    const int iy = y < 120 ? 119 - y : y - 120;
    for (int k = 0; k < count; ++k) {
      const int px = x + k, ix = px < 160 ? 159 - px : px - 160, i = iy * 160 + ix;
      int a = angle_[i] * 128;
      if (px < 160) a = 32768 - a;
      if (y < 120) a = -a;
      const uint32_t u = uint32_t(depth_[i]) * 4u + phase_;
      const uint32_t v = uint32_t(a * (preset_ == 1 ? 8 : 5) + int(phase_ / 3u) + sine(u) * twist_ / 4096);
      int value;
      if (preset_ == 0) {
        const int seam = std::abs(int(u & 4095u) - 2048);
        value = 74 + (sine(v) + sine(u * 2u + uint32_t(sine(v) / 3))) / 650;
        if (seam > 1840) value += 95;
        value += wave(u - v) / 5;
      } else if (preset_ == 1) {
        const unsigned checker = ((u >> 12) ^ (v >> 12)) & 1u;
        value = checker ? 105 : 28;
        const unsigned gx = u & 4095u, gy = v & 4095u;
        if (gx < 240u || gy < 200u) value = 225;
        else if (gx < 430u || gy < 360u) value += 52;
        value += wave(u * 2u - v) / 8;
      } else {
        const uint32_t q = u + uint32_t(sine(v + phase_) / 2);
        value = 122 + (sine(q) + sine(v + uint32_t(sine(q) / 2))) / 610;
        const int vein = std::abs(sine(q + v));
        if (vein < 4200) value += (4200 - vein) / 70;
      }
      dst[k] = dim565(r.palette[unsigned(clamp8(value))], light_[i]);
    }
  }
  uint64_t stateHash() const override {
    uint64_t h = hashWord(14695981039346656037ull, seed_);
    h = hashWord(h, phase_); h = hashWord(h, preset_); return hashWord(h, uint32_t(twist_));
  }
};
}
Scene* makeGate() { return new(std::nothrow) Gate; }
}} // namespace visions::population
