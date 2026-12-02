#include "material_prismatic.h"

namespace vl {
namespace {

// Q0.7 oscillator; table lookup keeps the per-pixel work bounded on LX6.
const int8_t kSine64[64] = {
    0, 12, 25, 37, 49, 60, 71, 81, 90, 98, 106, 112, 117, 122, 125, 127,
    127, 127, 125, 122, 117, 112, 106, 98, 90, 81, 71, 60, 49, 37, 25, 12,
    0, -12, -25, -37, -49, -60, -71, -81, -90, -98, -106, -112, -117, -122,
    -125, -127, -127, -127, -125, -122, -117, -112, -106, -98, -90, -81,
    -71, -60, -49, -37, -25, -12};

inline int sine64(int phase) {
  return kSine64[static_cast<unsigned>(phase) & 63U];
}

inline int floorQ8(int value) {
  return value >= 0 ? value / 256 :
      -static_cast<int>((-static_cast<int64_t>(value) + 255) / 256);
}

inline int sine64Q8(int phaseQ8) {
  // Arithmetic right shift is floor division by 256 for every int (GCC
  // defines >> on negative values as arithmetic for both host and Xtensa),
  // so this equals floorQ8() without the signed 64-bit path.
  const int phase = phaseQ8 >> 8;
  const int fraction = phaseQ8 & 255;
  const int a = sine64(phase);
  const int delta = (sine64(phase + 1) - a) * fraction;
  const int step = delta >= 0 ? (delta + 128) / 256 :
      -((-delta + 128) / 256);
  return a + step;
}

inline int absI(int value) { return value < 0 ? -value : value; }

inline int clampI(int value, int low, int high) {
  return value < low ? low : (value > high ? high : value);
}

inline uint16_t pack565(int r, int g, int b) {
  r = clampI(r, 0, 255);
  g = clampI(g, 0, 255);
  b = clampI(b, 0, 255);
  return static_cast<uint16_t>(((r >> 3) << 11) | ((g >> 2) << 5) |
                               (b >> 3));
}

inline int floorDiv(int value, int divisor) {
  return value >= 0 ? value / divisor :
      -static_cast<int>((-static_cast<int64_t>(value) + divisor - 1) /
                        divisor);
}

inline int fadeQ8(int value) {
  const int t = clampI(value, 0, 255);
  return (t * t * (768 - 2 * t)) >> 16;
}

inline int lerpQ8(int a, int b, int weight) {
  return (a * (256 - weight) + b * weight + 128) >> 8;
}

inline uint32_t latticeHash(int x, int y) {
  uint32_t h = static_cast<uint32_t>(x) * 0x9e3779b1U;
  h ^= static_cast<uint32_t>(y) * 0x85ebca77U;
  h ^= h >> 16;
  h *= 0x7feb352dU;
  h ^= h >> 15;
  h *= 0x846ca68bU;
  return h ^ (h >> 16);
}

// Smooth value noise over 48-pixel cells. This low-memory domain warp breaks
// the regular carrier lattice without introducing framewise random shimmer.
// Within one output row the cell row and vertical weight are constant, and
// the four corner hashes only change when the cell column changes, so they are
// cached per row. Output is identical to evaluating every hash per pixel.
struct WarpRow {
  int gy;
  int fy;
  int cachedGx;
  bool cached;
  int a, b, c, d;
};

void beginWarpRow(WarpRow& row, int yQ8) {
  const int gyQ8 = floorDiv(yQ8, 48);
  row.gy = floorQ8(gyQ8);
  row.fy = fadeQ8(gyQ8 - row.gy * 256);
  row.cachedGx = 0;
  row.cached = false;
  row.a = row.b = row.c = row.d = 0;
}

int warpNoiseQ8(WarpRow& row, int xQ8) {
  const int gxQ8 = floorDiv(xQ8, 48);
  const int gx = floorQ8(gxQ8);
  const int fx = fadeQ8(gxQ8 - gx * 256);
  if (!row.cached || gx != row.cachedGx) {
    row.cached = true;
    row.cachedGx = gx;
    row.a = static_cast<int>(latticeHash(gx, row.gy) >> 24);
    row.b = static_cast<int>(latticeHash(gx + 1, row.gy) >> 24);
    row.c = static_cast<int>(latticeHash(gx, row.gy + 1) >> 24);
    row.d = static_cast<int>(latticeHash(gx + 1, row.gy + 1) >> 24);
  }
  return lerpQ8(lerpQ8(row.a, row.b, fx), lerpQ8(row.c, row.d, fx), row.fy);
}

uint16_t prismaticPixel(int x, int y, uint32_t tick,
                        int noiseShiftXQ8, WarpRow& warpRow) {
  const int fastPhaseQ8 = static_cast<int>((tick & 0x3ffU) * 16U);
  const int warp = warpNoiseQ8(warpRow, x * 256 + noiseShiftXQ8) - 128;

  // Three wider, unequal carriers share the smooth moving warp but bend by
  // different amounts. Their crossings create coherent macro bands and rims.
  const int waveA = sine64Q8(x * 230 + y * 350 + warp * 65 +
                             fastPhaseQ8);
  const int waveB = sine64Q8(x * 470 - y * 220 - warp * 45 -
                             fastPhaseQ8 * 2);
  const int waveC = sine64Q8(x * 145 + y * 540 + warp * 57 +
                             fastPhaseQ8 * 3 / 2);

  // Ordered Boolean planes are thresholded by other spatial fields, so their
  // overlaps create moving Moire structure instead of fixed halftone dots.
  const bool planeA = waveA > warp / 2;
  const bool planeB = waveB > (waveC + warp) / 3;
  const bool planeC = waveC > (waveA - waveB) / 3;
  const unsigned planes = (planeA ? 1U : 0U) | (planeB ? 2U : 0U) |
                          (planeC ? 4U : 0U);

  const int a = waveA + 127;
  const int b = waveB + 127;
  const int c = waveC + 127;
  const int ridge = clampI(30 - absI(waveA - waveB), 0, 30);
  const int light = clampI(136 + warp / 2 + waveC / 4, 88, 224);

  // A subdued violet-blue substrate carries cyan, green, magenta, and amber
  // variation. The mask overlaps only alter channel balance and narrow ridges.
  int r = 12 + a * 36 / 254 + c * 16 / 254 + ridge / 2;
  int g = 8 + b * 34 / 254 + a * 14 / 254 + ridge / 2;
  int blue = 22 + c * 38 / 254 + b * 14 / 254 + ridge;
  if (planes & 1U) blue += 25;
  if (planes & 2U) r += 20;
  if (planes & 4U) g += 19;
  if (planes == 3U || planes == 5U) {
    r += 13;
    g += 4;
  } else if (planes == 6U) {
    g += 12;
    blue += 8;
  } else if (planes == 7U) {
    r += 12;
    g += 11;
    blue += 10;
  }
  return pack565(r * light / 192, g * light / 192,
                 blue * light / 192);
}

}  // namespace

void renderPrismaticTexture(uint16_t* dst, int x0, int y0, int width, int rows,
                            uint32_t tick) {
  if (!dst || width <= 0 || rows <= 0 || x0 < 0 || y0 < 0 ||
      x0 > kPrismaticFxWidth - width ||
      y0 > kPrismaticFxHeight - rows) {
    return;
  }
  const uint32_t slowTick = tick & 0x7ffU;
  const int noiseShiftXQ8 =
      sine64Q8(static_cast<int>(slowTick * 8U)) * 4;
  const int noiseShiftYQ8 =
      sine64Q8(static_cast<int>(slowTick * 13U) + 17 * 256) * 5;
  for (int row = 0; row < rows; ++row) {
    uint16_t* const out = dst + static_cast<size_t>(row) *
                                    static_cast<size_t>(width);
    const int y = y0 + row;
    WarpRow warpRow;
    beginWarpRow(warpRow, y * 256 + noiseShiftYQ8);
    for (int col = 0; col < width; ++col) {
      const int x = x0 + col;
      out[col] = prismaticPixel(x, y, tick, noiseShiftXQ8, warpRow);
    }
  }
}

}  // namespace vl
