#include "canopy_voxel.h"
#include "canopy_voxel_assets.h"
#include "visions/population/common.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <type_traits>

namespace visions { namespace population {
#if defined(VISIONS_CANOPY_COUNT_WORK)
uint32_t canopyProjectionSamples = 0;
#endif
namespace {
using namespace canopy_voxel_assets;

constexpr unsigned kSide = 128;
constexpr unsigned kCellCount = kSide * kSide;
constexpr unsigned kMapQ8 = kSide * 256u;
constexpr unsigned kMaxTrees = 108;
constexpr unsigned kMaxVisible = 34;
constexpr int kQ = 256;
constexpr int kQ15 = 32768;
constexpr int kHorizon = 54;
constexpr int kMinHorizonRow = 32;
constexpr int kMaxHorizonRow = 144;
constexpr int kFocal = 188;
constexpr int kMaxDepth = 32;
constexpr int kHeightMapBytes = 16384;
constexpr int kMaterialMapBytes = 8192;
constexpr int kFrameBytes = kWidth * kHeight;
constexpr size_t kCanopyStateBytes = kHeightMapBytes + kMaterialMapBytes + kFrameBytes;

// kHorizon/depth are camera-design values and are intentionally kept outside
// the projection optimization so exact-image comparisons cannot hide a framing
// change.
constexpr int kMinGroundQ3 = 4;
constexpr int kMaxGroundQ3 = 20;
constexpr uint32_t kMaxProjectionNumerator =
  uint32_t((4 * kQ - kMinGroundQ3 * 32) * kFocal);

// Approximate 1/(depth*256) with a Q18 reciprocal. Since the map's Q3 ground
// range makes the numerator <2^18, the reciprocal truncation can undershoot
// the exact quotient by less than one. A single product correction restores
// the old C++ truncating integer-division result bit-for-bit.
constexpr std::array<uint16_t, kMaxDepth + 1> makeProjectionReciprocals() {
  std::array<uint16_t, kMaxDepth + 1> values{};
  for (unsigned depth = 2; depth <= unsigned(kMaxDepth); ++depth)
    values[depth] = uint16_t(1024u / depth);
  return values;
}
constexpr auto kProjectionReciprocalQ18 = makeProjectionReciprocals();

constexpr bool projectionReciprocalIsExact() {
  for (unsigned ground = kMinGroundQ3; ground <= unsigned(kMaxGroundQ3); ++ground) {
    const uint32_t numerator = uint32_t((4 * kQ - int(ground) * 32) * kFocal);
    for (unsigned depth = 2; depth <= unsigned(kMaxDepth); ++depth) {
      const uint32_t denominator = depth * unsigned(kQ);
      uint32_t quotient = (numerator * kProjectionReciprocalQ18[depth]) >> 18;
      if ((quotient + 1u) * denominator <= numerator) ++quotient;
      if (quotient != numerator / denominator) return false;
    }
  }
  return true;
}
static_assert(kMaxProjectionNumerator < (1u << 18),
              "Q18 projection reciprocal error bound changed");
static_assert(projectionReciprocalIsExact(),
              "Q18 projection reciprocal must match signed C++ division for the map range");

inline int divideProjection(int numerator, unsigned depth) {
  if (depth < 2u || depth > unsigned(kMaxDepth)) return 0;
  const bool negative = numerator < 0;
  const uint32_t magnitude = uint32_t(negative ? -numerator : numerator);
  uint32_t quotient = (magnitude * kProjectionReciprocalQ18[depth]) >> 18;
  const uint32_t denominator = depth * unsigned(kQ);
  if ((quotient + 1u) * denominator <= magnitude) ++quotient;
  return negative ? -int(quotient) : int(quotient);
}

constexpr SceneInfo kCanopyInfo = {
  "canopy", "CANOPY VOXEL", "Low-camera voxel jungle",
  "A native-resolution creek flyover framed by stepped banks and four pre-baked canopy silhouettes.",
  "ROUTE PACE", "CANOPY DENSITY",
  {"MOSSLIGHT CREEK", "AMBERBREAK SHALLOWS", "DEEP CANOPY BASIN"},
  kCanopyStateBytes, 0x51A7C0DEu
};

struct Rgb { uint8_t r, g, b; };

constexpr Rgb kSkyStops[3][4] = {
  {{4,20,29},{9,48,50},{72,125,91},{204,180,105}},
  {{13,20,31},{51,57,58},{133,113,73},{226,182,103}},
  {{3,11,28},{5,35,51},{30,91,103},{113,163,156}}
};
constexpr Rgb kWater[3][5] = {
  {{10,55,57},{15,84,80},{26,119,107},{58,151,128},{110,176,137}},
  {{44,76,75},{77,111,94},{123,143,99},{169,166,100},{204,183,110}},
  {{5,37,57},{7,67,89},{11,102,126},{33,140,154},{81,174,165}}
};
constexpr Rgb kStone[3][4] = {
  {{45,62,48},{65,83,57},{91,107,66},{124,132,75}},
  {{72,69,51},{101,91,61},{134,112,68},{168,139,79}},
  {{26,47,58},{36,65,76},{55,88,95},{78,115,115}}
};
constexpr Rgb kMoss[3][5] = {
  {{9,44,32},{16,68,42},{24,94,52},{37,121,65},{61,145,75}},
  {{30,55,37},{57,78,42},{93,106,49},{137,134,61},{176,159,77}},
  {{7,32,35},{12,52,49},{19,78,64},{28,102,76},{46,128,91}}
};
constexpr Rgb kTreeColors[4][3] = {
  {{16,76,56},{67,157,87},{120,83,52}},
  {{12,62,62},{43,146,110},{117,82,54}},
  {{36,72,38},{109,151,60},{123,82,49}},
  {{34,61,68},{70,143,122},{123,84,55}}
};

Rgb blend(Rgb a, Rgb b, unsigned t) {
  if (t > 255u) t = 255u;
  const unsigned it = 255u - t;
  return Rgb{uint8_t((unsigned(a.r) * it + unsigned(b.r) * t + 127u) / 255u),
             uint8_t((unsigned(a.g) * it + unsigned(b.g) * t + 127u) / 255u),
             uint8_t((unsigned(a.b) * it + unsigned(b.b) * t + 127u) / 255u)};
}

uint32_t hash32(uint32_t v) {
  v ^= v >> 16; v *= 0x7feb352du; v ^= v >> 15;
  v *= 0x846ca68bu; return v ^ (v >> 16);
}

int effectiveHorizon(int requested) {
  if (requested < 0) return kHorizon;
  return std::max(kMinHorizonRow, std::min(kMaxHorizonRow, requested));
}

uint32_t mixSeed(int x, int y, uint32_t seed) {
  return hash32(seed ^ (uint32_t(x) * 0x045d9f3bu) ^ (uint32_t(y) * 0x119de1f3u));
}

int centerlineQ8(int yQ8, unsigned preset) {
  const uint32_t phase = uint32_t(yQ8) * 2u;
  int center = 64 * kQ;
  if (preset == 1) {
    center += sine(phase + 6200u) * (4 * kQ) / kQ15;
    center += sine(phase * 3u + 19100u) * (3 * kQ) / kQ15;
  } else if (preset == 2) {
    center += sine(phase + 27000u) * (7 * kQ) / kQ15;
    center += sine(phase * 2u + 4300u) * (2 * kQ) / kQ15;
  } else {
    center += sine(phase) * (6 * kQ) / kQ15;
    center += sine(phase * 2u + 9100u) * (2 * kQ) / kQ15;
  }
  return center;
}

int wrappedDelta(int value) {
  // Map coordinates are Q8 positions on a 128-cell torus.
  return ((value + int(kMapQ8 / 2u)) & int(kMapQ8 - 1u)) - int(kMapQ8 / 2u);
}

unsigned packedMaterial(const uint8_t* map, unsigned index) {
  const uint8_t pair = map[index >> 1];
  return (index & 1u) ? unsigned(pair >> 4) : unsigned(pair & 15u);
}

void storeMaterial(uint8_t* map, unsigned index, unsigned material) {
  uint8_t& pair = map[index >> 1];
  if (index & 1u) pair = uint8_t((pair & 15u) | ((material & 15u) << 4));
  else pair = uint8_t((pair & 0xf0u) | (material & 15u));
}

struct Tree { int16_t xQ8, yQ8; uint8_t variant; };
struct VisibleTree { int32_t forwardQ8; int16_t x, y; uint8_t variant, tier; };
static_assert(std::is_trivial<Tree>::value && std::is_trivial<VisibleTree>::value,
              "fixed scene helper arrays must remain trivial");

class CanopyVoxel final : public Scene {
  uint8_t* heightQ3_ = nullptr;
  uint8_t* material_ = nullptr;
  uint8_t* image_ = nullptr;
  uint16_t colors_[172]{};
  Tree trees_[kMaxTrees]{};
  VisibleTree tierTrees_[4][12]{};
  VisibleTree visible_[kMaxVisible]{};
  uint8_t tierCounts_[4]{};
  uint8_t treeCount_ = 0;
  uint8_t visibleCount_ = 0;
  uint8_t preset_ = 0;
  uint32_t seed_ = 0;
  uint32_t frame_ = 0;
  int32_t cameraXQ8_ = 0;
  int32_t cameraYQ8_ = 0;
  uint32_t heading_ = 0;
  int16_t activeHorizon_ = kHorizon;
  int dirX_ = 0, dirY_ = kQ15, rightX_ = kQ15, rightY_ = 0;
  unsigned tierCaps_[4] = {4,7,11,12};

