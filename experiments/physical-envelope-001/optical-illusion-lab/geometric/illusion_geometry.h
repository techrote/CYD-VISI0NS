#pragma once

// Four deterministic, native-resolution optical illusion scenes for the
// original ESP32 CYD. No framebuffer, heap allocation, floating point, or
// display dependency is required: render a bounded row strip into RGB565 RAM.

#include <stddef.h>
#include <stdint.h>

namespace illusion_geometry {

static const int kWidth = 320;
static const int kHeight = 240;

enum class Effect : uint8_t {
  CafeWall = 0,
  Zollner = 1,
  Poggendorff = 2,
  MoireBitplanes = 3,
};

enum class Motion : int8_t {
  Static = 0,
  Augment = 1,
  Cancel = -1,
};

struct Params {
  uint8_t strength;  // 0..255: illusion strength at phase 0/255
  uint8_t phase;     // 0..255: slow controller-owned cycle position
  Motion motion;     // Static, augment toward full strength, or cancel to 0

  Params() : strength(192), phase(0), motion(Motion::Static) {}
};

static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return static_cast<uint16_t>(((static_cast<uint16_t>(r) & 0xF8u) << 8) |
                               ((static_cast<uint16_t>(g) & 0xFCu) << 3) |
                               (static_cast<uint16_t>(b) >> 3));
}

static inline int absInt(int v) { return v < 0 ? -v : v; }

static inline int minInt(int a, int b) { return a < b ? a : b; }

static inline int positiveMod(int v, int modulus) {
  const int r = v % modulus;
  return r < 0 ? r + modulus : r;
}

// This triangle is zero at phase 0/255 and peaks at 127/128. The caller
// controls speed by how often it advances phase; Moire offsets use this same
// envelope so all animated geometry returns exactly to its endpoint state.
static inline uint8_t phaseEnvelope(const Params &p) {
  if (p.motion == Motion::Static) return 0;
  const int wave = p.phase <= 127
                       ? (static_cast<int>(p.phase) * 255 + 63) / 127
                       : ((255 - static_cast<int>(p.phase)) * 255 + 63) / 127;
  return static_cast<uint8_t>(wave);
}

static inline uint8_t effectiveStrength(const Params &p) {
  const int base = p.strength;
  if (p.motion == Motion::Static) return p.strength;
  const int wave = phaseEnvelope(p);
  if (p.motion == Motion::Augment) {
    return static_cast<uint8_t>(base + ((255 - base) * wave) / 255);
  }
  return static_cast<uint8_t>(base - (base * wave) / 255);
}

static inline void cafeWallRows(uint16_t *dst, int firstRow, int rowCount,
                                uint8_t level) {
  const int rowShift = (static_cast<int>(level) * 16 + 127) / 255;
  const uint16_t mortar = rgb565(118, 132, 137);
  const uint16_t pale = rgb565(235, 229, 210);
  const uint16_t dark = rgb565(24, 34, 45);
  for (int y = firstRow; y < firstRow + rowCount; ++y) {
    const int row = y >> 5;
    const int localY = y & 31;
    uint16_t *line = dst + (y - firstRow) * kWidth;
    for (int x = 0; x < kWidth; ++x) {
      const int shift = (row & 1) ? rowShift : 0;
      const int shiftedX = x + shift;
      const int localX = shiftedX & 31;
      const int column = shiftedX >> 5;
      if (localY < 2 || localX < 2) {
        line[x] = mortar;
      } else {
        line[x] = ((row + column) & 1) ? pale : dark;
      }
    }
  }
}

static inline void zollnerRows(uint16_t *dst, int firstRow, int rowCount,
                               uint8_t level) {
  const uint16_t background = rgb565(13, 22, 35);
  const uint16_t guide = rgb565(221, 222, 208);
  const uint16_t hatchA = rgb565(91, 215, 205);
  const uint16_t hatchB = rgb565(245, 156, 102);
  const int hatchHalfWidth = (static_cast<int>(level) * 20) / 255;
  const int majorPeriod = 42 * 32;
  const int hatchPeriod = 29 * 8;

  for (int y = firstRow; y < firstRow + rowCount; ++y) {
    uint16_t *line = dst + (y - firstRow) * kWidth;
    for (int x = 0; x < kWidth; ++x) {
      // The long guidelines are nearly horizontal. Short, steep hatch marks
      // cross each one; their contrast and stroke width set illusion strength.
      const int u = y * 32 - x * 3 + 4096;
      const int majorRemainder = positiveMod(u, majorPeriod);
      const int majorDistance = minInt(majorRemainder, majorPeriod - majorRemainder);
      const int majorIndex = u / majorPeriod;
      const int h = ((majorIndex & 1) ? (x * 8 + y * 21)
                                      : (x * 8 - y * 21)) + 9000;
      const int hatchRemainder = positiveMod(h, hatchPeriod);
      const int hatchDistance = minInt(hatchRemainder, hatchPeriod - hatchRemainder);

      if (majorDistance <= 27) {
        line[x] = guide;
      } else if (hatchHalfWidth > 0 && majorDistance <= 9 * 32 &&
                 hatchDistance <= hatchHalfWidth) {
        line[x] = ((u / majorPeriod + x / 24) & 1) ? hatchA : hatchB;
      } else {
        line[x] = background;
      }
    }
  }
}

