#include "visions/population/common.h"
#include "visions/population/reaction_diffusion.h"

namespace visions { namespace population {
void grayScottQ12(const uint16_t* u, const uint16_t* v, uint16_t* out_u,
                  uint16_t* out_v, int width, int height, int feed, int kill, int diffusion_q8) {
  for (int y = 0; y < height; ++y) {
    const int ym = (y ? y - 1 : height - 1) * width;
    const int yp = (y + 1 == height ? 0 : y + 1) * width;
    const int row = y * width;
    for (int x = 0; x < width; ++x) {
      const int xm = x ? x - 1 : width - 1, xp = x + 1 == width ? 0 : x + 1;
      const int i = row + x, a = u[i], b = v[i];
      const int lap_u = (4 * (int(u[ym + x]) + u[yp + x] + u[row + xm] + u[row + xp])
                       + u[ym + xm] + u[ym + xp] + u[yp + xm] + u[yp + xp] - 20 * a) / 20;
      const int lap_v = (4 * (int(v[ym + x]) + v[yp + x] + v[row + xm] + v[row + xp])
                       + v[ym + xm] + v[ym + xp] + v[yp + xm] + v[yp + xp] - 20 * b) / 20;
      const int reaction = (a * b / 4096) * b / 4096;
      const int na = a + lap_u * diffusion_q8 / 256 - reaction + feed * (4096 - a) / 4096;
      const int nb = b + lap_v * diffusion_q8 / 512 + reaction - (feed + kill) * b / 4096;
      out_u[i] = uint16_t(std::max(0, std::min(4096, na)));
      out_v[i] = uint16_t(std::max(0, std::min(4096, nb)));
    }
  }
}
void grayScottQ15(const uint16_t* u, const uint16_t* v, uint16_t* out_u,
                  uint16_t* out_v, int width, int height, int feed, int kill, int diffusion_q8) {
  for (int y = 0; y < height; ++y) {
    const int ym = (y ? y - 1 : height - 1) * width;
    const int yp = (y + 1 == height ? 0 : y + 1) * width;
    const int row = y * width;
    for (int x = 0; x < width; ++x) {
      const int xm = x ? x - 1 : width - 1, xp = x + 1 == width ? 0 : x + 1;
      const int i = row + x, a = u[i], b = v[i];
      const int lap_u = (4 * (int(u[ym + x]) + u[yp + x] + u[row + xm] + u[row + xp])
                       + u[ym + xm] + u[ym + xp] + u[yp + xm] + u[yp + xp] - 20 * a) / 20;
      const int lap_v = (4 * (int(v[ym + x]) + v[yp + x] + v[row + xm] + v[row + xp])
                       + v[ym + xm] + v[ym + xp] + v[yp + xm] + v[yp + xp] - 20 * b) / 20;
      const int reaction = (a * b / 32768) * b / 32768;
      const int na = a + lap_u * diffusion_q8 / 256 - reaction + feed * (32768 - a) / 4096;
      const int nb = b + lap_v * diffusion_q8 / 512 + reaction - (feed + kill) * b / 4096;
      out_u[i] = uint16_t(std::max(0, std::min(32768, na)));
      out_v[i] = uint16_t(std::max(0, std::min(32768, nb)));
    }
  }
}
void grayScottQ15Rounded(const uint16_t* u, const uint16_t* v, uint16_t* out_u,
                  uint16_t* out_v, int width, int height, int feed, int kill, int diffusion_q8) {
  const auto rounded = [](int value, int divisor) {
    return (value + (value < 0 ? -(divisor / 2) : divisor / 2)) / divisor;
  };
  for (int y = 0; y < height; ++y) {
    const int ym = (y ? y - 1 : height - 1) * width;
    const int yp = (y + 1 == height ? 0 : y + 1) * width;
    const int row = y * width;
    for (int x = 0; x < width; ++x) {
      const int xm = x ? x - 1 : width - 1, xp = x + 1 == width ? 0 : x + 1;
      const int i = row + x, a = u[i], b = v[i];
      const int lap_u = rounded(4 * (int(u[ym + x]) + u[yp + x] + u[row + xm] + u[row + xp])
                       + u[ym + xm] + u[ym + xp] + u[yp + xm] + u[yp + xp] - 20 * a, 20);
      const int lap_v = rounded(4 * (int(v[ym + x]) + v[yp + x] + v[row + xm] + v[row + xp])
                       + v[ym + xm] + v[ym + xp] + v[yp + xm] + v[yp + xp] - 20 * b, 20);
      const int reaction = rounded(rounded(a * b, 32768) * b, 32768);
      const int na = a + rounded(lap_u * diffusion_q8, 256) - reaction + rounded(feed * (32768 - a), 4096);
      const int nb = b + rounded(lap_v * diffusion_q8, 512) + reaction - rounded((feed + kill) * b, 4096);
      out_u[i] = uint16_t(std::max(0, std::min(32768, na)));
      out_v[i] = uint16_t(std::max(0, std::min(32768, nb)));
    }
  }
}
void seedMorphogenQ12(uint16_t* u, uint16_t* v, int width, int height, uint32_t seed, unsigned preset) {
  preset %= 3;
  std::fill(v, v + width * height, uint16_t(0));
    std::fill(u, u + (width * height), uint16_t(4096));
    uint32_t rng = seed;
    if (preset != 2) {
      for (int cy = 7; cy < height - 5; cy += 12) for (int cx = 7; cx < width - 5; cx += 12) {
        const int jx = int(random32(rng) % 5u) - 2, jy = int(random32(rng) % 5u) - 2;
        const int radius = preset == 0 ? 3 : 2;
        for (int dy = -radius; dy <= radius; ++dy) for (int dx = -radius; dx <= radius; ++dx) {
          if (dx * dx + dy * dy > radius * radius + 1) continue;
          const int i = (cy + jy + dy) * width + cx + jx + dx;
          u[i] = uint16_t(2000u + random32(rng) % 300u); v[i] = uint16_t(1400u + random32(rng) % 300u);
        }
      }
    } else {
      // Seed broad curved bands throughout the domain. These are initial
      // concentrations, not a cosmetic pattern layered over the simulation.
      // Narrow high-frequency seeds were rejected: diffusion extinguished
      // them before they could develop a self-sustaining reaction front.
      for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        const int offset = sine(uint32_t(y * 900) + seed) / 4500;
        const int band = (x + offset + 224) % 14;
        if (band < 4 || band > 9 || (((y / 11) & 3) == 0 && ((x / 14) & 1) == 0 && y % 11 < 2)) continue;
        const int i = y * width + x;
        u[i] = uint16_t(2000u + random32(rng) % 300u); v[i] = uint16_t(1400u + random32(rng) % 300u);
      }
    }
}
namespace {
constexpr int MW = 112, MH = 84, MN = MW * MH;
unsigned sampleMorph(const uint8_t* field, int x, int y) {
  // 112/320 = 84/240 = 7/20: exact rational coordinates, no floating point.
  const int qx = x * 7, qy = y * 7;
  const int sx = qx / 20, sy = qy / 20, fx = qx % 20, fy = qy % 20;
  const int nx = std::min(MW - 1, sx + 1), ny = std::min(MH - 1, sy + 1);
  const int a = field[sy * MW + sx] * (20 - fx) + field[sy * MW + nx] * fx;
  const int b = field[ny * MW + sx] * (20 - fx) + field[ny * MW + nx] * fx;
  return unsigned((a * (20 - fy) + b * fy + 200) / 400);
}
class Morphogen final : public Scene {
  uint16_t *u_ = nullptr, *v_ = nullptr, *next_u_ = nullptr, *next_v_ = nullptr;
  uint8_t* image_ = nullptr;
  unsigned preset_ = 0;
  uint32_t steps_ = 0;
  void chemistry(float feed_parameter, float kill_parameter, unsigned iterations) {
    static constexpr int feeds[3] = {143, 150, 220};
    static constexpr int kills[3] = {246, 266, 250};
    const int feed = feeds[preset_] + int((feed_parameter - 0.5f) * 90.0f);
    const int kill = kills[preset_] + int((kill_parameter - 0.5f) * 45.0f);
    for (unsigned n = 0; n < iterations; ++n) {
      grayScottQ15Rounded(u_, v_, next_u_, next_v_, MW, MH, feed, kill, preset_ == 2 ? 96 : 128);
      std::swap(u_, next_u_); std::swap(v_, next_v_); ++steps_;
    }
    for (int i = 0; i < MN; ++i) image_[i] = uint8_t(std::min(255, int(v_[i]) * 255 / 13600));
  }
 public:
  const SceneInfo& info() const override { return kInfo[MorphogenIndex]; }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    u_ = arena.array<uint16_t>(MN); v_ = arena.array<uint16_t>(MN);
    next_u_ = arena.array<uint16_t>(MN); next_v_ = arena.array<uint16_t>(MN);
    image_ = arena.array<uint8_t>(MN);
    if (!u_ || !v_ || !next_u_ || !next_v_ || !image_) return false;
    preset_ = preset % 3; steps_ = 0;
    seedMorphogenQ12(u_, v_, MW, MH, seed, preset_);
    for (int i = 0; i < MN; ++i) { u_[i] = uint16_t(u_[i] * 8u); v_[i] = uint16_t(v_[i] * 8u); }
    chemistry(0.5f, 0.5f, 180); return true;
  }
  void update(const FrameContext& f) override { chemistry(unit(f.params.x), unit(f.params.y), 4); }
  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& r) const override {
    for (int k = 0; k < count; ++k) {
      const int px = x + k;
      const unsigned concentration = sampleMorph(image_, px, y);
      const int gradient = int(sampleMorph(image_, std::min(319, px + 2), y))
                         - int(sampleMorph(image_, px, std::min(239, y + 2)));
      const unsigned light = unsigned(std::max(55, std::min(255, 180 + gradient * 3)));
      dst[k] = dim565(r.palette[12u + concentration * 242u / 255u], light);
    }
  }
  uint64_t stateHash() const override {
    uint64_t h = hashBytes(u_, MN * sizeof(uint16_t)); h = hashBytes(v_, MN * sizeof(uint16_t), h); return hashWord(h, steps_);
  }
};
}
Scene* makeMorphogen() { return new(std::nothrow) Morphogen; }
}} // namespace visions::population