  uint16_t skyColorAtRow(int y, int horizon) const {
    const Rgb top = kSkyStops[preset_][0], middle = kSkyStops[preset_][1];
    const Rgb haze = kSkyStops[preset_][2], light = kSkyStops[preset_][3];
    Rgb c;
    if (horizon == kHorizon) {
      // Preserve the H54 default gradient exactly, including its original
      // transition widths and native preview colors.
      if (y < 41) {
        int t = (y + 10) * 255 / 51; t = std::max(0, std::min(255, t));
        c = blend(top, middle, unsigned(t));
      } else if (y < horizon) {
        c = blend(middle, haze, unsigned((y - 41) * 255 / 38));
      } else {
        int t = (y - horizon) * 255 / 68; t = std::max(0, std::min(255, t));
        c = blend(haze, light, unsigned(t));
      }
    } else {
      // For live pitch values, stretch the top/middle/haze transitions to the
      // selected horizon while keeping the palette construction bounded.
      const int topEnd = std::min(41, horizon);
      if (y < topEnd) {
        int t = (y + 10) * 255 / std::max(1, topEnd + 10);
        t = std::max(0, std::min(255, t));
        c = blend(top, middle, unsigned(t));
      } else if (y < horizon) {
        int t = (y - topEnd) * 255 / std::max(1, horizon - topEnd);
        t = std::max(0, std::min(255, t));
        c = blend(middle, haze, unsigned(t));
      } else {
        int t = (y - horizon) * 255 / 68; t = std::max(0, std::min(255, t));
        c = blend(haze, light, unsigned(t));
      }
    }
    return rgb565(c.r, c.g, c.b);
  }

