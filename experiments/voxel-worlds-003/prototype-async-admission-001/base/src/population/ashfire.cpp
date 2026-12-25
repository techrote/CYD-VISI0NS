#include "visions/population/common.h"

namespace visions { namespace population {
namespace {
class Ashfire final : public Scene {
  uint8_t* heat_ = nullptr;
  uint32_t rng_ = 0, step_ = 0;
  unsigned preset_ = 0;
  void propagate(float fuel, float crosswind) {
    const int base = 120 * 160;
    const unsigned threshold = unsigned(110.0f + 140.0f * fuel);
    for (int x = 0; x < 160; ++x) {
      const uint32_t noise = random32(rng_);
      const int mod = wave(uint32_t(x * (preset_ == 2 ? 1200 : 2200)) + step_ * 170u);
      const int chance = std::max(0, std::min(255, int(threshold) + (mod - 128) / 2));
      heat_[base + x] = uint8_t(int(noise & 255u) < chance ? 220 + int((noise >> 8) & 31u) : 55 + mod / 4);
    }
    const int wind = int((crosswind - 0.5f) * 5.0f);
    const unsigned cooling = 1u;
    for (int y = 0; y < 120; ++y) {
      const int y2 = std::min(y + 2, 120);
      for (int x = 0; x < 160; ++x) {
        const uint32_t noise = random32(rng_);
        int sx = x + wind + int(noise & 3u) - 1;
        sx = std::max(0, std::min(159, sx));
        const unsigned h = (2u * heat_[(y + 1) * 160 + sx] + heat_[y2 * 160 + x]
                            + heat_[(y + 1) * 160 + x]) >> 2;
        const unsigned loss = cooling + unsigned(((noise >> 3) & 3u) == (preset_ == 1 ? 0u : 1u));
        heat_[y * 160 + x] = uint8_t(h > loss ? h - loss : 0);
      }
    }
    ++step_;
  }
 public:
  const SceneInfo& info() const override { return kInfo[AshfireIndex]; }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    heat_ = arena.array<uint8_t>(160 * 121);
    if (!heat_) return false;
    rng_ = seed; preset_ = preset % 3; step_ = 0;
    for (int i = 0; i < 100; ++i) propagate(0.6f, 0.5f);
    return true;
  }
  void update(const FrameContext& frame) override {
    propagate(unit(frame.params.x), unit(frame.params.y));
  }
  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& r) const override {
    for (int k = 0; k < count; ++k) {
      const unsigned h = sample2(heat_, x + k, y);
      const unsigned color = preset_ == 1 ? (h * 3u / 4u + 35u) : std::min(255u, h * 6u / 5u);
      dst[k] = dim565(r.palette[color], std::min(255u, h * 2u));
    }
  }
  uint64_t stateHash() const override {
    uint64_t h = hashBytes(heat_, 160 * 121); h = hashWord(h, rng_); return hashWord(h, step_);
  }
};
}
Scene* makeAshfire() { return new(std::nothrow) Ashfire; }
}} // namespace visions::population
