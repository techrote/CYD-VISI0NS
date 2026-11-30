#include "visions/population/common.h"

namespace visions { namespace population {
namespace {
struct Lane { int32_t head; uint32_t seed; uint16_t speed, length; int16_t direction; uint16_t cycle; };
class Glyphfall final : public Scene {
  Lane* lanes_ = nullptr;
  uint32_t rng_ = 0, frame_ = 0;
  unsigned preset_ = 0;
  static bool glyph(unsigned seed, int gx, int gy) {
    // These are generated strokes, not copied characters or font bitmaps.
    if (gx < 1 || gx > 5 || gy < 1 || gy > 7) return false;
    const uint32_t pattern = mix(seed);
    const bool stem = gx == 3 || ((pattern & 1u) && gx == 1 && gy < 6);
    const bool rail = ((pattern >> (gy + 1)) & 1u) && (gy & 1) && gx > 1;
    const bool rune = ((pattern >> (gx + gy)) & 1u) && ((gx + gy + int(pattern & 3u)) % 4 == 0);
    return stem || rail || rune;
  }
 public:
  const SceneInfo& info() const override { return kInfo[GlyphfallIndex]; }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    lanes_ = arena.array<Lane>(40);
    if (!lanes_) return false;
    rng_ = seed; preset_ = preset % 3; frame_ = 0;
    for (unsigned i = 0; i < 40; ++i) {
      Lane& l = lanes_[i];
      l.head = int32_t(random32(rng_) % (360u * 256u)) - 60 * 256;
      l.seed = random32(rng_); l.speed = uint16_t(90u + random32(rng_) % 200u);
      l.length = uint16_t(5u + random32(rng_) % 11u);
      l.direction = preset_ == 1 || (preset_ == 2 && (i & 1u)) ? -1 : 1;
      l.cycle = 0;
    }
    return true;
  }
  void update(const FrameContext& f) override {
    ++frame_;
    const int speed = 64 + int(unit(f.params.x) * 400.0f);
    for (unsigned i = 0; i < 40; ++i) {
      Lane& l = lanes_[i];
      l.head += l.direction * int(l.speed) * speed / 256;
      if (l.head > 470 * 256) { l.head = -40 * 256; ++l.cycle; }
      else if (l.head < -230 * 256) { l.head = 280 * 256; ++l.cycle; }
    }
  }
  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& r) const override {
    const unsigned persistence = 4u + unsigned(unit(r.params.y) * 15.0f);
    for (int k = 0; k < count; ++k) {
      const int px = x + k, column = px / 16;
      auto ink = [&](unsigned lane, int gx, int gy, int cell, bool foreground) -> uint16_t {
        const Lane& l = lanes_[lane];
        const int distance = (l.head / 256 - y) * l.direction;
        const int tail = int(std::min(23u, unsigned(l.length) + persistence)) * 10;
        if (distance < 0 || distance > tail || !glyph(l.seed ^ mix(uint32_t(cell + l.cycle * 29u)), gx, gy)) return 0;
        if (foreground) {
          const unsigned brightness = unsigned(120 + (tail - distance) * 135 / tail);
          if (distance < 18) return rgb565(224 + brightness / 12, 232 + brightness / 14, 225 + brightness / 11);
          return dim565(r.palette[190u + (lane * 7u + l.seed) % 55u], brightness);
        }
        const unsigned brightness = unsigned(28 + (tail - distance) * 70 / tail);
        return dim565(r.palette[140u + (lane * 7u + l.seed) % 60u], brightness);
      };
      // Twenty double-size foreground streams and twenty independently moving
      // fine background streams keep the glyphs legible on the physical panel.
      // Trail extents remain in output pixels so the wrap occurs offscreen.
      const uint16_t background = ink(unsigned(column + 20), (px & 15) - 4, y % 10, y / 10, false);
      const uint16_t foreground = ink(unsigned(column), (px & 15) / 2, (y % 20) / 2, y / 20, true);
      dst[k] = foreground ? foreground : background;
    }
  }

  uint64_t stateHash() const override {
    return hashWord(hashBytes(lanes_, sizeof(Lane) * 40), frame_);
  }
};
}
Scene* makeGlyphfall() { return new(std::nothrow) Glyphfall; }
}} // namespace visions::population