  void buildSkyColors(int horizon) {
    for (unsigned band = 0; band < 30; ++band) {
      const int y = std::min(239, int(band * 8u + 4u));
      colors_[band] = skyColorAtRow(y, horizon);
    }
  }

  void buildColors() {
    const unsigned p = preset_;
    std::fill(colors_, colors_ + 172, uint16_t(0));
    buildSkyColors(activeHorizon_);
    const Rgb haze = kSkyStops[p][2];

    constexpr unsigned fogT[4] = {0, 48, 112, 176};
    for (unsigned material = 0; material < 4; ++material) {
      for (unsigned fog = 0; fog < 4; ++fog) {
        for (unsigned shade = 0; shade < 8; ++shade) {
          const Rgb base = material == 0 ? kWater[p][shade % 5u]
                         : material == 2 ? kMoss[p][shade % 5u]
                                         : kStone[p][shade % 4u];
          const Rgb c = blend(base, haze, fogT[fog]);
          const unsigned index = 32u + material * 32u + fog * 8u + shade;
          colors_[index] = rgb565(c.r, c.g, c.b);
        }
      }
    }
    for (unsigned variant = 0; variant < 4; ++variant) {
      for (unsigned shade = 0; shade < 3; ++shade) {
        const Rgb c = kTreeColors[variant][shade];
        colors_[160u + variant * 3u + shade] = rgb565(c.r, c.g, c.b);
      }
    }
  }

