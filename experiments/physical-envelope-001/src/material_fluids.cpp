#include "material_fluids.h"
#include <algorithm>
#include <cstdint>

#include "material_noise_cache.h"

namespace vl {
namespace {
constexpr int kStep = 4;
constexpr int kCols = kFluidFxWidth / kStep + 1;
constexpr int kRows = kFluidFxHeight / kStep + 1;
uint16_t fieldA[kRows][kCols];
uint16_t fieldB[kRows][kCols];
uint32_t cachedTick = 0;
unsigned cachedEffect = kFluidFxCount;

uint32_t hash2(int x, int y) {
  uint32_t h = static_cast<uint32_t>(x) * 0x9e3779b1U;
  h ^= static_cast<uint32_t>(y) * 0x85ebca77U;
  h ^= h >> 16;
  h *= 0x7feb352dU;
  h ^= h >> 15;
  h *= 0x846ca68bU;
  return h ^ (h >> 16);
}

int floorQ12(int a) {
  return a >= 0 ? a / 4096 : -static_cast<int>((-static_cast<int64_t>(a) + 4095) / 4096);
}

int smoothQ8(int t) {
  t = std::min(256, std::max(0, t));
  return (t * t * (768 - 2 * t)) >> 16;
}

int lerpQ8(int a, int b, int t) { return a + ((b - a) * t >> 8); }

typedef NoiseCorners<int, int> NoiseCache;

struct WarpedCaches {
    NoiseCache warpX;
    NoiseCache warpY;
    NoiseCache octave[3];
};

inline int hashCorner(int x, int y) { return static_cast<int>(hash2(x, y) >> 16); }

uint16_t valueNoise(NoiseCache& cache, int x, int y) {
  const int ix = floorQ12(x);
  const int iy = floorQ12(y);
  const int fx = smoothQ8((x - ix * 4096) >> 4);
  const int fy = smoothQ8((y - iy * 4096) >> 4);
  noiseCorners(cache, ix, iy, [](int hx, int hy) { return hashCorner(hx, hy); });
  return static_cast<uint16_t>(lerpQ8(lerpQ8(cache.a, cache.b, fx),
                                     lerpQ8(cache.c, cache.d, fx), fy));
}

uint16_t fractal(WarpedCaches& caches, int x, int y) {
  const int a = valueNoise(caches.octave[0], x, y);
  const int b = valueNoise(caches.octave[1], x * 2 + x * 3 / 100 + 61112,
                           y * 2 + y * 3 / 100 + 15073);
  const int c = valueNoise(caches.octave[2], x * 4 + x * 9 / 100 + 25781,
                           y * 4 + y * 9 / 100 + 48619);
  return static_cast<uint16_t>((a * 55 + b * 30 + c * 15) / 100);
}

uint16_t warpedField(WarpedCaches& caches, int x, int y, int time, int seed) {
  const int wx = static_cast<int>(valueNoise(caches.warpX, x * 9 / 16 + time,
                                              y * 9 / 16 - time * 3 / 5)) - 32768;
  const int wy = static_cast<int>(valueNoise(caches.warpY, x * 9 / 16 + seed - time * 7 / 10,
                                              y * 9 / 16 + seed / 3 + time * 9 / 20)) - 32768;
  const int bendX = wx * 13107 / 65536;
  const int bendY = wy * 13107 / 65536;
  return fractal(caches, x + bendX + time * 3 / 10,
                 y + bendY - time * 9 / 50);
}

int pxQ12(int px, int divisor) { return px * 4096 / divisor; }

uint16_t sample(const uint16_t grid[kRows][kCols], int gx, int gy, int fx, int fy) {
  const unsigned a = grid[gy][gx] * (kStep - fx) + grid[gy][gx + 1] * fx;
  const unsigned b = grid[gy + 1][gx] * (kStep - fx) + grid[gy + 1][gx + 1] * fx;
  return static_cast<uint16_t>((a * (kStep - fy) + b * fy) >> 4);
}

unsigned smoothRange(unsigned x, unsigned low, unsigned high) {
  if (x <= low) return 0;
  if (x >= high) return 255;
  return static_cast<unsigned>(smoothQ8(static_cast<int>((x - low) * 256U / (high - low))));
}

unsigned contour(uint16_t field, unsigned count, unsigned halfWidth) {
  const unsigned phase = (static_cast<unsigned>(field) * count) & 65535U;
  const unsigned d = std::min(phase, 65535U - phase);
  return 255U - smoothRange(d, 0, halfWidth);
}

unsigned tri(unsigned phase) {
  phase &= 65535U;
  return phase < 32768U ? phase * 2U : (65535U - phase) * 2U;
}

uint16_t pack565(unsigned r, unsigned g, unsigned b) {
  r = std::min(255U, r); g = std::min(255U, g); b = std::min(255U, b);
  return static_cast<uint16_t>(((r * 31U + 127U) / 255U << 11) |
                               ((g * 63U + 127U) / 255U << 5) |
                               ((b * 31U + 127U) / 255U));
}

struct AcidEddy {
  int centerX;
  int centerY;
  int pulse;
  int radius;
  unsigned shellWidth;
};

AcidEddy makeAcidEddy(int bx, int by, int rise, uint32_t tick) {
  const uint32_t seed = hash2(bx + 31, by - 9);
  const unsigned driftX = tri(tick * 31U + (seed >> 8));
  const unsigned driftY = tri(tick * 23U + (seed >> 17));
  const int cx = 7 + static_cast<int>((seed >> 4) % 34U) +
                 static_cast<int>(driftX >> 13) - 4;
  const int cy = 6 + static_cast<int>((seed >> 12) % 32U) +
                 static_cast<int>(driftY >> 13) - 4;
  const int radius = 6 + static_cast<int>((seed >> 21) % 9U) +
                     static_cast<int>(driftX >> 14);
  return AcidEddy{bx * 48 + cx, by * 44 + cy - rise,
                  static_cast<int>(tri(tick * 47U + (seed >> 3)) >> 8) - 128,
                  radius, static_cast<unsigned>(radius * 18)};
}

uint16_t renderAcid(int x, int y, uint16_t a, uint16_t b,
                    const AcidEddy& eddy) {
  // Broad, moving eddies perturb the two continuous chemistry fields. They
  // shape the liquid's color and caustics instead of drawing bubble outlines
  // over a dark background.
  const int dx = x - eddy.centerX;
  const int dy = y - eddy.centerY;
  const int radial = dx * dx + dy * dy - eddy.radius * eddy.radius;
  const unsigned shell = 255U - smoothRange(
      static_cast<unsigned>(radial < 0 ? -radial : radial), 0U, eddy.shellWidth);
  const int warpA = static_cast<int>(shell) * eddy.pulse * 104 / 255;
  const int warpB = -static_cast<int>(shell) * eddy.pulse * 68 / 255;
  const uint16_t fieldA = static_cast<uint16_t>(std::min(65535, std::max(0,
      static_cast<int>(a) + warpA)));
  const uint16_t fieldB = static_cast<uint16_t>(std::min(65535, std::max(0,
      static_cast<int>(b) + warpB)));

  const unsigned line = contour(fieldA, 3, 6800U);
  const unsigned filament = contour(fieldB, 5, 3000U);
  const unsigned chemistry = (static_cast<unsigned>(fieldA) * 5U +
                              static_cast<unsigned>(fieldB) * 3U) >> 3;
  const unsigned activity = chemistry >> 8;
  const unsigned hot = smoothRange(activity, 176U, 244U);
  unsigned r = 3U + (fieldB >> 12) + (line >> 4) + (hot * 54U >> 8);
  unsigned g = 16U + (fieldA >> 9) + (fieldB >> 10) +
               (line * 74U >> 8) + (filament * 20U >> 8);
  unsigned blue = 5U + (fieldB >> 12) + (fieldA >> 13) + (filament >> 4);
  // A soft moving caustic shifts hue and contrast in the liquid itself.
  r += shell * (64U + (hot >> 1)) >> 10;
  g += shell * (24U + (activity >> 3)) >> 10;
  blue += shell * (34U + (filament >> 2)) >> 10;
  return pack565(r, g, blue);
}

uint16_t renderWater(int x, int y, uint16_t a, uint16_t b, uint32_t tick) {
  const unsigned mismatch = static_cast<unsigned>(a > b ? a - b : b - a);
  const unsigned caustic = 255U - smoothRange(mismatch, 0, 4900U);
  const unsigned ripple = contour(a, 6, 3000U);
  const unsigned broad = (static_cast<unsigned>(a) * 5U + b * 3U) >> 3;
  const unsigned depth = static_cast<unsigned>(std::min(y, 220)) * 28U / 220U;
  unsigned r = 3U + (b >> 12) + (caustic >> 4);
  unsigned g = 25U + (b >> 9) + (broad >> 10) + (caustic >> 1) + (ripple >> 3);
  unsigned blue = 55U + (a >> 8) + (broad >> 9) + (caustic * 3U >> 2) + (ripple >> 2);
  g = g > depth ? g - depth : 0U;
  blue = blue > depth / 2U ? blue - depth / 2U : 0U;

  // Fine stationary glint seeds brighten only as a travelling specular sweep
  // crosses them. This avoids noisy per-frame star replacement.
  const uint32_t seed = hash2(x, y);
  const unsigned sweep = tri(static_cast<unsigned>(tick * 97U + (seed >> 16)) +
                             static_cast<unsigned>((x - y / 3) * 841U));
  if ((seed & 2047U) == 11U && sweep > 59000U) {
    r += 80U; g += 110U; blue += 120U;
  }
  return pack565(r, g, blue);
}

uint16_t renderMercury(int x, int y, uint16_t a, uint16_t b, uint32_t tick) {
  const unsigned phase = (static_cast<unsigned>(a) * 3U +
                          static_cast<unsigned>(b) * 2U +
                          static_cast<unsigned>(tick * 37U)) & 65535U;
  const unsigned reflection = tri(phase);
  const unsigned chrome = smoothRange(reflection, 27000U, 63000U);
  const unsigned dark = 255U - smoothRange(reflection, 9000U, 32000U);
  const unsigned rim = contour(a, 4, 3200U);
  const unsigned detail = contour(b, 7, 2300U);
  unsigned value = 12U + (chrome * 205U >> 8) + (dark * 25U >> 8);
  value += (rim * 42U >> 8) + (detail * 14U >> 8);

  // The pin needs b > 41000; testing it first skips the per-pixel hash for
  // the remaining pixels without changing any output.
  if (b > 41000U) {
    const uint32_t seed = hash2(x + 57, y - 21);
    const unsigned sparklePhase = tri(static_cast<unsigned>(tick * 181U + (seed >> 13)));
    if ((seed & 1023U) == 7U && sparklePhase > 59000U) value += 100U;
  }
  // A minute cool bias separates reflected highlights from a flat grayscale
  // threshold image while retaining the chrome's black/silver contrast.
  const unsigned r = value > 9U ? value - 9U : 0U;
  const unsigned g = value > 3U ? value - 3U : 0U;
  const unsigned blue = std::min(255U, value + 10U + (rim >> 5));
  return pack565(r, g, blue);
}

}  // namespace

const char* fluidFxName(unsigned effect) {
  static const char* names[kFluidFxCount] = {"acid", "water", "mercury"};
  return effect < kFluidFxCount ? names[effect] : "invalid";
}

size_t fluidFxStateBytes() {
  return sizeof(fieldA) + sizeof(fieldB) + sizeof(cachedTick) + sizeof(cachedEffect);
}

void prepareFluidFx(uint32_t tick, unsigned effect) {
  if (effect >= kFluidFxCount || (tick == cachedTick && effect == cachedEffect)) return;
  const int time = static_cast<int>(tick & 0xfffffU);
  WarpedCaches aCache = {}, bCache = {};
  for (int gy = 0; gy < kRows; ++gy) {
    const int y = gy * kStep;
    for (int gx = 0; gx < kCols; ++gx) {
      const int x = gx * kStep;
      if (effect == 0U) {
        fieldA[gy][gx] = warpedField(aCache, pxQ12(x, 14), pxQ12(y, 12), time * 19, 17711);
        fieldB[gy][gx] = warpedField(bCache, pxQ12(x, 5), pxQ12(y, 6), -time * 37, 30013);
      } else if (effect == 1U) {
        fieldA[gy][gx] = warpedField(aCache, pxQ12(x, 20), pxQ12(y, 12), time * 13, 4117);
        fieldB[gy][gx] = warpedField(bCache, pxQ12(x, 11), pxQ12(y, 10), -time * 23, 25219);
      } else {
        fieldA[gy][gx] = warpedField(aCache, pxQ12(x, 14), pxQ12(y, 11), time * 21, 13211);
        fieldB[gy][gx] = warpedField(bCache, pxQ12(x, 6), pxQ12(y, 5), -time * 39, 29173);
      }
    }
  }
  cachedTick = tick;
  cachedEffect = effect;
}

void renderFluidFx(uint16_t* dst, int x0, int y0, int width, int rows,
                   uint32_t tick, unsigned effect) {
  if (!dst || effect >= kFluidFxCount || x0 < 0 || y0 < 0 || width <= 0 || rows <= 0 ||
      x0 > kFluidFxWidth || y0 > kFluidFxHeight ||
      width > kFluidFxWidth - x0 || rows > kFluidFxHeight - y0) return;
  prepareFluidFx(tick, effect);
  if (effect == 2U) {
    // Mercury has its own loop so its deferred pin hash does not change how
    // the shared acid/water loop below is compiled.
    for (int y = 0; y < rows; ++y) {
      const int sy = y0 + y;
      const int gy = sy / kStep;
      const int fy = sy % kStep;
      uint16_t* out = dst + static_cast<size_t>(y) * width;
      for (int x = 0; x < width; ++x) {
        const int sx = x0 + x;
        const int gx = sx / kStep;
        const int fx = sx % kStep;
        out[x] = renderMercury(sx, sy, sample(fieldA, gx, gy, fx, fy),
                               sample(fieldB, gx, gy, fx, fy), tick);
      }
    }
    return;
  }
  for (int y = 0; y < rows; ++y) {
    const int sy = y0 + y;
    const int gy = sy / kStep;
    const int fy = sy % kStep;
    const int rise = effect == 0U ? static_cast<int>((tick / 8U) % 44U) : 0;
    const int acidBy = effect == 0U ? (sy + rise) / 44 : 0;
    int cachedAcidBx = -1;
    AcidEddy acidEddy = {};
    for (int x = 0; x < width; ++x) {
      const int sx = x0 + x;
      const int gx = sx / kStep;
      const int fx = sx % kStep;
      const uint16_t a = sample(fieldA, gx, gy, fx, fy);
      const uint16_t b = sample(fieldB, gx, gy, fx, fy);
      uint16_t pixel = 0;
      if (effect == 0U) {
        const int acidBx = sx / 48;
        if (acidBx != cachedAcidBx) {
          acidEddy = makeAcidEddy(acidBx, acidBy, rise, tick);
          cachedAcidBx = acidBx;
        }
        pixel = renderAcid(sx, sy, a, b, acidEddy);
      }
      else pixel = renderWater(sx, sy, a, b, tick);
      dst[static_cast<size_t>(y) * width + x] = pixel;
    }
  }
}

}  // namespace vl
