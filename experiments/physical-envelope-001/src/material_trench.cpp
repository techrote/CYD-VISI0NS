#include "material_trench.h"

namespace vl {
namespace {

constexpr int kVanishingX = 160;
constexpr int kVanishingY = 106;
constexpr int kProjection = 120;

constexpr uint16_t rgb565(unsigned r, unsigned g, unsigned b) {
  return static_cast<uint16_t>(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

const uint16_t kSurface[7][4] = {
    {rgb565(20, 24, 48), rgb565(28, 34, 64), rgb565(43, 52, 84), rgb565(60, 71, 105)},
    {rgb565(18, 28, 50), rgb565(27, 41, 66), rgb565(45, 61, 86), rgb565(66, 84, 111)},
    {rgb565(10, 19, 35), rgb565(21, 34, 51), rgb565(36, 53, 73), rgb565(54, 75, 96)},
    {rgb565(14, 26, 42), rgb565(27, 43, 61), rgb565(45, 65, 86), rgb565(66, 88, 111)},
    {rgb565(10, 22, 58), rgb565(18, 38, 88), rgb565(31, 61, 124), rgb565(54, 87, 153)},
    {rgb565(18, 18, 53), rgb565(32, 28, 82), rgb565(54, 45, 115), rgb565(83, 69, 147)},
    {rgb565(31, 20, 29), rgb565(57, 32, 33), rgb565(91, 52, 37), rgb565(135, 80, 45)},
};

const uint16_t kBlueBright = rgb565(94, 184, 246);
const uint16_t kViolet = rgb565(87, 76, 155);
const uint16_t kAmber = rgb565(213, 112, 36);
const uint16_t kAmberBright = rgb565(255, 197, 83);
const uint16_t kWash[4] = {
    rgb565(8, 19, 47), rgb565(12, 30, 69), rgb565(19, 44, 93), rgb565(29, 61, 116)};
const uint16_t kGate = rgb565(57, 83, 146);
const uint16_t kTarget = rgb565(112, 92, 174);
const uint16_t kBlock[4] = {
    rgb565(12, 20, 43), rgb565(20, 34, 66),
    rgb565(33, 52, 91), rgb565(51, 76, 118)};
const uint16_t kOverhang[4] = {
    rgb565(17, 17, 42), rgb565(29, 28, 63),
    rgb565(46, 42, 91), rgb565(68, 58, 119)};

constexpr unsigned kPatchMinDy = 4U;
constexpr unsigned kPatchMaxDy = 64U;
constexpr unsigned kPatchDyCount = kPatchMaxDy - kPatchMinDy + 1U;
constexpr unsigned kPatchBytesPerRow = kTrenchFlightWidth / 4U;

struct TrenchPatchCache {
  uint8_t packed[kPatchDyCount][kPatchBytesPerRow];
  uint32_t progress;
  int32_t sceneCenter;
  bool valid;
};

static_assert(sizeof(TrenchPatchCache) == kTrenchFlightPatchCacheBytes,
              "trench cache SRAM accounting must remain exact");

TrenchPatchCache gPatchCache{};

enum LayerMask {
  kLayerBlue = 1U << 0,
  kLayerAmber = 1U << 1,
  kLayerBevel = 1U << 2,
  kLayerTarget = 1U << 3,
  kLayerWash = 1U << 4,
  kLayerGate = 1U << 5,
  kLayerBlock = 1U << 6,
  kLayerOverhang = 1U << 7,
};

inline int absI(int value) { return value < 0 ? -value : value; }

inline int maxI(int a, int b) { return a > b ? a : b; }

inline uint32_t hash2(int x, int y) {
  uint32_t h = static_cast<uint32_t>(x) * 0x9e3779b1U;
  h ^= static_cast<uint32_t>(y) * 0x85ebca77U;
  h ^= h >> 16;
  h *= 0x7feb352dU;
  h ^= h >> 15;
  h *= 0x846ca68bU;
  return h ^ (h >> 16);
}

inline unsigned tri16(uint32_t phase);

inline unsigned patch2(int rayX, unsigned depth, uint32_t progress) {
  // Two continuous, low-frequency triangular fields create broad material
  // variation. Their curved world-space coordinates avoid independent X/Y
  // cells, so the planes do not form a tile or checker pattern.
  const int bend = (rayX * rayX / 384 + static_cast<int>(depth >> 5)) & 255;
  const uint32_t phaseA = static_cast<uint32_t>(rayX * 37 +
      static_cast<int>(depth >> 2) * 3 + bend * 11) + progress * 19U;
  const uint32_t phaseB = static_cast<uint32_t>(rayX * 17 -
      static_cast<int>(depth >> 3) * 5 - bend * 7) + progress * 9U;
  const unsigned fieldA = tri16(phaseA) >> 14;
  const unsigned fieldB = tri16(phaseB) >> 14;
  return (fieldA * 2U + fieldB + 1U) / 3U;
}

void packPatchValue(uint8_t* packedRow, int x, unsigned value) {
  const unsigned shift = static_cast<unsigned>(x & 3) * 2U;
  packedRow[x >> 2] = static_cast<uint8_t>(packedRow[x >> 2] |
      static_cast<uint8_t>((value & 3U) << shift));
}

void preparePatchCache(int sceneCenter, uint32_t progress) {
  if (gPatchCache.valid && gPatchCache.progress == progress &&
      gPatchCache.sceneCenter == sceneCenter) {
    return;
  }
  for (unsigned dy = kPatchMinDy; dy <= kPatchMaxDy; ++dy) {
    uint8_t* const packedRow = gPatchCache.packed[dy - kPatchMinDy];
    for (unsigned i = 0; i < kPatchBytesPerRow; ++i) packedRow[i] = 0U;
    const unsigned depth = 65536U / (dy + 5U);
    const int stepWhole = 120 / static_cast<int>(dy);
    const int stepRemainder = 120 % static_cast<int>(dy);

    int rayX = 0;
    int remainder = 0;
    for (int x = sceneCenter; x < kTrenchFlightWidth; ++x) {
      packPatchValue(packedRow, x, patch2(rayX, depth, progress));
      rayX += stepWhole;
      remainder += stepRemainder;
      if (remainder >= static_cast<int>(dy)) {
        ++rayX;
        remainder -= static_cast<int>(dy);
      }
    }

    const int firstLeftX = sceneCenter - 1;
    const int numerator = (sceneCenter - firstLeftX) * 120;
    rayX = -(numerator / static_cast<int>(dy));
    remainder = numerator % static_cast<int>(dy);
    for (int x = firstLeftX; x >= 0; --x) {
      packPatchValue(packedRow, x, patch2(rayX, depth, progress));
      rayX -= stepWhole;
      remainder += stepRemainder;
      if (remainder >= static_cast<int>(dy)) {
        --rayX;
        remainder -= static_cast<int>(dy);
      }
    }
  }
  gPatchCache.progress = progress;
  gPatchCache.sceneCenter = sceneCenter;
  gPatchCache.valid = true;
}

inline unsigned cachedPatchValue(const uint8_t* packedRow, int x) {
  const unsigned shift = static_cast<unsigned>(x & 3) * 2U;
  return (packedRow[x >> 2] >> shift) & 3U;
}

inline unsigned tri16(uint32_t phase) {
  phase &= 65535U;
  return phase < 32768U ? phase * 2U : (65535U - phase) * 2U;
}

void makeObstacles(uint32_t tick, uint32_t progressQ8,
                   TrenchFlightObstacle out[kTrenchFlightObstacleCount]) {
  const uint32_t gatePeriodQ8 = 240U * 256U;
  const uint32_t gatePhaseQ8 = ((progressQ8 % gatePeriodQ8) * 2U) % gatePeriodQ8;
  const uint32_t craftPeriodQ8 = 360U * 256U;
  const uint32_t craftPhaseQ8 = ((progressQ8 % craftPeriodQ8) * 3U) % craftPeriodQ8;
  TrenchFlightObstacle& gate = out[0];
  gate.type = kTrenchFlightGate;
  const int gateLane = -30 +
      static_cast<int>((tri16(tick * 41U + 11000U) >> 10) & 15U) - 7;
  gate.lateralCenterQ8 = static_cast<int16_t>(gateLane * 256);
  gate.verticalCenterQ8 = 12U * 256U;
  gate.halfWidthQ8 = 70U * 256U;
  gate.halfHeightQ8 = 34U * 256U;
  gate.openingWidthQ8 = 110U * 256U;
  gate.depthQ8 = (320U * 256U) - gatePhaseQ8;

  TrenchFlightObstacle& craft = out[1];
  craft.type = kTrenchFlightCraft;
  const int craftLane = 18 +
      static_cast<int>((tri16(tick * 71U + 7000U) >> 10) & 15U) - 7;
  craft.lateralCenterQ8 = static_cast<int16_t>(craftLane * 256);
  craft.verticalCenterQ8 = 7U * 256U;
  craft.halfWidthQ8 = 28U * 256U;
  craft.halfHeightQ8 = 18U * 256U;
  craft.openingWidthQ8 = 0U;
  craft.depthQ8 = (430U * 256U) - craftPhaseQ8;

  TrenchFlightObstacle& wall = out[2];
  wall.type = kTrenchFlightWallBlock;
  const uint32_t wallPeriodQ8 = 280U * 256U;
  const uint32_t wallPhaseQ8 = ((progressQ8 % wallPeriodQ8) * 2U) % wallPeriodQ8;
  const int wallLane = -96 +
      static_cast<int>((tri16(tick * 53U + 5000U) >> 11) & 7U) - 3;
  wall.lateralCenterQ8 = static_cast<int16_t>(wallLane * 256);
  wall.verticalCenterQ8 = 14U * 256U;
  wall.halfWidthQ8 = 22U * 256U;
  wall.halfHeightQ8 = 44U * 256U;
  wall.openingWidthQ8 = 0U;
  wall.depthQ8 = (360U * 256U) - wallPhaseQ8;

  TrenchFlightObstacle& overhead = out[3];
  overhead.type = kTrenchFlightOverhang;
  const uint32_t overheadPeriodQ8 = 340U * 256U;
  const uint32_t overheadPhaseQ8 = ((progressQ8 % overheadPeriodQ8) * 3U) % overheadPeriodQ8;
  const int overheadLane = 56 +
      static_cast<int>((tri16(tick * 67U + 9000U) >> 11) & 7U) - 3;
  overhead.lateralCenterQ8 = static_cast<int16_t>(overheadLane * 256);
  overhead.verticalCenterQ8 = -30 * 256;
  overhead.halfWidthQ8 = 42U * 256U;
  overhead.halfHeightQ8 = 12U * 256U;
  overhead.openingWidthQ8 = 0U;
  overhead.depthQ8 = (420U * 256U) - overheadPhaseQ8;
}

inline int projectWorldValueQ8(uint16_t valueQ8, uint32_t depthQ8) {
  return static_cast<int>((static_cast<uint32_t>(valueQ8) * 120U) / depthQ8);
}

inline int projectSignedWorldValueQ8(int16_t valueQ8, uint32_t depthQ8) {
  return static_cast<int>((static_cast<int32_t>(valueQ8) * 120) /
                          static_cast<int32_t>(depthQ8));
}

struct ProjectedObstacle {
  uint8_t index;
  int centerX;
  int centerY;
  int halfWidth;
  int halfHeight;
};

struct TrenchRowContext {
  int deltaY;
  int dy;
  unsigned depth;
  uint32_t worldDepth;
  uint32_t segmentSeed;
  bool crossRib;
  int sweepScreen;
  uint8_t activeObjectCount;
  struct RowObject {
    struct Gate {
      int skew;
      int outerWidth;
      int thickness;
      int innerHeight;
      int innerWidth;
      int edgeOffset;
      int gapThreshold;
      bool brokenGap;
    };
    struct Craft {
      int hullWidth;
      int tailMin;
      int tailMax;
      bool wingRow;
      bool tailRow;
    };
    struct Solid {
      int bodyHalfWidth;
      int bevelThreshold;
      bool lateralNegative;
      bool upper;
    };
    union Geometry {
      Gate gate;
      Craft craft;
      Solid solid;
    } geometry;
    uint8_t position;
    uint8_t type;
    int centerX;
    int ty;
    int atY;
    int halfWidth;
    int halfHeight;
  } activeObjects[kTrenchFlightObstacleCount];
  const uint8_t* packedPatchRow;
  uint32_t facetABaseKey;
  uint32_t facetBBaseKey;
  uint16_t facetAWidth[3][4];
  uint16_t facetBWidth[2][4];
};

TrenchRowContext makeRowContext(int y, uint32_t tick, uint32_t travel) {
  TrenchRowContext row{};
  row.deltaY = y - kVanishingY;
  row.dy = absI(row.deltaY) + 3;
  row.depth = 65536U / static_cast<unsigned>(row.dy + 5);
  row.worldDepth = row.depth + travel;
  const unsigned segment = row.worldDepth >> 9;
  row.segmentSeed = hash2(static_cast<int>(segment), 0x51a7);
  const unsigned depthPhase = row.worldDepth & 511U;
  const unsigned ribWidth = 24U + ((row.segmentSeed >> 4) & 63U);
  row.crossRib = (row.segmentSeed & 15U) == 1U && depthPhase < ribWidth;
  const int sweep = static_cast<int>(tri16(tick * 137U) >> 9) - 64 +
                    static_cast<int>((row.depth >> 8) & 15U) - 7;
  row.sweepScreen = sweep * row.dy / kProjection;
  if (row.dy >= static_cast<int>(kPatchMinDy) &&
      row.dy <= static_cast<int>(kPatchMaxDy)) {
    row.packedPatchRow = gPatchCache.packed[row.dy -
        static_cast<int>(kPatchMinDy)];
  }
  row.facetABaseKey = row.worldDepth >> 15;
  row.facetBBaseKey = (row.worldDepth + 8192U) >> 16;
  for (unsigned keyOffset = 0; keyOffset < 3U; ++keyOffset) {
    const uint32_t key = (row.facetABaseKey + keyOffset) & 0x1ffffU;
    for (unsigned surface = 0; surface < 4U; ++surface) {
      row.facetAWidth[keyOffset][surface] = static_cast<uint16_t>(
          9000U + (hash2(static_cast<int>(key), surface + 0x71U) & 7167U));
    }
  }
  for (unsigned keyOffset = 0; keyOffset < 2U; ++keyOffset) {
    const uint32_t key = (row.facetBBaseKey + keyOffset) & 0xffffU;
    for (unsigned surface = 0; surface < 4U; ++surface) {
      row.facetBWidth[keyOffset][surface] = static_cast<uint16_t>(
          16000U + (hash2(static_cast<int>(key), surface + 0x2dU) & 12287U));
    }
  }
  return row;
}

void selectRowObjects(TrenchRowContext* row, int y, uint32_t progress,
                      const TrenchFlightObstacle obstacles[kTrenchFlightObstacleCount],
                      const ProjectedObstacle projected[kTrenchFlightObstacleCount],
                      uint8_t hiddenEncounterMask) {
  row->activeObjectCount = 0;
  for (uint8_t position = 0; position < kTrenchFlightObstacleCount; ++position) {
    const ProjectedObstacle& screen = projected[position];
    if (hiddenEncounterMask & static_cast<uint8_t>(1U << screen.index)) continue;
    const int ty = y - screen.centerY;
    const int atY = absI(ty);
    if (atY > screen.halfHeight) continue;

    TrenchRowContext::RowObject& active =
        row->activeObjects[row->activeObjectCount++];
    active = TrenchRowContext::RowObject{};
    active.position = position;
    active.type = static_cast<uint8_t>(obstacles[screen.index].type);
    active.centerX = screen.centerX;
    active.ty = ty;
    active.atY = atY;
    active.halfWidth = screen.halfWidth;
    active.halfHeight = screen.halfHeight;

    const TrenchFlightObstacle& encounter = obstacles[screen.index];
    if (encounter.type == kTrenchFlightGate) {
      TrenchRowContext::RowObject::Gate& gate = active.geometry.gate;
      gate.skew = ty * screen.halfWidth / maxI(1, screen.halfHeight * 3) +
          ty * atY * screen.halfWidth /
          maxI(1, screen.halfHeight * screen.halfHeight * 16);
      gate.outerWidth = screen.halfWidth *
          (7 * screen.halfHeight + 3 * (ty + screen.halfHeight)) /
          (10 * screen.halfHeight);
      gate.thickness = maxI(1, projectWorldValueQ8(
          2U * 256U, encounter.depthQ8));
      gate.innerHeight = screen.halfHeight - gate.thickness;
      const int centerOuterWidth = screen.halfWidth * 85 / 100;
      const int projectedOpeningHalf = projectWorldValueQ8(
          static_cast<uint16_t>(encounter.openingWidthQ8 / 2U),
          encounter.depthQ8);
      gate.innerWidth = maxI(0, projectedOpeningHalf * gate.outerWidth /
                                maxI(1, centerOuterWidth) - gate.thickness);
      const unsigned gapSector = (progress >> 3) & 3U;
      const unsigned gateSector = static_cast<unsigned>(
          (ty + screen.halfHeight) * 4 /
          maxI(1, screen.halfHeight * 2));
      gate.brokenGap = gateSector == gapSector;
      gate.gapThreshold = gate.innerWidth - gate.thickness * 2;
      gate.edgeOffset = ty / 3;
    } else if (encounter.type == kTrenchFlightCraft) {
      TrenchRowContext::RowObject::Craft& craft = active.geometry.craft;
      const int bodyHalfWidth = maxI(2, screen.halfWidth * 2 / 3);
      craft.hullWidth = ty <= 0 ?
          (bodyHalfWidth * (ty + screen.halfHeight)) /
              (screen.halfHeight + 1) :
          maxI(2, bodyHalfWidth - ty / 2);
      craft.wingRow = atY <= screen.halfHeight / 3;
      craft.tailRow = ty >= screen.halfHeight / 3 && ty <= screen.halfHeight;
      craft.tailMin = maxI(1, bodyHalfWidth / 3);
      craft.tailMax = maxI(2, bodyHalfWidth / 2);
    } else {
      TrenchRowContext::RowObject::Solid& solid = active.geometry.solid;
      const int bevel = maxI(1, screen.halfWidth / 5);
      const int capDepth = maxI(1, screen.halfHeight / 4);
      const int inset = atY > screen.halfHeight - capDepth ? bevel : 0;
      solid.bodyHalfWidth = maxI(1, screen.halfWidth - inset);
      solid.bevelThreshold = solid.bodyHalfWidth * 2 / 3;
      solid.lateralNegative = encounter.lateralCenterQ8 < 0;
      solid.upper = ty < 0;
    }
  }
}

void projectObstacles(uint32_t tick, int sceneCenter,
                      const TrenchFlightObstacle obstacles[kTrenchFlightObstacleCount],
                      ProjectedObstacle projected[kTrenchFlightObstacleCount]) {
  for (size_t i = 0; i < kTrenchFlightObstacleCount; ++i) {
    const TrenchFlightObstacle& obstacle = obstacles[i];
    ProjectedObstacle& screen = projected[i];
    screen.index = static_cast<uint8_t>(i);
    screen.centerX = sceneCenter + projectSignedWorldValueQ8(
        obstacle.lateralCenterQ8, obstacle.depthQ8);
    screen.centerY = kVanishingY + projectSignedWorldValueQ8(
        obstacle.verticalCenterQ8, obstacle.depthQ8);
    if (obstacle.type == kTrenchFlightCraft) {
      screen.centerY += static_cast<int>((tri16(tick * 73U + 19000U) >> 13) & 3U) - 1;
    }
    screen.halfWidth = maxI(1, projectWorldValueQ8(obstacle.halfWidthQ8,
                                                   obstacle.depthQ8));
    screen.halfHeight = maxI(1, projectWorldValueQ8(obstacle.halfHeightQ8,
                                                    obstacle.depthQ8));
  }
  for (size_t i = 1; i < kTrenchFlightObstacleCount; ++i) {
    size_t j = i;
    while (j > 0U && obstacles[projected[j - 1U].index].depthQ8 <
                         obstacles[projected[j].index].depthQ8) {
      const ProjectedObstacle swap = projected[j - 1U];
      projected[j - 1U] = projected[j];
      projected[j] = swap;
      --j;
    }
  }
}

uint16_t compose(uint8_t surface, unsigned grain, uint8_t mask) {
  // Each structure is a 1bpp logical layer. Broad low-bit facets form the
  // world surface, then the moving gate and craft occupy the foreground.
  if (mask & kLayerTarget) {
    if (mask & kLayerAmber) return kAmberBright;
    if (mask & kLayerBlue) return kBlueBright;
    return kTarget;
  }
  if (mask & kLayerGate) {
    if (mask & kLayerAmber) return kAmberBright;
    if (mask & kLayerBlue) return kBlueBright;
    return kGate;
  }
  if (mask & kLayerBlock) {
    if (mask & kLayerAmber) return kAmber;
    if (mask & kLayerBlue) return kBlueBright;
    return kBlock[grain & 3U];
  }
  if (mask & kLayerOverhang) {
    if (mask & kLayerAmber) return kAmber;
    if (mask & kLayerBlue) return kBlueBright;
    return kOverhang[grain & 3U];
  }
  if (mask & kLayerAmber) return kAmber;
  if (mask & kLayerBlue) return kBlueBright;
  if (mask & kLayerBevel) return kViolet;
  if (mask & kLayerWash) return kWash[grain & 3U];
  return kSurface[surface % 7U][grain & 3U];
}

uint16_t trenchPixel(int x, int rayX, int sceneCenter, uint32_t progress,
                     const TrenchRowContext& row) {
  const int deltaY = row.deltaY;
  const int across = absI(rayX);
  const uint32_t worldDepth = row.worldDepth;
  const uint32_t segmentSeed = row.segmentSeed;
  const bool crossRib = row.crossRib;

  uint8_t surface = 0;
  if (across > 106) surface = 1;                        // angular side walls
  else if (deltaY >= 0 && across < 58) surface = 3;    // central flight deck
  else if (deltaY >= 0) surface = 2;                   // lower trench floor
  else surface = 0;                                    // overhead tunnel

  unsigned grain = row.packedPatchRow ?
      cachedPatchValue(row.packedPatchRow, x) : patch2(rayX, row.depth, progress);
  if (surface == 0U && grain == 0U) grain = 1U;
  if (across > 288 && across < 8192) {
    // Distant side walls use only a few broad, unequal world planes. Opposite
    // phase offsets keep the left and right structures visibly asymmetric.
    const uint32_t wallCoord = worldDepth + static_cast<uint32_t>(across) *
        (rayX < 0 ? 5U : 9U) + (rayX < 0 ? 0U : 8192U);
    const unsigned wallBand = (wallCoord >> 14) & 3U;
    if (wallBand == 0U || wallBand == 2U) {
      surface = rayX < 0 ? 4 : 5;
      grain = 1U + (wallBand & 1U);
    } else {
      surface = 1;
      grain = 1U + ((wallBand >> 1) & 1U);
    }
  } else if (across > 42) {
    // Two broad slanted planes act as large wall/floor facets. Their unequal
    // periods and hashed widths make a small set of irregular facets.
    const uint32_t planeA = worldDepth + static_cast<uint32_t>(across) * 5U;
    const uint32_t planeB = worldDepth + static_cast<uint32_t>(across) * 3U + 8192U;
    const unsigned keyA = ((planeA >> 15) - row.facetABaseKey) & 0x1ffffU;
    const unsigned keyB = ((planeB >> 16) - row.facetBBaseKey) & 0xffffU;
    const unsigned widthA = row.facetAWidth[keyA][surface];
    const unsigned widthB = row.facetBWidth[keyB][surface];
    const bool facetA = (planeA & 32767U) < widthA;
    const bool facetB = (planeB & 65535U) > 65535U - widthB;
    if (facetA && facetB) {
      surface = 6;  // sparse warm plane where two oblique material layers meet
      if (grain < 3U) ++grain;
    } else if (facetA) {
      surface = 4;  // broad blue illuminated wall/floor plane
      if (grain < 3U) ++grain;
    } else if (facetB) {
      surface = 5;  // violet bevel plane
      if (grain > 0U) --grain;
    }
  }
  uint8_t mask = 0;
  // The tunnel walls extend to the viewport edges; this radius includes the
  // largest projected ray at native 320x240 so no large void wedges cut into
  // the world silhouette around the vanishing point.
  const bool inside = across < 8192;
  if (!inside) {
    // A near-black exterior remains visible beyond the corridor mouth.
    surface = 0;
    grain = 0;
  } else {
    // Long angular spars and narrow service channels follow the perspective
    // rays instead of forming a flat grid across the viewport.
    // Unequal left/right wall spars read as large near-to-far structural ribs.
    // Their broad low-bit planes carry the mass; only the inner edge is bright.
    const int ribCenter = rayX < 0 ? 146 : 174;
    const int ribDistance = absI(across - ribCenter);
    if (ribDistance < 20) surface = rayX < 0 ? 4 : 5;
    if (ribDistance <= 2) mask |= kLayerBevel;
    else if (ribDistance <= 4 && ((segmentSeed >> 7) & 1U)) mask |= kLayerBlue;

    // Cross braces compress toward the vanishing point. A sparse sequence of
    // warm and cool segments gives motion cues without a checker/grid motif.
    if (crossRib && across > 48 && across < 8190) {
      if (((segmentSeed >> 8) & 3U) == 1U && across > 111) mask |= kLayerAmber;
      else mask |= kLayerBevel;
    }
    // A broad moving wash sweeps along the trench walls and flight deck. Its
    // irregular patch edges are supplied by the two-bit material field above.
    const int sweepDistance = absI((x - sceneCenter) - row.sweepScreen);
    // Broad, low-contrast wall illumination follows the view as the craft
    // advances. Its 2-bit material field remains separate from the 1-bit wash.
    if (sweepDistance < 40 && grain >= 2U && across > 24) mask |= kLayerWash;
    if (sweepDistance < 8 && grain == 3U && across > 58 &&
        ((segmentSeed >> 12) & 7U) == 1U) mask |= kLayerAmber;
    if (sweepDistance < 3 && grain == 3U && across > 58 &&
        ((segmentSeed >> 15) & 3U) == 1U) mask |= kLayerBlue;
  }

  // Project and composite encounters from far to near. The same world-space
  // records are exposed to collision code by queryTrenchFlightObstacles().
  for (uint8_t active = 0; active < row.activeObjectCount; ++active) {
    const TrenchRowContext::RowObject& screen = row.activeObjects[active];
    const int tx = x - screen.centerX;
    const int atx = absI(tx);
    const int aty = screen.atY;

    if (screen.type == static_cast<uint8_t>(kTrenchFlightGate)) {
      const TrenchRowContext::RowObject::Gate& gate = screen.geometry.gate;
      const int gateX = tx - gate.skew;
      const bool insideOuter = absI(gateX) <= gate.outerWidth;
      const bool insideInner = aty < gate.innerHeight &&
                               absI(gateX) < gate.innerWidth;
      const bool brokenGap = gate.brokenGap &&
                             absI(gateX) > gate.gapThreshold;
      if (insideOuter && !insideInner && !brokenGap) {
        mask = kLayerGate;
        if (absI(gateX - gate.edgeOffset) <= gate.thickness) mask |= kLayerAmber;
        else if (absI(absI(gateX) - gate.innerWidth) <= 1) mask |= kLayerBlue;
      }
    } else if (screen.type == static_cast<uint8_t>(kTrenchFlightCraft)) {
      const TrenchRowContext::RowObject::Craft& craft = screen.geometry.craft;
      const bool hullBody = craft.hullWidth >= 0 && atx <= craft.hullWidth;
      const bool portWing = craft.wingRow && tx <= -craft.hullWidth &&
                            tx >= -screen.halfWidth;
      const bool starboardWing = craft.wingRow && tx >= craft.hullWidth &&
                                 tx <= screen.halfWidth;
      const bool tail = craft.tailRow && atx >= craft.tailMin &&
                        atx <= craft.tailMax;
      if (hullBody || portWing || starboardWing || tail) {
        mask = kLayerTarget;
        if ((portWing && tx == -screen.halfWidth) ||
            (starboardWing && tx == screen.halfWidth)) {
          mask |= kLayerBlue;
        }
        if (tail && (tx == -1 || tx == 1)) mask |= kLayerAmber;
      }
    } else {
      const TrenchRowContext::RowObject::Solid& solid = screen.geometry.solid;
      if (atx <= solid.bodyHalfWidth) {
        const bool sideFace = (tx > 0) != solid.lateralNegative;
        grain = (grain + (sideFace ? 1U : 0U) + (solid.upper ? 1U : 0U)) & 3U;
        mask = screen.type == static_cast<uint8_t>(kTrenchFlightWallBlock) ?
            kLayerBlock : kLayerOverhang;
        if (atx == solid.bodyHalfWidth || aty == screen.halfHeight) {
          mask |= (solid.upper || tx < 0) ? kLayerBlue : kLayerAmber;
        } else if (sideFace && atx > solid.bevelThreshold) {
          mask |= kLayerBlue;
        }
      }
    }
  }

  return compose(surface, grain, mask);
}

}  // namespace

void queryTrenchFlightObstacles(uint32_t tick, const TrenchFlightPose& pose,
                                TrenchFlightObstacle out[kTrenchFlightObstacleCount]) {
  if (!out) return;
  makeObstacles(tick, pose.progressQ8, out);
}

void renderTrenchFlight(uint16_t* dst, int x0, int y0, int width, int rows,
                        uint32_t tick) {
  TrenchFlightPose pose;
  pose.steeringQ8 = 0;
  pose.progressQ8 = (tick & 0x07ffU) << 8;
  renderTrenchFlight(dst, x0, y0, width, rows, tick, pose);
}

void renderTrenchFlight(uint16_t* dst, int x0, int y0, int width, int rows,
                        uint32_t tick, const TrenchFlightPose& pose) {
  renderTrenchFlight(dst, x0, y0, width, rows, tick, pose, 0U);
}

void renderTrenchFlight(uint16_t* dst, int x0, int y0, int width, int rows,
                        uint32_t tick, const TrenchFlightPose& pose,
                        uint8_t hiddenEncounterMask) {
  if (!dst || width <= 0 || rows <= 0 || x0 < 0 || y0 < 0 ||
      x0 > kTrenchFlightWidth - width || y0 > kTrenchFlightHeight - rows) {
    return;
  }
  int steering = pose.steeringQ8;
  if (steering < -256) steering = -256;
  if (steering > 256) steering = 256;
  const int sceneCenter = kVanishingX - steering * 24 / 256;
  const uint32_t wholeProgress = pose.progressQ8 >> 8;
  const uint32_t fractionalProgress = pose.progressQ8 & 255U;
  const uint32_t travel = wholeProgress * 17U + fractionalProgress * 17U / 256U;
  preparePatchCache(sceneCenter, wholeProgress);
  TrenchFlightObstacle obstacles[kTrenchFlightObstacleCount];
  makeObstacles(tick, pose.progressQ8, obstacles);
  ProjectedObstacle projected[kTrenchFlightObstacleCount];
  projectObstacles(tick, sceneCenter, obstacles, projected);
  for (int row = 0; row < rows; ++row) {
    uint16_t* out = dst + static_cast<size_t>(row) * static_cast<size_t>(width);
    const int y = y0 + row;
    TrenchRowContext rowContext = makeRowContext(y, tick, travel);
    selectRowObjects(&rowContext, y, wholeProgress, obstacles, projected,
                     hiddenEncounterMask);
    const int stepWhole = kProjection / rowContext.dy;
    const int stepRemainder = kProjection % rowContext.dy;

    // The perspective ray changes by a fixed amount across one scanline.
    // Walk quotient/remainder instead of dividing once per pixel. This is
    // exact for positive and negative rays, including C++ truncation toward 0.
    const int rightStart = maxI(x0, sceneCenter);
    if (rightStart < x0 + width) {
      const int numerator = (rightStart - sceneCenter) * kProjection;
      int rayX = numerator / rowContext.dy;
      int remainder = numerator % rowContext.dy;
      for (int col = rightStart - x0; col < width; ++col) {
        out[col] = trenchPixel(x0 + col, rayX, sceneCenter, wholeProgress,
                               rowContext);
        rayX += stepWhole;
        remainder += stepRemainder;
        if (remainder >= rowContext.dy) {
          ++rayX;
          remainder -= rowContext.dy;
        }
      }
    }

    const int leftStart = (x0 + width - 1 < sceneCenter - 1) ?
        x0 + width - 1 : sceneCenter - 1;
    if (leftStart >= x0) {
      const int numerator = (sceneCenter - leftStart) * kProjection;
      int rayX = -(numerator / rowContext.dy);
      int remainder = numerator % rowContext.dy;
      for (int col = leftStart - x0; col >= 0; --col) {
        out[col] = trenchPixel(x0 + col, rayX, sceneCenter, wholeProgress,
                               rowContext);
        rayX -= stepWhole;
        remainder += stepRemainder;
        if (remainder >= rowContext.dy) {
          --rayX;
          remainder -= rowContext.dy;
        }
      }
    }
  }
}

size_t trenchFlightStateBytes() { return sizeof(gPatchCache); }

}  // namespace vl