  void buildWorld() {
    const unsigned p = preset_;
    const uint32_t worldSeed = seed_ + p * 0x9e3779b9u;
    for (unsigned y = 0; y < kSide; ++y) {
      const int center = centerlineQ8(int(y * kQ), p) >> 8;
      const uint32_t rowNoise = mixSeed(int(y / 8u), 3, uint32_t(p + 17u));
      const int streamHalf = (p == 1 ? 1 : p == 2 ? 3 : 2) + int(rowNoise & 1u);
      for (unsigned x = 0; x < kSide; ++x) {
        int dx = std::abs(int(x) - center);
        dx = std::min(dx, int(kSide) - dx);
        const uint32_t n = mixSeed(int(x / 4u), int(y / 4u), worldSeed);
        int hQ8;
        unsigned mat;
        if (dx <= streamHalf) {
          const int base = p == 1 ? 132 : p == 2 ? 158 : 146;
          hQ8 = base + int(n & 35u);
          mat = ((n >> 8) & 15u) < 13u ? 0u : 1u;
        } else if (dx <= streamHalf + 4) {
          hQ8 = 348 + int((n >> 5) & 31u);
          mat = ((n >> 11) & 7u) < 3u ? 1u : 2u;
        } else if (dx <= streamHalf + 11) {
          const int terrace = (dx - streamHalf - 1) / 3;
          hQ8 = 424 + terrace * 66 + int((n >> 12) & 23u);
          mat = terrace == 0 ? 2u : 3u;
        } else {
          hQ8 = 610 + int((n >> 16) & 43u);
          mat = ((n >> 4) & 7u) == 0u ? 3u : 2u;
        }
        const unsigned index = y * kSide + x;
        heightQ3_[index] = uint8_t(std::max(0, std::min(255, hQ8 >> 5)));
        storeMaterial(material_, index, mat);
      }
    }
  }

  void appendTree(int x, int y, unsigned variant) {
    if (treeCount_ >= kMaxTrees) return;
    trees_[treeCount_++] = Tree{int16_t(x * kQ + kQ / 2), int16_t(y * kQ + kQ / 2), uint8_t(variant & 3u)};
  }

  void buildTrees() {
    treeCount_ = 0;
    const unsigned p = preset_;
    for (unsigned row = 0; row < kSide; row += 3u) {
      const uint32_t jitter = mixSeed(0, int(row), seed_ + p * 0x045d9f3bu);
      const unsigned y = (row + ((jitter >> 8) % 3u) + kSide - 1u) & 127u;
      const int center = centerlineQ8(int(y * kQ), p) >> 8;
      for (int side = -1; side <= 1; side += 2) {
        const uint32_t n = mixSeed(int(row), side + 2, seed_ + p * 0x119de1f3u);
        const unsigned baseDistance = p == 2 ? 4u : p == 1 ? 6u : 5u;
        const unsigned range = p == 2 ? 13u : 12u;
        const unsigned distance = baseDistance + ((n >> 5) % range);
        const unsigned x = unsigned(center + side * int(distance)) & 127u;
        appendTree(int(x), int(y), (n >> 14) & 3u);
      }
      if ((row / 5u) & 1u) {
        const uint32_t n = mixSeed(int(row), 99, seed_ + p * 0x119de1f3u);
        const int side = (n & 1u) ? -1 : 1;
        const unsigned distance = 3u + ((n >> 8) % 7u);
        const unsigned x = unsigned(center + side * int(distance)) & 127u;
        appendTree(int(x), int(y), (n >> 16) & 3u);
      }
    }
  }

  uint32_t headingForRoute(int yQ8) const {
    // atan(delta-X / 8 cells) linearized at this low curvature and quantized
    // to a full-turn phase. The derivative remains bounded to a few degrees.
    const int delta = centerlineQ8(yQ8 + 4 * kQ, preset_) - centerlineQ8(yQ8 - 4 * kQ, preset_);
    return uint32_t(delta * 5) & 65535u;
  }

