#include "visions/population/common.h"

namespace visions { namespace population {
namespace {
class Flowfield final : public Scene {
  uint8_t* trails_ = nullptr;
  uint16_t* xs_ = nullptr;
  uint16_t* ys_ = nullptr;
  uint8_t* ages_ = nullptr;
  int8_t* vectors_ = nullptr;
  uint32_t rng_ = 0, phase_ = 0, frame_ = 0;
  unsigned preset_ = 0;
  void vectorField() {
    for (int y = 0; y < 30; ++y) for (int x = 0; x < 40; ++x) {
      int vx, vy;
      if (preset_ == 0) {
        vx = (sine(uint32_t(y * 2900) + phase_) + sine(uint32_t((x + y) * 1500) - phase_)) / 650;
        vy = (sine(uint32_t(x * 2500) - phase_ / 2u) - sine(uint32_t((x - y) * 1600) + phase_)) / 650;
      } else if (preset_ == 1) {
        const int dx0 = x - 12, dy0 = y - 15, dx1 = x - 28, dy1 = y - 15;
        const int den0 = dx0 * dx0 + dy0 * dy0 + 14, den1 = dx1 * dx1 + dy1 * dy1 + 14;
        vx = -dy0 * 530 / den0 + dy1 * 530 / den1 + sine(uint32_t(y * 1200) + phase_) / 5000;
        vy = dx0 * 530 / den0 - dx1 * 530 / den1 + 8;
      } else {
        vx = 32 + sine(uint32_t(y * 3300) + phase_) / 700;
        vy = sine(uint32_t(x * 1900) - phase_) / 600 + sine(uint32_t((x + y) * 700) + phase_ * 2u) / 1800;
      }
      const int i = (y * 40 + x) * 2;
      vectors_[i] = int8_t(std::max(-120, std::min(120, vx)));
      vectors_[i + 1] = int8_t(std::max(-120, std::min(120, vy)));
    }
  }
 public:
  const SceneInfo& info() const override { return kInfo[FlowfieldIndex]; }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    trails_ = arena.array<uint8_t>(19200); xs_ = arena.array<uint16_t>(768);
    ys_ = arena.array<uint16_t>(768); ages_ = arena.array<uint8_t>(768);
    vectors_ = arena.array<int8_t>(2400);
    if (!trails_ || !xs_ || !ys_ || !ages_ || !vectors_) return false;
    preset_ = preset % 3; rng_ = seed; phase_ = mix(seed) & 65535u; frame_ = 0;
    for (int i = 0; i < 768; ++i) {
      xs_[i] = uint16_t(random32(rng_) % 40960u); ys_[i] = uint16_t(random32(rng_) % 30720u);
      ages_[i] = uint8_t(random32(rng_));
    }
    vectorField();
    FrameContext f;
    for (int i = 0; i < 32; ++i) update(f);
    return true;
  }
  void update(const FrameContext& f) override {
    phase_ += 19u;
    if ((frame_++ & 3u) == 0) vectorField();
    const unsigned decay = 1u + unsigned((1.0f - unit(f.params.y)) * 5.0f);
    for (int i = 0; i < 19200; ++i) trails_[i] = uint8_t(trails_[i] > decay ? trails_[i] - decay : 0);
    const int speed = 80 + int(unit(f.params.x) * 480.0f);
    for (int i = 0; i < 768; ++i) {
      if (++ages_[i] == 0) {
        xs_[i] = uint16_t(random32(rng_) % 40960u); ys_[i] = uint16_t(random32(rng_) % 30720u);
      }
      const int ox = xs_[i] >> 8, oy = ys_[i] >> 8;
      const int at = ((oy >> 2) * 40 + (ox >> 2)) * 2;
      int nx = int(xs_[i]) + int(vectors_[at]) * speed / 128;
      int ny = int(ys_[i]) + int(vectors_[at + 1]) * speed / 128;
      if (nx < 0) nx += 40960; else if (nx >= 40960) nx -= 40960;
      if (ny < 0) ny += 30720; else if (ny >= 30720) ny -= 30720;
      xs_[i] = uint16_t(nx); ys_[i] = uint16_t(ny);
      const int px = nx >> 8, py = ny >> 8;
      if (std::abs(px - ox) < 8 && std::abs(py - oy) < 8) line(trails_, ox, oy, px, py, 38);
    }
  }
  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& r) const override {
    for (int k = 0; k < count; ++k) {
      const unsigned light = sample2(trails_, x + k, y);
      const unsigned hue = std::min(255u, light / 2u + unsigned(y) / 3u + 24u);
      dst[k] = dim565(r.palette[hue], std::min(255u, light * 3u));
    }
  }
  uint64_t stateHash() const override {
    uint64_t h = hashBytes(trails_, 19200); h = hashBytes(xs_, 1536, h); h = hashBytes(ys_, 1536, h);
    h = hashBytes(ages_, 768, h); h = hashBytes(vectors_, 2400, h); h = hashWord(h, rng_);
    h = hashWord(h, phase_); return hashWord(h, frame_);
  }
};
}
Scene* makeFlowfield() { return new(std::nothrow) Flowfield; }
}} // namespace visions::population
