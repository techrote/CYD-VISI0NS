#include "material_fluids.h"
#include "material_exact_luts.h"
#include <algorithm>
#include <cstdint>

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

uint16_t valueNoise(int x, int y) {
  const int ix = floorQ12(x);
  const int iy = floorQ12(y);
  const int fx = smoothQ8((x - ix * 4096) >> 4);
  const int fy = smoothQ8((y - iy * 4096) >> 4);
  const int n00 = static_cast<int>(hash2(ix, iy) >> 16);
  const int n10 = static_cast<int>(hash2(ix + 1, iy) >> 16);
  const int n01 = static_cast<int>(hash2(ix, iy + 1) >> 16);
  const int n11 = static_cast<int>(hash2(ix + 1, iy + 1) >> 16);
  return static_cast<uint16_t>(lerpQ8(lerpQ8(n00, n10, fx),
                                     lerpQ8(n01, n11, fx), fy));
}

uint16_t fractal(int x, int y) {
  const int a = valueNoise(x, y);
  const int b = valueNoise(x * 2 + x * 3 / 100 + 61112,
                           y * 2 + y * 3 / 100 + 15073);
  const int c = valueNoise(x * 4 + x * 9 / 100 + 25781,
                           y * 4 + y * 9 / 100 + 48619);
  return static_cast<uint16_t>((a * 55 + b * 30 + c * 15) / 100);
}

