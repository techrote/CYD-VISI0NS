#include "visions/population/common.h"
#include "visions/population/cellular.h"

namespace visions { namespace population {
namespace {
inline unsigned packedGet(const uint8_t* cells, int i) { return (cells[i >> 2] >> ((i & 3) * 2)) & 3u; }
inline void packedSet(uint8_t* cells, int i, unsigned value) {
  const unsigned shift = unsigned(i & 3) * 2u;
  cells[i >> 2] = uint8_t((cells[i >> 2] & ~(3u << shift)) | (value << shift));
}
} // namespace
void excitablePackedStep(const uint8_t* cells, uint8_t* next, int width, int height,
                         unsigned threshold, bool neural) {
  std::memset(next, 0, size_t((width * height + 3) / 4));
  for (int y = 0; y < height; ++y) {
    const int ym = (y ? y - 1 : height - 1) * width;
    const int yp = (y + 1 < height ? y + 1 : 0) * width, row = y * width;
    for (int x = 0; x < width; ++x) {
      const int xm = x ? x - 1 : width - 1, xp = x + 1 < width ? x + 1 : 0, i = row + x;
      const unsigned current = packedGet(cells, i);
      unsigned value = current ? (current + 1u) & 3u : 0u;
      if (neural && current == 2) value = 0;
      if (!current) {
        const unsigned active = (packedGet(cells, ym + xm) == 1u) + (packedGet(cells, ym + x) == 1u)
          + (packedGet(cells, ym + xp) == 1u) + (packedGet(cells, row + xm) == 1u)
          + (packedGet(cells, row + xp) == 1u) + (packedGet(cells, yp + xm) == 1u)
          + (packedGet(cells, yp + x) == 1u) + (packedGet(cells, yp + xp) == 1u);
        value = neural ? unsigned(active == threshold) : unsigned(active >= threshold);
      }
      packedSet(next, i, value);
    }
  }
}
namespace {
class Excitable final : public Scene {
  uint8_t *cells_ = nullptr, *next_ = nullptr, *light_ = nullptr;
  uint32_t rng_ = 0, steps_ = 0, seed_ = 0;
  unsigned preset_ = 0;
  void pace(unsigned count) {
    uint32_t rng = preset_ == 2 ? mix(seed_ ^ steps_) : seed_;
    for (unsigned p = 0; p < count; ++p) {
      const int cx = 8 + int(random32(rng) % 144u), cy = 8 + int(random32(rng) % 104u);
      if (preset_ == 1) {
        packedSet(cells_, cy * 160 + cx, 1); packedSet(cells_, cy * 160 + cx + 1, 1);
        packedSet(cells_, (cy + 1) * 160 + cx + 1, 1); packedSet(cells_, (cy - 1) * 160 + cx, 2);
        continue;
      }
      for (int dy = -2; dy <= 2; ++dy) for (int dx = -2; dx <= 2; ++dx) {
        if (dx * dx + dy * dy <= 4) packedSet(cells_, (cy + dy) * 160 + cx + dx, 1);
      }
    }
  }
 public:
  const SceneInfo& info() const override { return kInfo[ExcitableIndex]; }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    cells_ = arena.array<uint8_t>(4800); next_ = arena.array<uint8_t>(4800);
    light_ = arena.array<uint8_t>(19200);
    if (!cells_ || !next_ || !light_) return false;
    rng_ = seed_ = seed; steps_ = 0; preset_ = preset % 3;
    if (preset_ == 1) {
      for (int i = 0; i < 19200; ++i) {
        const unsigned r = random32(rng_) & 15u;
        packedSet(cells_, i, r < 3 ? 1 : r < 6 ? 2 : 0);
      }
    } else if (preset_ == 0) {
      for (int stripe = 0; stripe < 8; ++stripe) {
        const int cx = 12 + stripe * 19, cy = 22 + int(random32(rng_) % 70u);
        for (int y = std::max(1, cy - 16); y < std::min(119, cy + 16); ++y) {
          packedSet(cells_, y * 160 + cx, 1);
          if (y < cy) for (int x = cx + 1; x <= cx + 3; ++x) packedSet(cells_, y * 160 + x, 3);
        }
      }
    } else pace(7);
    FrameContext f;
    for (int i = 0; i < 20; ++i) update(f);
    return true;
  }
  void update(const FrameContext& f) override {
    const unsigned threshold = unit(f.params.x) > 0.55f ? 2u : 1u;
    const unsigned period = 18u + unsigned((1.0f - unit(f.params.y)) * 70.0f);
    if (preset_ == 2) {
      if (steps_ % std::max(3u, period / 6u) == 0) pace(1);
    } else if (steps_ % period == 0) pace(2u + unsigned(unit(f.params.y) * 7.0f));
    const unsigned neural_threshold = unit(f.params.x) < 0.25f ? 1u : unit(f.params.x) > 0.75f ? 3u : 2u;
    excitablePackedStep(cells_, next_, 160, 120, preset_ == 1 ? neural_threshold : threshold, preset_ == 1);
    for (int i = 0; i < 19200; ++i) {
      const unsigned next = packedGet(next_, i), old = light_[i];
      light_[i] = uint8_t(next == 1 ? 255 : next == 2 ? 150 : next == 3 ? 80 : old > 24 ? old - 24 : 0);
    }
    std::swap(cells_, next_); ++steps_;
  }
  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& r) const override {
    for (int k = 0; k < count; ++k) {
      const unsigned intensity = sample2(light_, x + k, y);
      dst[k] = dim565(r.palette[32u + intensity * 220u / 255u], intensity);
    }
  }
  uint64_t stateHash() const override {
    uint64_t h = hashBytes(cells_, 4800); h = hashBytes(light_, 19200, h); return hashWord(h, steps_);
  }
};
}
Scene* makeExcitable() { return new(std::nothrow) Excitable; }
}} // namespace visions::population
