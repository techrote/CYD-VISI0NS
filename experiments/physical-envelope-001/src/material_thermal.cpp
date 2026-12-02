#include "material_thermal.h"

#include <stdlib.h>

namespace vl {
namespace {

const int kWidth = 320;
const int kHeight = 240;
const int kStep = 4;
const int kGridWidth = kWidth / kStep + 1;
const int kGridHeight = kHeight / kStep + 1;
const int kGridSize = kGridWidth * kGridHeight;
const int kPortraitWidth = 240;
const int kPortraitHeight = 320;
const int kPortraitGridWidth = kPortraitWidth / kStep + 1;
const int kPortraitGridHeight = kPortraitHeight / kStep + 1;
static_assert(kPortraitGridWidth * kPortraitGridHeight == kGridSize,
              "portrait fire grid must reuse the existing scalar planes");

// The two 4px scalar planes are the only substantial working storage. The
// display pixels are written directly into the caller's DMA strip.
uint8_t g_fieldA[kGridSize];
uint8_t g_fieldB[kGridSize];
uint32_t g_preparedTick = 0;
unsigned g_preparedEffect = kThermalFxCount;
bool g_prepared = false;
bool g_preparedPortrait = false;

int32_t floorQ8(int32_t v) {
  int32_t q = v / 256;
  if (v < 0 && (v % 256) != 0) --q;
  return q;
}

uint8_t hashCell(int32_t x, int32_t y) {
  uint32_t h = static_cast<uint32_t>(x) * 0x8da6b343U;
  h ^= static_cast<uint32_t>(y) * 0xd8163841U;
  h ^= h >> 13;
  h *= 0x85ebca6bU;
  h ^= h >> 16;
  h *= 0xc2b2ae35U;
  h ^= h >> 16;
  return static_cast<uint8_t>(h >> 24);
}

uint8_t lerp8(uint8_t a, uint8_t b, uint8_t t) {
  const int32_t p = (static_cast<int32_t>(b) - a) * t;
  const int32_t d = p >= 0 ? (p + 128) / 256 : -((-p + 128) / 256);
  int32_t v = static_cast<int32_t>(a) + d;
  if (v < 0) v = 0;
  if (v > 255) v = 255;
  return static_cast<uint8_t>(v);
}

// Exact memo for one value-noise call site. Field builders visit grid cells in
// row-major order, so consecutive samples usually share a lattice cell or step
// one cell right; the four corner hashes are then reused or shifted instead of
// recomputed. The result is identical to valueNoise() for every input.
struct NoiseCache {
  int32_t ix;
  int32_t iy;
  uint8_t a, b, c, d;
  bool valid;
};

struct Fbm3Cache {
  NoiseCache octave[3];
};

uint8_t valueNoiseCached(NoiseCache& cache, int32_t xQ8, int32_t yQ8) {
  const int32_t ix = floorQ8(xQ8);
  const int32_t iy = floorQ8(yQ8);
  const uint8_t fx = static_cast<uint8_t>(xQ8 - ix * 256);
  const uint8_t fy = static_cast<uint8_t>(yQ8 - iy * 256);
  uint32_t sxQ = (static_cast<uint32_t>(fx) * fx * (768U - 2U * fx) + 32768U) >> 16;
  uint32_t syQ = (static_cast<uint32_t>(fy) * fy * (768U - 2U * fy) + 32768U) >> 16;
  if (sxQ > 255U) sxQ = 255U;
  if (syQ > 255U) syQ = 255U;
  const uint8_t sx = static_cast<uint8_t>(sxQ);
  const uint8_t sy = static_cast<uint8_t>(syQ);
  if (cache.valid && iy == cache.iy && ix == cache.ix + 1) {
    cache.a = cache.b;
    cache.c = cache.d;
    cache.b = hashCell(ix + 1, iy);
    cache.d = hashCell(ix + 1, iy + 1);
    cache.ix = ix;
  } else if (!cache.valid || iy != cache.iy || ix != cache.ix) {
    cache.a = hashCell(ix, iy);
    cache.b = hashCell(ix + 1, iy);
    cache.c = hashCell(ix, iy + 1);
    cache.d = hashCell(ix + 1, iy + 1);
    cache.ix = ix;
    cache.iy = iy;
    cache.valid = true;
  }
  return lerp8(lerp8(cache.a, cache.b, sx), lerp8(cache.c, cache.d, sx), sy);
}

uint8_t fbm3Cached(Fbm3Cache& cache, int32_t xQ8, int32_t yQ8) {
  const uint8_t a = valueNoiseCached(cache.octave[0], xQ8, yQ8);
  const uint8_t b = valueNoiseCached(cache.octave[1], xQ8 * 2 + 4380, yQ8 * 2 + 947);
  const uint8_t c = valueNoiseCached(cache.octave[2], xQ8 * 4 + 1357, yQ8 * 4 + 7654);
  return static_cast<uint8_t>((55U * a + 30U * b + 15U * c + 50U) / 100U);
}

uint32_t phaseQ8(uint32_t tick, uint32_t rateQ8PerSecond) {
  // A deterministic 1000-second phase window; modulo before multiplication
  // keeps both signed and unsigned intermediates bounded on Xtensa.
  return ((tick % 30000U) * rateQ8PerSecond) / 30U;
}

uint8_t clamp8(int32_t v) {
  if (v < 0) return 0;
  if (v > 255) return 255;
  return static_cast<uint8_t>(v);
}

uint8_t smoothByte(uint8_t a, uint8_t b, uint8_t x) {
  if (x <= a) return 0;
  if (x >= b) return 255;
  const uint32_t t = (static_cast<uint32_t>(x - a) * 256U) / (b - a);
  const uint32_t q = (t * t * (768U - 2U * t) + 32768U) >> 16;
  return static_cast<uint8_t>(q > 255U ? 255U : q);
}

void buildFire(uint32_t tick) {
  const int32_t rise = static_cast<int32_t>(phaseQ8(tick, 150U));
  const int32_t fastRise = static_cast<int32_t>(phaseQ8(tick, 285U));
  Fbm3Cache bendCache = {}, curlCache = {}, bodyCache = {}, lickCache = {};
  for (int gy = 0; gy < kGridHeight; ++gy) {
    const int y = gy * kStep;
    const int32_t py = y * 256;
    for (int gx = 0; gx < kGridWidth; ++gx) {
      const int x = gx * kStep;
      const int32_t px = x * 256;
      // Wide, slowly sheared eddies make the outer tongues bend; a second
      // moving octave breaks the edge into finer licks instead of stripes.
      const uint8_t bend = fbm3Cached(bendCache, px / 17, py / 19 + rise / 2);
      const uint8_t curl = fbm3Cached(curlCache, px / 11 + rise / 5, py / 13 + rise / 3);
      const uint8_t body = fbm3Cached(bodyCache, px / 6 + (static_cast<int32_t>(bend) - 128) * 3,
                                py / 9 + rise);
      const uint8_t lick = fbm3Cached(lickCache, px / 3 - (static_cast<int32_t>(curl) - 128) * 2,
                                py / 4 + fastRise);

      const int radius = 18 + (kHeight - y) * 102 / kHeight +
                         (static_cast<int>(bend) - 128) / 5;
      const int centre = kWidth / 2 + (static_cast<int>(curl) - 128) / 5;
      const int edge = radius - (x > centre ? x - centre : centre - x);
      const int verticalFuel = (kHeight - y) * 28 / kHeight;
      const int heat = 18 + edge * 2 + verticalFuel +
                       (static_cast<int>(body) - 128) * 3 / 4;
      const int accent = static_cast<int>(lick) +
                         (static_cast<int>(curl) - 128) / 3;
      const int i = gy * kGridWidth + gx;
      g_fieldA[i] = clamp8(heat);
      g_fieldB[i] = clamp8(accent);
    }
  }
}

void buildFirePortrait(uint32_t tick) {
  const int32_t rise = static_cast<int32_t>(phaseQ8(tick, 150U));
  const int32_t fastRise = static_cast<int32_t>(phaseQ8(tick, 285U));
  Fbm3Cache bendCache = {}, curlCache = {}, bodyCache = {}, lickCache = {};
  for (int gy = 0; gy < kPortraitGridHeight; ++gy) {
    const int y = gy * kStep;
    const int32_t py = y * 256;
    for (int gx = 0; gx < kPortraitGridWidth; ++gx) {
      const int x = gx * kStep;
      const int32_t px = x * 256;
      const uint8_t bend = fbm3Cached(bendCache, px / 17, py / 19 + rise / 2);
      const uint8_t curl = fbm3Cached(curlCache, px / 11 + rise / 5, py / 13 + rise / 3);
      const uint8_t body = fbm3Cached(bodyCache, px / 6 + (static_cast<int32_t>(bend) - 128) * 3,
                                py / 9 + rise);
      const uint8_t lick = fbm3Cached(lickCache, px / 3 - (static_cast<int32_t>(curl) - 128) * 2,
                                py / 4 + fastRise);
      // Portrait-native silhouette: the front spans 240x320 directly, with
      // its width bounded from the 240px panel width instead of remapping the
      // landscape 320x240 geometry into this viewport.
      const int radius = 14 + (kPortraitHeight - y) * 76 / kPortraitHeight +
                         (static_cast<int>(bend) - 128) / 5;
      const int centre = kPortraitWidth / 2 + (static_cast<int>(curl) - 128) / 5;
      const int edge = radius - (x > centre ? x - centre : centre - x);
      const int verticalFuel = (kPortraitHeight - y) * 28 / kPortraitHeight;
      const int heat = 18 + edge * 2 + verticalFuel +
                       (static_cast<int>(body) - 128) * 3 / 4;
      const int accent = static_cast<int>(lick) +
                         (static_cast<int>(curl) - 128) / 3;
      const int i = gy * kPortraitGridWidth + gx;
      g_fieldA[i] = clamp8(heat);
      g_fieldB[i] = clamp8(accent);
    }
  }
}

void buildLava(uint32_t tick) {
  const int32_t driftX = static_cast<int32_t>(phaseQ8(tick, 48U));
  const int32_t driftY = static_cast<int32_t>(phaseQ8(tick, 25U));
  const int32_t churnX = static_cast<int32_t>(phaseQ8(tick, 68U));
  const int32_t churnY = static_cast<int32_t>(phaseQ8(tick, 43U));
  Fbm3Cache warpCache = {}, fineCache = {}, churnCache = {};
  NoiseCache broadCache = {};
  for (int gy = 0; gy < kGridHeight; ++gy) {
    const int y = gy * kStep;
    const int32_t py = y * 256;
    for (int gx = 0; gx < kGridWidth; ++gx) {
      const int x = gx * kStep;
      const int32_t px = x * 256;
      const uint8_t warp = fbm3Cached(warpCache, px / 28 + driftX / 2, py / 23 - driftY / 2);
      const uint8_t broad = valueNoiseCached(broadCache, px / 27 + driftX +
                                           (static_cast<int32_t>(warp) - 128) * 3,
                                       py / 24 + driftY +
                                           (static_cast<int32_t>(warp) - 128) * 2);
      const uint8_t fine = fbm3Cached(fineCache, px / 10 + driftX +
                                    (static_cast<int32_t>(warp) - 128) * 2,
                                py / 9 + driftY -
                                    (static_cast<int32_t>(warp) - 128));
      const uint8_t plates = static_cast<uint8_t>((72U * broad + 28U * fine + 50U) / 100U);
      const uint8_t churn = fbm3Cached(churnCache, px / 8 - churnX +
                                     (static_cast<int32_t>(warp) - 128) * 2,
                                 py / 8 + churnY -
                                     (static_cast<int32_t>(plates) - 128));
      const int i = gy * kGridWidth + gx;
      g_fieldA[i] = plates;
      g_fieldB[i] = churn;
    }
  }
}

uint16_t pack565(uint8_t r, uint8_t g, uint8_t b) {
  return static_cast<uint16_t>(((r & 0xf8U) << 8) |
                               ((g & 0xfcU) << 3) | (b >> 3));
}

uint16_t fireColour(uint8_t heat) {
  uint8_t r = 0, g = 0, b = 0;
  if (heat < 30U) {
    r = static_cast<uint8_t>(heat * 2U);
    g = static_cast<uint8_t>(heat / 9U);
    b = static_cast<uint8_t>(heat / 24U);
  } else if (heat < 88U) {
    const uint8_t q = static_cast<uint8_t>(heat - 30U);
    r = static_cast<uint8_t>(60U + q * 3U);
    g = static_cast<uint8_t>(q / 2U);
    b = static_cast<uint8_t>(q / 24U);
  } else if (heat < 151U) {
    const uint8_t q = static_cast<uint8_t>(heat - 88U);
    r = 234U;
    g = static_cast<uint8_t>(29U + q * 2U);
    b = static_cast<uint8_t>(q / 8U);
  } else if (heat < 218U) {
    const uint8_t q = static_cast<uint8_t>(heat - 151U);
    r = 255U;
    g = static_cast<uint8_t>(155U + q * 100U / 67U);
    b = static_cast<uint8_t>(q * 30U / 67U);
  } else {
    const uint8_t q = static_cast<uint8_t>(heat - 218U);
    r = 255U;
    g = 255U;
    b = static_cast<uint8_t>(30U + q * 220U / 37U);
  }
  return pack565(r, g, b);
}

uint16_t lavaColour(uint8_t heat) {
  uint8_t r = 0, g = 0, b = 0;
  if (heat < 48U) {
    r = static_cast<uint8_t>(heat * 42U / 48U);
    g = static_cast<uint8_t>(heat * 7U / 48U);
    b = static_cast<uint8_t>(heat * 5U / 48U);
  } else if (heat < 112U) {
    const uint8_t q = static_cast<uint8_t>(heat - 48U);
    r = static_cast<uint8_t>(42U + q * 150U / 64U);
    g = static_cast<uint8_t>(7U + q * 25U / 64U);
    b = static_cast<uint8_t>(5U + q * 5U / 64U);
  } else if (heat < 184U) {
    const uint8_t q = static_cast<uint8_t>(heat - 112U);
    r = static_cast<uint8_t>(192U + q * 63U / 72U);
    g = static_cast<uint8_t>(32U + q * 83U / 72U);
    b = static_cast<uint8_t>(10U + q * 9U / 72U);
  } else {
    const uint8_t q = static_cast<uint8_t>(heat - 184U);
    r = 255U;
    g = static_cast<uint8_t>(115U + q * 130U / 71U);
    b = static_cast<uint8_t>(19U + q * 90U / 71U);
  }
  return pack565(r, g, b);
}

uint16_t mix565(uint16_t a, uint16_t b, uint8_t t) {
  const int ar = (a >> 11) & 31;
  const int ag = (a >> 5) & 63;
  const int ab = a & 31;
  const int br = (b >> 11) & 31;
  const int bg = (b >> 5) & 63;
  const int bb = b & 31;
  const uint32_t inv = 255U - t;
  const uint8_t r = static_cast<uint8_t>((static_cast<uint32_t>(ar) * inv +
                                           static_cast<uint32_t>(br) * t + 127U) / 255U);
  const uint8_t g = static_cast<uint8_t>((static_cast<uint32_t>(ag) * inv +
                                           static_cast<uint32_t>(bg) * t + 127U) / 255U);
  const uint8_t b5 = static_cast<uint8_t>((static_cast<uint32_t>(ab) * inv +
                                            static_cast<uint32_t>(bb) * t + 127U) / 255U);
  return static_cast<uint16_t>((r << 11) | (g << 5) | b5);
}

uint8_t gridSamplePortrait(const uint8_t* field, int x, int y) {
  const int gx = x / kStep;
  const int gy = y / kStep;
  const int i = gy * kPortraitGridWidth + gx;
  const uint8_t tx = static_cast<uint8_t>((x % kStep) * 128);
  const uint8_t ty = static_cast<uint8_t>((y % kStep) * 128);
  const uint8_t top = lerp8(field[i], field[i + 1], tx);
  const uint8_t bottom = lerp8(field[i + kPortraitGridWidth],
                                field[i + kPortraitGridWidth + 1], tx);
  return lerp8(top, bottom, ty);
}

uint16_t firePixelPortrait(int x, int y, uint32_t tick) {
  int heat = gridSamplePortrait(g_fieldA, x, y);
  const int detail = gridSamplePortrait(g_fieldB, x, y);
  heat += (detail - 128) / 5;
  uint8_t h = clamp8(heat);

  // Hash embers on the portrait's own pixel lattice.
  const int rise = static_cast<int>((tick % 480U) / 8U);
  const int cy = (y + rise) / 4;
  const uint8_t ember = hashCell(x / 4, cy);
  if (ember == 255U && h > 12U && ((x & 3) == ((ember >> 1) & 3)) &&
      (((y + rise) & 3) == ((ember >> 3) & 3))) {
    h = 255U;
  }
  return fireColour(h);
}

// Colour ramps and the lava crust smoothstep are pure functions of one byte.
// One 256-entry colour table (fire or lava) and one 256-byte crust table are
// rebuilt from the exact functions when the landscape effect changes, so every
// pixel is unchanged. On the target they share one 768-byte heap allocation
// made on first use (static DRAM is nearly full); if it fails, pixels call the
// exact functions directly.
struct ThermalTables {
  uint16_t colourByHeat[256];
  uint8_t crustByPlate[256];
};
#if defined(ARDUINO_ARCH_ESP32) && !defined(VLAB_FORCE_NO_LUT)
ThermalTables* g_tableStorage = nullptr;
#elif !defined(VLAB_FORCE_NO_LUT)
ThermalTables g_hostTables;
ThermalTables* g_tableStorage = &g_hostTables;
#else
ThermalTables* g_tableStorage = nullptr;
#endif
const ThermalTables* g_tables = nullptr;  // null: evaluate the exact functions
unsigned g_tableEffect = kThermalFxCount;

void selectThermalTables(unsigned effect) {
#if defined(ARDUINO_ARCH_ESP32) && !defined(VLAB_FORCE_NO_LUT)
  if (!g_tableStorage) g_tableStorage = static_cast<ThermalTables*>(malloc(sizeof(ThermalTables)));
#endif
  if (g_tableEffect == effect && (g_tables || !g_tableStorage)) return;
  if (g_tableStorage) {
    for (int v = 0; v < 256; ++v) {
      const uint8_t b = static_cast<uint8_t>(v);
      g_tableStorage->colourByHeat[v] = effect == 0U ? fireColour(b) : lavaColour(b);
      g_tableStorage->crustByPlate[v] = smoothByte(117U, 174U, b);
    }
  }
  g_tables = g_tableStorage;
  g_tableEffect = effect;
}

// Landscape row renderers. renderThermalFx() validates x < 320 and y < 240,
// so gx <= 79 and gy <= 59 and gridSample()'s edge branch never fires; the
// interpolation below is the same lerp8 sequence without that branch.
struct GridRow {
  const uint8_t* top;
  const uint8_t* bottom;
  uint8_t ty;
};

inline GridRow gridRow(const uint8_t* field, int y) {
  const int gy = y / kStep;
  GridRow row;
  row.top = field + gy * kGridWidth;
  row.bottom = row.top + kGridWidth;
  row.ty = static_cast<uint8_t>((y & 3) * 64);
  return row;
}

inline uint8_t gridRowSample(const GridRow& row, int x) {
  const int gx = x / kStep;
  const uint8_t tx = static_cast<uint8_t>((x & 3) * 64);
  const uint8_t top = lerp8(row.top[gx], row.top[gx + 1], tx);
  const uint8_t bottom = lerp8(row.bottom[gx], row.bottom[gx + 1], tx);
  return lerp8(top, bottom, row.ty);
}

void renderFireRow(uint16_t* out, int x0, int width, int y, uint32_t tick) {
  const GridRow heatRow = gridRow(g_fieldA, y);
  const GridRow detailRow = gridRow(g_fieldB, y);
  const int rise = static_cast<int>((tick % 480U) / 8U);
  const int cy = (y + rise) / 4;
  const int emberY = (y + rise) & 3;
  int block = -1;
  uint8_t ember = 0;
  for (int col = 0; col < width; ++col) {
    const int x = x0 + col;
    int heat = gridRowSample(heatRow, x);
    const int detail = gridRowSample(detailRow, x);
    heat += (detail - 128) / 5;
    uint8_t h = clamp8(heat);
    if (x / 4 != block) {
      block = x / 4;
      ember = hashCell(block, cy);
    }
    if (ember == 255U && h > 12U && ((x & 3) == ((ember >> 1) & 3)) &&
        (emberY == ((ember >> 3) & 3))) {
      h = 255U;
    }
    out[col] = g_tables ? g_tables->colourByHeat[h] : fireColour(h);
  }
}

void renderLavaRow(uint16_t* out, int x0, int width, int y, uint32_t tick) {
  const GridRow plateRow = gridRow(g_fieldA, y);
  const GridRow churnRow = gridRow(g_fieldB, y);
  const int ly = y % 12;
  int block = -1;
  uint8_t seed = 0;
  for (int col = 0; col < width; ++col) {
    const int x = x0 + col;
    const uint8_t plate = gridRowSample(plateRow, x);
    const uint8_t churn = gridRowSample(churnRow, x);
    const int distance = plate > 128U ? plate - 128 : 128 - plate;
    const uint8_t seam = clamp8(255 - distance * 9);
    const int heat = 35 + (static_cast<int>(churn) - 128) / 3 + seam * 3 / 4;
    const uint16_t molten = g_tables ? g_tables->colourByHeat[clamp8(heat)]
                                     : lavaColour(clamp8(heat));
    const uint8_t crust = g_tables ? g_tables->crustByPlate[plate]
                                   : smoothByte(117U, 174U, plate);
    const uint8_t crustMask = static_cast<uint8_t>(
        (static_cast<uint16_t>(crust) * (255U - seam) * 220U) / (255U * 255U));
    const int rough = (static_cast<int>(churn) - 128) / 8;
    const uint8_t cr = clamp8(18 + rough);
    const uint8_t cg = clamp8(7 + rough / 3);
    const uint8_t cb = clamp8(8 + rough / 4);
    const uint16_t crustColour = pack565(cr, cg, cb);
    uint16_t colour = mix565(molten, crustColour, crustMask);

    if (x / 12 != block) {
      block = x / 12;
      seed = hashCell(block, y / 12);
    }
    if (seed > 251U) {
      const uint32_t phase = (tick / 2U + seed) % 96U;
      const int lx = x % 12;
      const int cx = 3 + (seed & 3U);
      const int cy = 3 + ((seed >> 2) & 3U);
      const int dx = lx - cx;
      const int dy = ly - cy;
      const int radius2 = dx * dx + dy * dy;
      if (phase >= 88U && radius2 <= 2 && seam > 55U) {
        colour = pack565(255U, 238U, 142U);
      } else if (phase >= 86U && radius2 <= 5 && seam > 85U) {
        colour = mix565(colour, pack565(255U, 126U, 22U), 150U);
      }
    }
    out[col] = colour;
  }
}

}  // namespace

void prepareThermalFx(uint32_t tick, unsigned effect) {
  if (effect >= kThermalFxCount) return;
  if (g_prepared && !g_preparedPortrait && tick == g_preparedTick &&
      effect == g_preparedEffect) return;
  if (effect == 0U) buildFire(tick);
  else buildLava(tick);
  g_preparedTick = tick;
  g_preparedEffect = effect;
  g_prepared = true;
  g_preparedPortrait = false;
}

void renderThermalFx(uint16_t* dst, int x0, int y0, int width, int rows,
                     uint32_t tick, unsigned effect) {
  if (dst == 0 || effect >= kThermalFxCount || width <= 0 || rows <= 0 ||
      x0 < 0 || y0 < 0 || width > kWidth || rows > kHeight ||
      x0 > kWidth - width || y0 > kHeight - rows) return;
  prepareThermalFx(tick, effect);
  selectThermalTables(effect);
  for (int row = 0; row < rows; ++row) {
    const int y = y0 + row;
    uint16_t* out = dst + static_cast<size_t>(row) * width;
    if (effect == 0U) renderFireRow(out, x0, width, y, tick);
    else renderLavaRow(out, x0, width, y, tick);
  }
}

void renderThermalFirePortrait(uint16_t* dst, int x0, int y0, int width,
                               int rows, uint32_t tick) {
  if (dst == nullptr || width <= 0 || rows <= 0 || x0 < 0 || y0 < 0 ||
      width > kPortraitWidth || rows > kPortraitHeight ||
      x0 > kPortraitWidth - width || y0 > kPortraitHeight - rows) return;
  if (!g_prepared || !g_preparedPortrait || g_preparedTick != tick ||
      g_preparedEffect != 0U) {
    buildFirePortrait(tick);
    g_preparedTick = tick;
    g_preparedEffect = 0U;
    g_prepared = true;
    g_preparedPortrait = true;
  }
  for (int row = 0; row < rows; ++row) {
    const int y = y0 + row;
    uint16_t* out = dst + static_cast<size_t>(row) * width;
    for (int col = 0; col < width; ++col) {
      out[col] = firePixelPortrait(x0 + col, y, tick);
    }
  }
}

const char* thermalFxName(unsigned effect) {
  static const char* const names[kThermalFxCount] = {"fire", "lava"};
  return effect < kThermalFxCount ? names[effect] : "invalid";
}

size_t thermalFxStateBytes() {
  return sizeof(g_fieldA) + sizeof(g_fieldB);
}

}  // namespace vl