  void setSky() {
    for (int y = 0; y < kHeight; ++y) {
      const uint8_t code = uint8_t(std::min(29, y / 8));
      std::memset(image_ + y * kWidth, code, kWidth);
    }
  }

  void projectColumn(int sx) {
    const int offset = sx - kWidth / 2;
    const int rayX = (dirX_ * kFocal + rightX_ * offset) / kFocal;
    const int rayY = (dirY_ * kFocal + rightY_ * offset) / kFocal;
    int ceiling = kHeight;
    const uint32_t worldSeed = seed_ + preset_ * 0x9e3779b9u;
    for (int depth = 2; depth <= kMaxDepth && ceiling > 0; ++depth) {
#if defined(VISIONS_CANOPY_COUNT_WORK)
      ++canopyProjectionSamples;
#endif
      const int wxQ8 = int((uint32_t(cameraXQ8_ + (rayX * (depth * kQ)) / kQ15)) & (kMapQ8 - 1u));
      const int wyQ8 = int((uint32_t(cameraYQ8_ + (rayY * (depth * kQ)) / kQ15)) & (kMapQ8 - 1u));
      const unsigned wx = unsigned(wxQ8 >> 8), wy = unsigned(wyQ8 >> 8);
      const unsigned index = wy * kSide + wx;
      const int groundQ8 = int(heightQ3_[index]) * 32;
      const int projection = divideProjection((4 * kQ - groundQ8) * kFocal,
                                              unsigned(depth));
      int top = activeHorizon_ + projection;
      if (top >= ceiling) continue;
      top = std::max(0, std::min(kHeight, top));
      const unsigned material = packedMaterial(material_, index);
      const uint32_t n = mixSeed(int(wx), int(wy), worldSeed);
      unsigned shade;
      if (material == 0u) {
        shade = (n >> 4) & 7u;
        const unsigned ripple = (wx * 5u + wy * 3u) & 15u;
        if (ripple < 3u) shade = 7u;
        if (((wx + 2u * wy) & 31u) < 2u) shade = 0u;
      } else if (material == 1u || material == 3u) {
        shade = (n >> 10) & 7u;
        if (((wx * 7u + wy * 11u) & 15u) < 2u) shade = 7u;
      } else {
        shade = (n >> 7) & 7u;
      }
      const int fog = std::max(0, std::min(180, (depth - 20) * 5));
      const unsigned fogBand = unsigned(std::min(3, (fog * 4) / 181));
      const uint8_t color = uint8_t(32u + material * 32u + fogBand * 8u + shade);
      for (int y = top; y < ceiling; ++y) image_[y * kWidth + sx] = color;
      ceiling = top;
      if (ceiling <= activeHorizon_ + 1) break;
    }
  }

  static void projectColumns(void* context, unsigned begin, unsigned end) {
    CanopyVoxel* self = static_cast<CanopyVoxel*>(context);
    end = std::min(end, unsigned(kWidth));
    for (unsigned x = begin; x < end; ++x) self->projectColumn(int(x));
  }

  void addVisible(const VisibleTree& tree, unsigned cap) {
    const unsigned tier = tree.tier;
    if (!cap || tier >= 4u) return;
    VisibleTree* bucket = tierTrees_[tier];
    unsigned count = tierCounts_[tier];
    if (count >= cap) {
      if (tree.forwardQ8 >= bucket[count - 1u].forwardQ8) return;
      --count;
    }
    unsigned at = count;
    while (at && bucket[at - 1u].forwardQ8 > tree.forwardQ8) {
      bucket[at] = bucket[at - 1u];
      --at;
    }
    bucket[at] = tree;
    tierCounts_[tier] = uint8_t(count + 1u);
  }

