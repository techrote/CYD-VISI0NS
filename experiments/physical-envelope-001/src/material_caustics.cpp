#include "material_caustics.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>

#include "material_noise_cache.h"

namespace vl {
namespace {

constexpr int kGridStep = 4;
constexpr int kGridWidth = kCausticsFxWidth / kGridStep + 1;
constexpr int kGridHeight = kCausticsFxHeight / kGridStep + 1;
constexpr int kGridSize = kGridWidth * kGridHeight;

// Two compact scalar planes carry geometry; RGB565 is expanded per pixel.
// There is no retained framebuffer and no dynamic allocation.
#if defined(ARDUINO_ARCH_ESP32)
uint8_t* g_fieldA = nullptr;
uint8_t* g_fieldB = nullptr;
uint8_t* g_ownedStorage = nullptr;
#else
uint8_t g_hostFieldStorage[2 * kGridSize];
uint8_t* g_fieldA = g_hostFieldStorage;
uint8_t* g_fieldB = g_hostFieldStorage + kGridSize;
#endif
uint32_t g_preparedTick = 0;
bool g_prepared = false;

int32_t floorQ8(int32_t value) {
  int32_t whole = value / 256;
  if (value < 0 && (value % 256) != 0) --whole;
  return whole;
}

uint8_t smoothQ8(uint8_t value) {
  const uint32_t t = value;
  const uint32_t curved = (t * t * (768U - 2U * t) + 32768U) >> 16;
  return static_cast<uint8_t>(curved > 255U ? 255U : curved);
}

uint8_t mix8(uint8_t a, uint8_t b, uint8_t amount) {
  const uint32_t mixed = static_cast<uint32_t>(a) * (256U - amount) +
                         static_cast<uint32_t>(b) * amount + 128U;
  return static_cast<uint8_t>(mixed >> 8);
}

uint8_t hashCell(int32_t x, int32_t y) {
  uint32_t h = static_cast<uint32_t>(x) * 0x9e3779b1U;
  h ^= static_cast<uint32_t>(y) * 0x85ebca77U;
  h ^= h >> 16;
  h *= 0x7feb352dU;
  h ^= h >> 15;
  h *= 0x846ca68bU;
  h ^= h >> 16;
  return static_cast<uint8_t>(h >> 24);
}

typedef NoiseCorners<uint8_t, int32_t> NoiseCache;

struct WarpedCaches {
  NoiseCache warpX;
  NoiseCache warpY;
  NoiseCache octave[3];
};

uint8_t valueNoise(NoiseCache& cache, int32_t xQ8, int32_t yQ8) {
  const int32_t cellX = floorQ8(xQ8);
  const int32_t cellY = floorQ8(yQ8);
  const uint8_t blendX = smoothQ8(static_cast<uint8_t>(xQ8 - cellX * 256));
  const uint8_t blendY = smoothQ8(static_cast<uint8_t>(yQ8 - cellY * 256));
  noiseCorners(cache, cellX, cellY, [](int32_t hx, int32_t hy) { return hashCell(hx, hy); });
  const uint8_t top = mix8(cache.a, cache.b, blendX);
  const uint8_t bottom = mix8(cache.c, cache.d, blendX);
  return mix8(top, bottom, blendY);
}

uint8_t fbm(WarpedCaches& caches, int32_t xQ8, int32_t yQ8) {
  const uint8_t broad = valueNoise(caches.octave[0], xQ8, yQ8);
  const uint8_t middle = valueNoise(caches.octave[1], xQ8 * 2 + 3127, yQ8 * 2 + 1279);
  const uint8_t fine = valueNoise(caches.octave[2], xQ8 * 4 + 1741, yQ8 * 4 + 5933);
  return static_cast<uint8_t>((55U * broad + 30U * middle + 15U * fine + 50U) /
                              100U);
}

uint8_t warpedField(WarpedCaches& caches, int32_t xQ8, int32_t yQ8, uint32_t phase,
                    int32_t seed) {
  const int32_t t = static_cast<int32_t>(phase & 65535U);
  const uint8_t warpX = valueNoise(caches.warpX, xQ8 * 3 / 4 + t,
                                   yQ8 * 3 / 4 - t / 2);
  const uint8_t warpY = valueNoise(caches.warpY, xQ8 * 3 / 4 + seed - t * 2 / 3,
                                   yQ8 * 3 / 4 + seed / 2 + t / 3);
  const int32_t bendX = (static_cast<int32_t>(warpX) - 128) * 4;
  const int32_t bendY = (static_cast<int32_t>(warpY) - 128) * 4;
  return fbm(caches, xQ8 + bendX + t / 5,
             yQ8 + bendY - t / 9);
}

uint8_t gridSample(const uint8_t* field, int x, int y) {
  const int gx = x / kGridStep;
  const int gy = y / kGridStep;
  const unsigned fx = static_cast<unsigned>(x % kGridStep);
  const unsigned fy = static_cast<unsigned>(y % kGridStep);
  const int at = gy * kGridWidth + gx;
  const unsigned top = static_cast<unsigned>(field[at]) * (kGridStep - fx) +
                       static_cast<unsigned>(field[at + 1]) * fx;
  const unsigned bottom =
      static_cast<unsigned>(field[at + kGridWidth]) * (kGridStep - fx) +
      static_cast<unsigned>(field[at + kGridWidth + 1]) * fx;
  return static_cast<uint8_t>((top * (kGridStep - fy) + bottom * fy + 8U) >> 4);
}

unsigned smoothRange(unsigned value, unsigned low, unsigned high) {
  if (value <= low) return 0U;
  if (value >= high) return 255U;
  const unsigned t = ((value - low) * 256U) / (high - low);
  const unsigned curved = (t * t * (768U - 2U * t) + 32768U) >> 16;
  return curved > 255U ? 255U : curved;
}

unsigned contour(uint8_t field, unsigned count, unsigned halfWidth) {
  const unsigned phase = (static_cast<unsigned>(field) * 257U * count) & 65535U;
  const unsigned distance = std::min(phase, 65535U - phase);
  return 255U - smoothRange(distance, halfWidth / 4U,
                            halfWidth + halfWidth / 2U);
}

unsigned tri(uint32_t phase) {
  phase &= 65535U;
  return phase < 32768U ? phase * 2U : (65535U - phase) * 2U;
}

uint16_t pack565(unsigned red, unsigned green, unsigned blue) {
  red = std::min(255U, red);
  green = std::min(255U, green);
  blue = std::min(255U, blue);
  return static_cast<uint16_t>(((red * 31U + 127U) / 255U << 11) |
                               ((green * 63U + 127U) / 255U << 5) |
                               ((blue * 31U + 127U) / 255U));
}

uint16_t causticPixel(int x, int y, uint8_t a, uint8_t b, uint32_t tick) {
  const unsigned difference = a > b ? a - b : b - a;
  const unsigned overlap = 255U - smoothRange(difference, 12U, 78U);
  const unsigned curveA = contour(a, 4U, 4600U);
  const unsigned curveB = contour(b, 7U, 2500U);

  // The field sum bends the local film hue with the caustic geometry. Three
  // phase-shifted triangle waves provide a small integer rainbow palette.
  const uint32_t huePhase = static_cast<uint32_t>(a) * 251U +
      static_cast<uint32_t>(b) * 173U + tick * 12U +
      static_cast<uint32_t>(x - y / 3) * 109U;
  const unsigned hueR = tri(huePhase) >> 8;
  const unsigned hueG = tri(huePhase + 21845U) >> 8;
  const unsigned hueB = tri(huePhase + 43690U) >> 8;
  const unsigned filament = std::min(255U,
      (overlap * (96U + (curveA >> 2)) >> 8) + (curveB >> 2));
  const unsigned depth = static_cast<unsigned>(std::min(y, 220)) * 21U / 220U;

  unsigned red = 3U + (hueR * filament >> 9) + (curveB >> 5);
  unsigned green = 10U + (hueG * filament >> 8) + (curveA >> 3);
  unsigned blue = 28U + (hueB * filament >> 8) + (curveB >> 2);
  green = green > depth ? green - depth : 0U;
  blue = blue > depth / 2U ? blue - depth / 2U : 0U;

  // Sparse pearls are tied to stable spatial cells and only light when the
  // moving scalar fields align, so detail shimmers instead of re-randomizing.
  const uint32_t seed = static_cast<uint32_t>(x) * 0x9e3779b1U ^
                        static_cast<uint32_t>(y) * 0x85ebca77U;
  const unsigned pearlPhase = tri(seed + tick * 47U +
                                   static_cast<uint32_t>(a) * 311U);
  if ((seed & 1023U) == 37U && pearlPhase > 60500U && overlap > 176U) {
    red += 76U;
    green += 104U;
    blue += 112U;
  }
  return pack565(red, green, blue);
}

}  // namespace

void setCausticsFxStorage(uint8_t* storage, size_t bytes) {
  if (!storage || bytes < static_cast<size_t>(2 * kGridSize)) return;
  if (g_fieldA != storage || g_fieldB != storage + kGridSize) {
#if defined(ARDUINO_ARCH_ESP32)
    if (g_ownedStorage) {
      std::free(g_ownedStorage);
      g_ownedStorage = nullptr;
    }
#endif
    g_fieldA = storage;
    g_fieldB = storage + kGridSize;
    g_prepared = false;
  }
}

void prepareCausticsFx(uint32_t tick) {
#if defined(ARDUINO_ARCH_ESP32)
  if (!g_fieldA) {
    g_ownedStorage = static_cast<uint8_t*>(std::malloc(2 * kGridSize));
    if (g_ownedStorage) {
      g_fieldA = g_ownedStorage;
      g_fieldB = g_ownedStorage + kGridSize;
    }
  }
#endif
  if (!g_fieldA || !g_fieldB) return;
  if (g_prepared && tick == g_preparedTick) return;
  const uint32_t phaseA = tick * 2U;
  const uint32_t phaseB = tick * 3U + 17311U;
  WarpedCaches aCache = {}, bCache = {};
  for (int gy = 0; gy < kGridHeight; ++gy) {
    const int y = gy * kGridStep;
    for (int gx = 0; gx < kGridWidth; ++gx) {
      const int x = gx * kGridStep;
      const int32_t ax = x * 256 / 20;
      const int32_t ay = y * 256 / 18;
      const int32_t bx = x * 256 / 13;
      const int32_t by = y * 256 / 23;
      const int index = gy * kGridWidth + gx;
      g_fieldA[index] = warpedField(aCache, ax, ay, phaseA, 12719);
      g_fieldB[index] = warpedField(bCache, bx, by, phaseB, 29437);
    }
  }
  g_preparedTick = tick;
  g_prepared = true;
}

void renderCausticsFx(uint16_t* dst, int x0, int y0, int width, int rows,
                      uint32_t tick) {
  if (!dst || x0 < 0 || y0 < 0 || width <= 0 || rows <= 0 ||
      x0 > kCausticsFxWidth || y0 > kCausticsFxHeight ||
      width > kCausticsFxWidth - x0 || rows > kCausticsFxHeight - y0) {
    return;
  }
  prepareCausticsFx(tick);
  if (!g_fieldA || !g_fieldB || !g_prepared) return;
  for (int row = 0; row < rows; ++row) {
    const int y = y0 + row;
    uint16_t* out = dst + static_cast<size_t>(row) * static_cast<size_t>(width);
    for (int col = 0; col < width; ++col) {
      const int x = x0 + col;
      out[col] = causticPixel(x, y, gridSample(g_fieldA, x, y),
                              gridSample(g_fieldB, x, y), tick);
    }
  }
}

size_t causticsFxStateBytes() {
  return 2U * static_cast<size_t>(kGridSize) + sizeof(g_preparedTick) +
         sizeof(g_prepared);
}

}  // namespace vl