uint16_t warpedField(int x, int y, int time, int seed) {
  const int wx = static_cast<int>(valueNoise(x * 9 / 16 + time,
                                              y * 9 / 16 - time * 3 / 5)) - 32768;
  const int wy = static_cast<int>(valueNoise(x * 9 / 16 + seed - time * 7 / 10,
                                              y * 9 / 16 + seed / 3 + time * 9 / 20)) - 32768;
  const int bendX = wx * 13107 / 65536;
  const int bendY = wy * 13107 / 65536;
  return fractal(x + bendX + time * 3 / 10,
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

uint16_t renderAcid(int x, int y, uint16_t a, uint16_t b, uint32_t tick) {
  const unsigned line = contour(a, 3, 5600U);
  const unsigned filament = contour(b, 3, 2400U);
  unsigned r = 7U + (b >> 12) + (line >> 3);
  unsigned g = 24U + (a >> 10) + (line * 148U >> 8) + (filament >> 2);
  unsigned blue = 7U + (b >> 12) + (filament >> 4);

  // Staggered, slowly rising rings make the toxic pool bubble field legible
  // over the continuous chemistry underneath it.
  const int rise = static_cast<int>((tick / 6U) % 32U);
  const int by = (y + rise) / 32;
  const int bx = x / 26;
  const uint32_t seed = hash2(bx + 31, by - 9);
  const int localX = x - bx * 26;
  const int localY = (y + rise) - by * 32;
  const int cx = 4 + static_cast<int>((seed >> 4) % 18U);
  const int cy = 5 + static_cast<int>((seed >> 12) % 22U);
  const int dx = localX - cx;
  const int dy = localY - cy;
  const int radius = 4 + static_cast<int>((seed >> 21) % 6U);
  const int d2 = dx * dx + dy * dy;
  const int r2 = radius * radius;
  const bool activeBubble = (seed & 7U) < 5U;
  const unsigned bubble = (activeBubble && d2 >= r2 - radius * 3 && d2 <= r2 + radius * 3) ? 210U : 0U;
  const unsigned interior = (activeBubble && (seed & 16U) && d2 < r2 / 3) ? 48U : 0U;
  const unsigned spark = ((hash2(x, y + static_cast<int>(tick / 5U)) & 8191U) == 7U) ? 145U : 0U;
  g += bubble + interior + spark;
  r += bubble / 4U + interior / 5U;
  blue += bubble / 10U + interior / 7U;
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

uint16_t renderMercury(uint16_t a, uint16_t b, uint32_t tick, unsigned pin) {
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

  value += pin;
  // A minute cool bias separates reflected highlights from a flat grayscale
  // threshold image while retaining the chrome's black/silver contrast.
  const unsigned r = value > 9U ? value - 9U : 0U;
  const unsigned g = value > 3U ? value - 3U : 0U;
  const unsigned blue = std::min(255U, value + 10U + (rim >> 5));
  return pack565(r, g, blue);
}

void renderMercuryStrip(uint16_t* dst, int x0, int y0, int width, int rows,
                         uint32_t tick) {
  // Only the frozen hash's sparse eligible pixels can ever sparkle. Their
  // exact positions and phase residues replace 76,800 hashes per full frame;
  // the fields and every RGB565 colour remain unchanged.
  for (int y = 0; y < rows; ++y) {
    const int sy = y0 + y;
    const int gy = sy / kStep;
    const int fy = sy % kStep;
    unsigned spark = material_luts::kMercurySparkOffsets[sy];
    const unsigned sparkEnd = material_luts::kMercurySparkOffsets[sy + 1];
    while (spark < sparkEnd && material_luts::kMercurySparkX[spark] < x0) ++spark;
    int sparkX = spark < sparkEnd ? material_luts::kMercurySparkX[spark] : kFluidFxWidth;
    uint16_t* out = dst + static_cast<size_t>(y) * width;
    for (int x = 0; x < width; ++x) {
      const int sx = x0 + x;
      const int gx = sx / kStep;
      const int fx = sx % kStep;
      const uint16_t a = sample(fieldA, gx, gy, fx, fy);
      const uint16_t b = sample(fieldB, gx, gy, fx, fy);
      unsigned pin = 0;
      if (sx == sparkX) {
        const unsigned phase = tri(tick * 181U + material_luts::kMercurySparkPhase[spark]);
        pin = phase > 59000U && b > 41000U ? 100U : 0U;
        ++spark;
        sparkX = spark < sparkEnd ? material_luts::kMercurySparkX[spark] : kFluidFxWidth;
      }
      out[x] = renderMercury(a, b, tick, pin);
    }
  }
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
  for (int gy = 0; gy < kRows; ++gy) {
    const int y = gy * kStep;
    for (int gx = 0; gx < kCols; ++gx) {
      const int x = gx * kStep;
      if (effect == 0U) {
        fieldA[gy][gx] = warpedField(pxQ12(x, 14), pxQ12(y, 12), time * 19, 17711);
        fieldB[gy][gx] = warpedField(pxQ12(x, 5), pxQ12(y, 6), -time * 37, 30013);
      } else if (effect == 1U) {
        fieldA[gy][gx] = warpedField(pxQ12(x, 20), pxQ12(y, 12), time * 13, 4117);
        fieldB[gy][gx] = warpedField(pxQ12(x, 11), pxQ12(y, 10), -time * 23, 25219);
      } else {
        fieldA[gy][gx] = warpedField(pxQ12(x, 14), pxQ12(y, 11), time * 21, 13211);
        fieldB[gy][gx] = warpedField(pxQ12(x, 6), pxQ12(y, 5), -time * 39, 29173);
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
    renderMercuryStrip(dst, x0, y0, width, rows, tick);
    return;
  }
  for (int y = 0; y < rows; ++y) {
    const int sy = y0 + y;
    const int gy = sy / kStep;
    const int fy = sy % kStep;
    for (int x = 0; x < width; ++x) {
      const int sx = x0 + x;
      const int gx = sx / kStep;
      const int fx = sx % kStep;
      const uint16_t a = sample(fieldA, gx, gy, fx, fy);
      const uint16_t b = sample(fieldB, gx, gy, fx, fy);
      uint16_t pixel = 0;
      if (effect == 0U) pixel = renderAcid(sx, sy, a, b, tick);
      else pixel = renderWater(sx, sy, a, b, tick);
      dst[static_cast<size_t>(y) * width + x] = pixel;
    }
  }
}

}  // namespace vl