  void selectTrees(float density) {
    std::memset(tierCounts_, 0, sizeof(tierCounts_));
    const float d = unit(density);
    const unsigned scaleQ8 = 192u + unsigned(d * 64.0f + 0.5f);
    for (unsigned tier = 0; tier < 4; ++tier)
      tierCaps_[tier] = std::max(1u, (unsigned((tier == 0) ? 4 : (tier == 1) ? 7 : (tier == 2) ? 11 : 12) * scaleQ8 + 255u) >> 8);

    const int centerXQ8 = centerlineQ8(cameraYQ8_, preset_);
    for (unsigned i = 0; i < treeCount_; ++i) {
      const Tree& tree = trees_[i];
      const int dx = wrappedDelta(int(tree.xQ8) - centerXQ8);
      const int dy = wrappedDelta(int(tree.yQ8) - cameraYQ8_);
      const int32_t forward = int32_t((dx * dirX_ + dy * dirY_) >> 15);
      const int32_t lateral = int32_t((dx * rightX_ + dy * rightY_) >> 15);
      if (forward < 3 * kQ || forward > 31 * kQ) continue;
      const int screenX = kWidth / 2 + (kFocal * lateral) / forward;
      if (screenX < -38 || screenX > kWidth + 38) continue;
      const unsigned tier = forward < 9 * kQ ? 0u : forward < 18 * kQ ? 1u : forward < 27 * kQ ? 2u : 3u;
      const Sprite& sprite = kSprites[tree.variant * 4u + tier];
      const unsigned mapIndex = (unsigned(tree.yQ8) >> 8 & 127u) * kSide + (unsigned(tree.xQ8) >> 8 & 127u);
      const int groundQ8 = int(heightQ3_[mapIndex]) * 32;
      const int bottom = activeHorizon_ + ((4 * kQ - groundQ8) * kFocal) / std::max(1, int(forward));
      const VisibleTree v{forward, int16_t(screenX - int(sprite.width) / 2), int16_t(bottom - int(sprite.height)), tree.variant, uint8_t(tier)};
      addVisible(v, tierCaps_[tier]);
    }

    visibleCount_ = 0;
    for (unsigned tier = 0; tier < 4; ++tier)
      for (unsigned i = 0; i < tierCounts_[tier] && visibleCount_ < kMaxVisible; ++i)
        visible_[visibleCount_++] = tierTrees_[tier][i];
    for (unsigned i = 1; i < visibleCount_; ++i) {
      const VisibleTree value = visible_[i];
      unsigned j = i;
      while (j && visible_[j - 1u].forwardQ8 < value.forwardQ8) {
        visible_[j] = visible_[j - 1u];
        --j;
      }
      visible_[j] = value;
    }
  }

  void drawTrees() {
    for (unsigned index = 0; index < visibleCount_; ++index) {
      const VisibleTree& item = visible_[index];
      const Sprite& sprite = kSprites[item.variant * 4u + item.tier];
      const int x = item.x, y = item.y;
      const int x0 = std::max(0, x), x1 = std::min(kWidth, x + int(sprite.width));
      const int y0 = std::max(0, y), y1 = std::min(kHeight, y + int(sprite.height));
      if (x0 >= x1 || y0 >= y1) continue;
      const Run* runs = kRuns + sprite.run_offset;
      for (unsigned r = 0; r < sprite.run_count; ++r) {
        const Run& run = runs[r];
        const int py = y + run.y;
        if (py < y0 || py >= y1) continue;
        const int left = std::max(int(run.x), x0 - x);
        const int right = std::min(int(run.x + run.count), x1 - x);
        for (int sx = left; sx < right; ++sx) {
          const unsigned byteAt = unsigned(run.y) * sprite.stride + unsigned(sx >> 2);
          const unsigned shift = 6u - (unsigned(sx & 3) * 2u);
          const unsigned code = (kPixels[sprite.pixel_offset + byteAt] >> shift) & 3u;
          if (code) image_[py * kWidth + x + sx] = uint8_t(160u + item.variant * 3u + code - 1u);
        }
      }
    }
  }

  void project(ComputeExecutor* compute, float density) {
    setSky();
    if (compute) compute->forRows(kWidth, &CanopyVoxel::projectColumns, this);
    else projectColumns(this, 0, kWidth);
    selectTrees(density);
    drawTrees();
  }