static inline void poggendorffRows(uint16_t *dst, int firstRow, int rowCount,
                                   uint8_t level) {
  const uint16_t background = rgb565(18, 29, 43);
  const uint16_t lineA = rgb565(255, 193, 111);
  const uint16_t lineB = rgb565(114, 222, 232);
  const uint16_t slab = rgb565(77, 89, 111);
  const uint16_t slabLit = rgb565(111, 129, 151);
  const uint16_t slabShade = rgb565(47, 59, 78);
  const int halfWidth = 1 + (static_cast<int>(level) * 22) / 255;

  for (int y = firstRow; y < firstRow + rowCount; ++y) {
    uint16_t *line = dst + (y - firstRow) * kWidth;
    const int center = 160 + (120 - y) / 24;
    const int left = center - halfWidth;
    const int right = center + halfWidth;
    for (int x = 0; x < kWidth; ++x) {
      uint16_t color = background;
      const int yA = 22 + (x >> 1);
      const int yB = 70 + (x >> 1);
      if (absInt(y - yA) <= 2) color = lineA;
      if (absInt(y - yB) <= 2) color = lineB;

      // The same uninterrupted straight lines are covered by the angled slab.
      // The panel's growing width strengthens the classic displacement illusion.
      if (y >= 12 && y <= 228 && x >= left && x <= right) {
        if (x == left || x == right) color = rgb565(168, 184, 196);
        else if (x == left + 2) color = slabLit;
        else if (x == right - 2) color = slabShade;
        else color = slab;
      }
      line[x] = color;
    }
  }
}

static inline void moireRows(uint16_t *dst, int firstRow, int rowCount,
                             uint8_t level, const Params &p) {
  const uint16_t both = rgb565(241, 177, 82);
  const uint16_t aOnly = rgb565(166, 111, 219);
  const uint16_t bOnly = rgb565(75, 208, 222);
  const uint16_t neither = rgb565(10, 17, 33);
  const int slopeDelta = (static_cast<int>(level) * 4 + 127) / 255;
  // Motion drifts the second binary plane by at most one grating period. The
  // offset collapses with cancellation, so its large-scale beat also vanishes.
  const int phaseOffset = (static_cast<int>(phaseEnvelope(p)) * level) / 255;

  for (int y = firstRow; y < firstRow + rowCount; ++y) {
    uint16_t *line = dst + (y - firstRow) * kWidth;
    const int planeAY = y * 8;
    const int planeBY = y * (8 + slopeDelta) + phaseOffset;
    for (int x = 0; x < kWidth; ++x) {
      const int a = ((x * 32 + planeAY) >> 9) & 1;
      const int b = ((x * 32 + planeBY) >> 9) & 1;
      line[x] = (a && b) ? both : (a ? aOnly : (b ? bOnly : neither));
    }
  }
}

// Render up to rowCount full-width rows starting at firstRow. dst must contain
// at least (clamped row count * 320) uint16_t elements. Coordinates never scale.
// Passing a strip such as eight rows needs only 5,120 bytes of RGB565 scratch.
static inline int renderRows(Effect effect, uint16_t *dst, int firstRow,
                             int rowCount, const Params &params) {
  if (!dst || rowCount <= 0 || firstRow >= kHeight || firstRow < 0) return 0;
  if (rowCount > kHeight - firstRow) rowCount = kHeight - firstRow;
  const uint8_t level = effectiveStrength(params);
  switch (effect) {
    case Effect::CafeWall:
      cafeWallRows(dst, firstRow, rowCount, level);
      break;
    case Effect::Zollner:
      zollnerRows(dst, firstRow, rowCount, level);
      break;
    case Effect::Poggendorff:
      poggendorffRows(dst, firstRow, rowCount, level);
      break;
    case Effect::MoireBitplanes:
      moireRows(dst, firstRow, rowCount, level, params);
      break;
    default:
      return 0;
  }
  return rowCount;
}

}  // namespace illusion_geometry
