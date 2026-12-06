#include "visions/population/common.h"

namespace visions { namespace population {
namespace {
struct Walker { uint8_t x, y; uint16_t life; };
class Organism final : public Scene {
  uint8_t* occupied_ = nullptr;
  uint8_t* colour_ = nullptr;
  Walker* walkers_ = nullptr;
  uint32_t rng_ = 0, growth_ = 0, steps_ = 0;
  unsigned preset_ = 0;
  int extent_ = 4;
  int min_x_ = 159, min_y_ = 119, max_x_ = 0, max_y_ = 0;
  bool occupied(int x, int y) const {
    if (unsigned(x) >= 160u || unsigned(y) >= 120u) return false;
    const int i = y * 160 + x; return (occupied_[i >> 3] & (1u << (i & 7))) != 0;
  }
  void attach(int x, int y) {
    if (occupied(x, y)) return;
    const int i = y * 160 + x;
    occupied_[i >> 3] |= uint8_t(1u << (i & 7));
    colour_[i] = uint8_t(45u + (growth_ * 3u / 7u) % 190u);
    ++growth_;
    min_x_ = std::min(min_x_, x); min_y_ = std::min(min_y_, y);
    max_x_ = std::max(max_x_, x); max_y_ = std::max(max_y_, y);
    extent_ = std::max(extent_, std::max(std::abs(x - 80), std::abs(y - 60)));
  }
  void spawn(Walker& p) {
    const uint32_t r = random32(rng_);
    if (preset_ == 0) {
      if (extent_ < 47) {
        const int radius = extent_ + 9;
        p.x = uint8_t(80 + sine(r + 16384u) * radius / 32768);
        p.y = uint8_t(60 + sine(r) * radius / 32768);
      } else {
        // Once the cluster approaches the vertical extent, distribute new
        // nutrient walkers through remaining open space. A capped square
        // launch boundary otherwise imprints an artificial rectangular rim.
        p.x = uint8_t(3u + r % 154u); p.y = uint8_t(3u + (r >> 16) % 114u);
      }
    } else {
      p.x = uint8_t(2u + r % 156u);
      p.y = uint8_t(preset_ == 2 ? 2u + ((r >> 16) % 16u) : 64u + ((r >> 16) % 52u));
    }
    p.life = 0;
  }
  void grow(unsigned iterations, unsigned adhesion) {
    static constexpr int8_t dx[8] = {-1, 1, 0, 0, -1, 1, -1, 1};
    static constexpr int8_t dy[8] = {0, 0, -1, 1, -1, -1, 1, 1};
    if (growth_ >= 4500u) { ++steps_; return; }
    for (unsigned pass = 0; pass < iterations; ++pass) for (int n = 0; n < 450; ++n) {
      Walker& p = walkers_[n]; const uint32_t r = random32(rng_);
      const unsigned direction = r & 7u;
      int x = int(p.x) + dx[direction], y = int(p.y) + dy[direction];
      if (preset_ == 2 && (r & 24u) == 0u) ++y;
      if (preset_ == 1 && (r & 24u) == 0u) --y;
      if (x < 2 || x > 157 || y < 2 || y > 117 || ++p.life > 2500 || occupied(x, y)) { spawn(p); continue; }
      p.x = uint8_t(x); p.y = uint8_t(y);
      const bool neighbour = occupied(x - 1, y) || occupied(x + 1, y) || occupied(x, y - 1) || occupied(x, y + 1);
      if (neighbour && ((r >> 16) & 255u) < adhesion) {
        attach(x, y);
        if (growth_ >= 4500u) { ++steps_; return; }
        spawn(p);
      }
    }
    ++steps_;
  }
 public:
  const SceneInfo& info() const override { return kInfo[OrganismIndex]; }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    occupied_ = arena.array<uint8_t>(2400); colour_ = arena.array<uint8_t>(19200); walkers_ = arena.array<Walker>(450);
    if (!occupied_ || !colour_ || !walkers_) return false;
    rng_ = seed; preset_ = preset % 3; growth_ = steps_ = 0; extent_ = 4;
    min_x_ = 159; min_y_ = 119; max_x_ = max_y_ = 0;
    if (preset_ == 0) { for (int y = 58; y <= 62; ++y) attach(80, y); }
    else if (preset_ == 1) { for (int x = 25; x < 150; x += 40) for (int y = 15; y < 22; ++y) attach(x, y); }
    else { for (int x = 8; x < 152; ++x) attach(x, 110); }
    for (int i = 0; i < 450; ++i) spawn(walkers_[i]);
    for (int i = 0; i < 64; ++i) grow(12, 210);
    return true;
  }
  void update(const FrameContext& f) override {
    grow(3u + unsigned(unit(f.params.y) * 17.0f), 60u + unsigned(unit(f.params.x) * 195.0f));
  }
  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& r) const override {
    for (int k = 0; k < count; ++k) {
      const int sx = (x + k) >> 1, sy = y >> 1, at = sy * 160 + sx;
      if (!occupied(sx, sy)) {
        const unsigned neighbour = occupied(sx - 1, sy) + occupied(sx + 1, sy) + occupied(sx, sy - 1) + occupied(sx, sy + 1);
        dst[k] = neighbour ? dim565(r.palette[70], neighbour * 20u) : 0;
      } else {
        const unsigned lit = !occupied(sx - 1, sy - 1) ? 255u : !occupied(sx + 1, sy + 1) ? 145u : 185u;
        dst[k] = dim565(r.palette[colour_[at]], lit);
      }
    }
  }
  uint64_t stateHash() const override {
    uint64_t h = hashBytes(occupied_, 2400); h = hashBytes(colour_, 19200, h); h = hashBytes(walkers_, sizeof(Walker) * 450, h);
    h = hashWord(h, rng_); h = hashWord(h, growth_); return hashWord(h, steps_);
  }
  bool contentBounds(ContentBounds& out) const override {
    if (!growth_) { out = {}; return true; }
    const int x0 = std::max(0, 2 * (min_x_ - 1)), y0 = std::max(0, 2 * (min_y_ - 1));
    const int x1 = std::min(320, 2 * (max_x_ + 2)), y1 = std::min(240, 2 * (max_y_ + 2));
    out = {x0, y0, x1 - x0, y1 - y0};
    return true;
  }
};
}
Scene* makeOrganism() { return new(std::nothrow) Organism; }
}} // namespace visions::population