 public:
  const SceneInfo& info() const override { return kCanopyInfo; }
  bool supportsParallelUpdate() const override { return true; }

  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    heightQ3_ = arena.array<uint8_t>(kCellCount);
    material_ = arena.array<uint8_t>(kCellCount / 2u);
    image_ = arena.array<uint8_t>(kFrameBytes);
    if (!heightQ3_ || !material_ || !image_ || arena.failed() || arena.used() != kCanopyStateBytes) return false;
    preset_ = uint8_t(preset % kPresetCount);
    seed_ = seed ? seed : kCanopyInfo.default_seed;
    frame_ = 0;
    activeHorizon_ = kHorizon;
    cameraYQ8_ = 3 * kQ;
    cameraXQ8_ = centerlineQ8(cameraYQ8_, preset_);
    heading_ = headingForRoute(cameraYQ8_);
    dirX_ = sine(heading_); dirY_ = sine(heading_ + 16384u);
    rightX_ = dirY_; rightY_ = -dirX_;
    buildColors();
    buildWorld();
    buildTrees();
    project(nullptr, 0.5f);
    return !arena.failed();
  }

  void update(const FrameContext& frame) override {
    const int nextHorizon = effectiveHorizon(frame.horizon_row);
    if (nextHorizon != activeHorizon_) {
      activeHorizon_ = int16_t(nextHorizon);
      buildSkyColors(activeHorizon_);
    }
    const float pace = unit(frame.params.x);
    const unsigned routeStep = 64u + unsigned(pace * 160.0f + 0.5f);
    cameraYQ8_ = int32_t((uint32_t(cameraYQ8_) + routeStep) & (kMapQ8 - 1u));
    cameraXQ8_ = centerlineQ8(cameraYQ8_, preset_);
    heading_ = headingForRoute(cameraYQ8_);
    dirX_ = sine(heading_); dirY_ = sine(heading_ + 16384u);
    rightX_ = dirY_; rightY_ = -dirX_;
    ++frame_;
    project(frame.compute, frame.params.y);
  }

  void setHorizonRow(int16_t requested, const Parameters& params) override {
    const int nextHorizon = effectiveHorizon(requested);
    if (nextHorizon != activeHorizon_) {
      activeHorizon_ = int16_t(nextHorizon);
      buildSkyColors(activeHorizon_);
    }
    // A view control can be changed while App is paused, so update the cached
    // projection immediately without changing camera position or frame count.
    project(nullptr, params.y);
  }

  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& render) const override {
    if (!dst || count <= 0) return;
    if (!image_ || unsigned(y) >= unsigned(kHeight)) {
      std::fill(dst, dst + count, uint16_t(0));
      return;
    }
    const int renderHorizon = effectiveHorizon(render.horizon_row);
    for (int k = 0; k < count; ++k) {
      const int px = x + k;
      if (unsigned(px) >= unsigned(kWidth)) { dst[k] = 0; continue; }
      const uint8_t color = image_[y * kWidth + px];
      if (color < 30u && renderHorizon != activeHorizon_)
        dst[k] = skyColorAtRow(y, renderHorizon);
      else
        dst[k] = colors_[color < 172u ? color : 0u];
    }
  }

  uint64_t stateHash() const override {
    if (!heightQ3_ || !material_ || !image_) return 0;
    uint64_t h = hashBytes(heightQ3_, kHeightMapBytes);
    h = hashBytes(material_, kMaterialMapBytes, h);
    h = hashBytes(image_, kFrameBytes, h);
    h = hashWord(h, frame_);
    h = hashWord(h, uint32_t(cameraXQ8_));
    h = hashWord(h, uint32_t(cameraYQ8_));
    h = hashWord(h, heading_);
    h = hashWord(h, unsigned(activeHorizon_));
    return hashWord(h, unsigned(preset_) | (unsigned(treeCount_) << 8) | (unsigned(visibleCount_) << 16));
  }
};

static_assert(kCanopyStateBytes == 101376u, "keep canopy state accounting explicit");
static_assert(sizeof(kPixels) == 8200u && sizeof(kRuns) == 1138u * 3u,
              "generated sprite atlas must match native work-count evidence");

} // namespace

Scene* makeCanopyVoxel() { return new(std::nothrow) CanopyVoxel; }
}} // namespace visions::population
