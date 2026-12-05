#include "citadel_scene.h"

#include <algorithm>
#include <cstdint>
#include <new>

namespace visions { namespace population { namespace experimental {
namespace {

constexpr unsigned kWidth = 320u;
constexpr unsigned kHeight = 240u;
constexpr unsigned kMapSide = 128u;
constexpr unsigned kMapCells = kMapSide * kMapSide;
constexpr unsigned kImageBytes = kWidth * kHeight;
constexpr unsigned kHeightMapBytes = kMapCells;
#ifndef VISIONS_CITADEL_MAX_DEPTH
#define VISIONS_CITADEL_MAX_DEPTH 84u
#endif
constexpr unsigned kMaxDepth = VISIONS_CITADEL_MAX_DEPTH;
constexpr unsigned kDepthStep = 2u;
constexpr unsigned kProjectionSamples = kWidth * (kMaxDepth / kDepthStep);
constexpr int kFocal = 188;
constexpr int kDefaultHorizon = 76;
constexpr uint32_t kDefaultSeed = 0x43495459u; // CITY
constexpr size_t kStateBytes = kImageBytes + kHeightMapBytes;
static_assert(kMaxDepth >= 24u && kMaxDepth <= 84u && (kMaxDepth % 2u) == 0u,
              "citadel max depth must be even and between 24 and 84");
static_assert(kProjectionSamples == kWidth * (kMaxDepth / kDepthStep),
              "update citadel projection work bound");
static_assert(kStateBytes == 93184u, "citadel scene must fit the native 96 KiB arena profile");

enum Material : unsigned {
  Road = 0u,
  Limestone = 1u,
  Copper = 2u,
  DeepStone = 3u,
  Turquoise = 4u,
  Ember = 5u,
  Mist = 6u,
  Sky = 7u
};

struct Rgb { uint8_t r, g, b; };

constexpr Rgb kMaterials[3][8] = {
  // Brass Sepulchre: warm terraces against a violet dusk.
  {{66,48,57},{205,151,94},{171,85,57},{66,47,67},{34,142,147},{255,124,55},{92,87,103},{14,20,43}},
  // Cyan Ossuary: cold moonlit masonry with cyan transit seams.
  {{35,58,72},{92,135,158},{61,119,148},{22,40,69},{48,209,216},{194,115,75},{69,126,153},{6,20,44}},
  // Verdigris Garden: aged green stone, gold roofs, and a rose-lit core.
  {{45,60,42},{119,147,94},{185,144,73},{43,61,49},{78,187,142},{220,101,108},{81,111,72},{7,23,25}}
};

uint32_t mix(uint32_t x) {
  x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15;
  x *= 0x846ca68bu; x ^= x >> 16;
  return x;
}

unsigned hashCell(uint32_t seed, unsigned x, unsigned y) {
  return mix(seed ^ (x * 0x9e3779b9u) ^ (y * 0x85ebca6bu));
}

uint16_t pack565(unsigned r, unsigned g, unsigned b) {
  return uint16_t(((r & 248u) << 8) | ((g & 252u) << 3) | (b >> 3));
}

uint8_t makeHeight(uint32_t seed, unsigned x, unsigned y) {
  // Coarse deterministic geology keeps projected silhouettes architectural;
  // cell-level white noise would turn every facade into vertical spikes.
  const unsigned noise = hashCell(seed, x >> 1, y >> 2);
  const unsigned roadX = (x + 128u) & 127u;
  const unsigned along = y & 127u;
  const int dx = int(roadX) - 64;
  // The route gently kinks through a canyon instead of receding as a flat tube.
  const int bend = int((along / 32u) & 1u) ? 2 : -2;
  const int lateral = dx - bend;
  unsigned h = 5u + ((noise >> 27) & 3u);

  // A lower central transit lane, paired raised curbs and broad stepped walks.
  if (lateral >= -3 && lateral <= 3) {
    h = 4u + ((noise >> 25) & 1u);
  } else if ((lateral >= -5 && lateral <= -4) ||
             (lateral >= 4 && lateral <= 5)) {
    h = 10u + ((along >> 3) & 1u);
  } else if ((lateral >= -10 && lateral <= -6) ||
             (lateral >= 6 && lateral <= 10)) {
    h = 12u + ((noise >> 28) & 3u);
  }

  // Dense block-by-block citadel walls flank the main causeway. Rooflines are
  // stepped, deterministic and broken into buttresses instead of uniform slabs.
  const bool district = (lateral >= -30 && lateral <= -11) ||
                        (lateral >= 11 && lateral <= 30);
  if (district) {
    const unsigned bx = unsigned(lateral + 32) & 7u;
    const unsigned by = (along + ((unsigned(lateral) & 1u) ? 4u : 0u)) & 15u;
    const unsigned block = hashCell(seed ^ 0x1c37u, unsigned((lateral + 32) / 8), along / 16u);
    const bool building = bx >= 1u && bx <= 6u && by >= 2u && by <= 13u &&
                          ((block >> 5) & 3u) != 0u;
    if (building) {
      const unsigned floors = 21u + ((block >> 12) % 22u);
      const unsigned tier = (bx == 1u || bx == 6u || by == 2u || by == 13u) ? 5u : 0u;
      h = floors + tier + ((noise >> 29) & 1u);
      if (((bx == 2u || bx == 5u) && (by == 3u || by == 12u))) h += 7u;
    }
  }

  // Alternating outer ramparts and narrow high towers make the skyline feel
  // layered while leaving the center route unobstructed.
  if (lateral < -31 || lateral > 31) {
    const unsigned outer = unsigned(std::abs(lateral) - 32);
    h = 27u + ((outer / 4u) % 5u) * 4u + ((noise >> 26) & 3u);
    if ((along % 24u) < 8u && (outer % 9u) < 3u) h += 18u;
    if ((outer % 13u) == 0u && (along % 48u) < 16u) h += 14u;
  }

  // Paired gate towers at each district seam, with a luminous road crossing
  // beneath their silhouette. The lane remains clear at camera height.
  const unsigned gatePhase = along & 63u;
  if ((gatePhase < 3u || gatePhase > 60u) &&
      ((lateral >= -12 && lateral <= -8) || (lateral >= 8 && lateral <= 12))) {
    h = 50u + ((noise >> 27) & 7u);
  }
  if (h > 89u) h = 89u;
  return uint8_t(h);
}

unsigned materialAt(int lateral, unsigned along, unsigned height, unsigned px, unsigned py) {
  const int absX = lateral < 0 ? -lateral : lateral;
  if (absX <= 3) {
    if ((px + (along >> 1)) % 19u < 2u) return Ember;
    if (absX == 0 && ((along >> 2) & 1u)) return Turquoise;
    return Road;
  }
  if (absX <= 5) return Copper;
  if (height >= 62u) return Turquoise;
  if (height >= 36u) {
    if (((px + py + (along >> 2)) & 7u) == 0u) return Ember;
    if (((px ^ py ^ along) & 15u) == 0u) return Copper;
    return Limestone;
  }
  if (height >= 18u && absX <= 30) {
    if (((px + along) & 7u) == 0u || ((py + along) & 15u) == 0u) return DeepStone;
    if (((px * 3u + py + (along >> 1)) & 31u) == 0u) return Turquoise;
    return (lateral < 0) ? Limestone : Copper;
  }
  if (absX > 30) {
    if (((unsigned(absX) + py + along) & 15u) < 2u) return Copper;
    return DeepStone;
  }
  return Road;
}

unsigned clampShade(int shade) {
  return unsigned(std::max(0, std::min(31, shade)));
}

int effectiveHorizon(int requested) {
  if (requested < 0) return kDefaultHorizon;
  return std::max(32, std::min(144, requested));
}

unsigned eyeFromParam(float y) {
  float clamped = std::max(0.0f, std::min(1.0f, y));
  return 27u + unsigned(clamped * 28.0f + 0.5f);
}

uint32_t fnvWord(uint32_t h, uint32_t v) {
  for (unsigned i = 0; i < 4u; ++i) { h ^= uint8_t(v >> (i * 8u)); h *= 16777619u; }
  return h;
}

class CitadelVoxel final : public Scene {
 public:
  const SceneInfo& info() const override { return kInfo; }

  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    arena_ = arena.array<uint8_t>(kMapCells);
    image_ = arena.array<uint8_t>(kImageBytes);
    if (!arena_ || !image_) return false;
    seed_ = seed ? seed : kDefaultSeed;
    preset_ = preset % kPresetCount;
    frame_ = 0;
    route_q8_ = 0;
    eye_ = 41u;
    horizon_ = kDefaultHorizon;
    for (unsigned y = 0; y < kMapSide; ++y)
      for (unsigned x = 0; x < kMapSide; ++x)
        arena_[y * kMapSide + x] = makeHeight(seed_, x, y);
    buildPalette();
    buildImage();
    return true;
  }

  void update(const FrameContext& frame) override {
    frame_ = frame.frame;
    eye_ = uint16_t(eyeFromParam(frame.params.y));
    horizon_ = int16_t(effectiveHorizon(frame.horizon_row));
    const unsigned speedQ8 = 64u + unsigned(std::max(0.0f, std::min(1.0f, frame.params.x)) * 320.0f + 0.5f);
    route_q8_ = (route_q8_ + speedQ8) & 0x7ffffu;
    buildImage();
  }

  void setHorizonRow(int16_t requested, const Parameters& params) override {
    horizon_ = int16_t(effectiveHorizon(requested));
    eye_ = uint16_t(eyeFromParam(params.y));
    buildImage();
  }

  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext&) const override {
    if (!image_ || !dst || count <= 0 || y < 0 || y >= int(kHeight)) return;
    const int x0 = std::max(0, x);
    const int x1 = std::min(int(kWidth), x + count);
    for (int px = x0; px < x1; ++px)
      dst[px - x] = colors_[image_[unsigned(y) * kWidth + unsigned(px)]];
  }

  uint64_t stateHash() const override {
    uint32_t h = 2166136261u;
    h = fnvWord(h, seed_); h = fnvWord(h, preset_); h = fnvWord(h, frame_);
    h = fnvWord(h, route_q8_); h = fnvWord(h, eye_); h = fnvWord(h, unsigned(horizon_));
    return (uint64_t(h) << 32) | fnvWord(h ^ 0x9e3779b9u, route_q8_);
  }

 private:
  static constexpr SceneInfo kInfo = {
    "citadel-candidate", "CITADEL PASS", "Voxel megastructure",
    "Low-camera forward flight through a stepped citadel canyon with a clear transit lane.",
    "Route pace", "Camera height",
    {"Brass Sepulchre", "Cyan Ossuary", "Verdigris Garden"},
    kStateBytes, kDefaultSeed
  };

  void buildPalette() {
    for (unsigned m = 0; m < 8u; ++m) {
      const Rgb base = kMaterials[preset_][m];
      for (unsigned level = 0; level < 32u; ++level) {
        const unsigned lit = 21u + level * 234u / 31u;
        const unsigned r = unsigned(base.r) * lit / 255u;
        const unsigned g = unsigned(base.g) * lit / 255u;
        const unsigned b = unsigned(base.b) * lit / 255u;
        colors_[m * 32u + level] = pack565(r, g, b);
      }
    }
  }

  unsigned cameraX(unsigned along) const {
    // Small triangular steering oscillation, no trig and no discontinuous turns.
    const unsigned p = (along >> 3) & 63u;
    const int bend = (p < 16u) ? int(p) : (p < 48u ? 32 - int(p) : int(p) - 64);
    return unsigned((64 + bend / 4) & 127);
  }

  void buildImage() {
    const unsigned camY = (route_q8_ >> 8) & 127u;
    const unsigned camX = cameraX(camY);
    const unsigned eye = eye_;
    const int horizon = horizon_;

    // Sky and lower distance haze are written first; projected terrain replaces
    // only the bounded vertical spans exposed by the height-field silhouette.
    for (unsigned y = 0; y < kHeight; ++y) {
      const unsigned skyLevel = (y < unsigned(horizon))
        ? clampShade(8 + int(y * 18u / unsigned(std::max(1, horizon))))
        : clampShade(std::max(14, 29 - int((y - unsigned(horizon)) / 32u)));
      const unsigned base = y < unsigned(horizon) ? Sky : Mist;
      const uint8_t index = uint8_t(base * 32u + skyLevel);
      std::fill(image_ + y * kWidth, image_ + (y + 1u) * kWidth, index);
    }

    for (unsigned sx = 0; sx < kWidth; ++sx) {
      int yTop = int(kHeight);
      for (int depth = int(kMaxDepth); depth >= int(kDepthStep); depth -= int(kDepthStep)) {
        const int lateral = int(sx) - int(kWidth / 2u);
        const int dx = (lateral * depth) / kFocal;
        const int mapX = (int(camX) + dx) & 127;
        const unsigned along = (camY + unsigned(depth)) & 127u;
        const unsigned h = arena_[along * kMapSide + unsigned(mapX)];
        const int topRaw = horizon + (int(eye) - int(h)) * kFocal / depth;
        if (topRaw >= yTop) continue;
        const int top = std::max(0, topRaw);
        if (top >= yTop) continue;

        int lateralWorld = (mapX - 64 + 128) & 127;
        if (lateralWorld > 64) lateralWorld -= 128;
        const unsigned material = materialAt(lateralWorld, along, h, sx, unsigned(top));
        const int zShade = 27 - depth * 17 / int(kMaxDepth);
        const unsigned edgeLight = (h > arena_[along * kMapSide + unsigned((mapX + 1) & 127)]) ? 4u : 0u;
        const unsigned pulse = ((frame_ >> 3) + along / 8u + sx / 37u) & 7u;
        for (int py = top; py < yTop; ++py) {
          unsigned shade = clampShade(zShade + int(edgeLight) + (int(pulse) - 3) / 3);
          const unsigned brick = (unsigned(py) + along * 3u + sx / 8u) & 15u;
          if ((material == Limestone || material == Copper || material == DeepStone) && brick == 0u)
            shade = clampShade(int(shade) + 3);
          unsigned mat = material;
          if ((material == Limestone || material == Copper) &&
              ((sx + along) & 15u) < 2u &&
              ((unsigned(py) + along * 3u) & 15u) >= 4u &&
              ((unsigned(py) + along * 3u) & 15u) <= 8u) {
            mat = (preset_ == 1u) ? Turquoise : Ember;
            shade = clampShade(int(shade) + 5);
          }
          if (material == Road && ((sx + (along >> 1)) % 19u) < 2u)
            mat = Ember;
          image_[unsigned(py) * kWidth + sx] = uint8_t(mat * 32u + shade);
        }
        yTop = top;
      }
    }

    // Ground-plane fill for the low central avenue. Each pixel is projected
    // back into the same voxel height map; elevated blocks naturally mask the
    // route, while pavement and curbs remain visible at their correct depth.
    for (unsigned py = unsigned(std::max(0, horizon + 1)); py < kHeight; ++py) {
      const unsigned rowDistance = py - unsigned(std::max(0, horizon));
      if (!rowDistance) continue;
      const unsigned depth = unsigned(std::max(1, (int(eye) - 5) * kFocal / int(rowDistance)));
      if (depth > kMaxDepth) continue;
      const unsigned along = (camY + depth) & 127u;
      for (unsigned sx = 0; sx < kWidth; ++sx) {
        const int lateral = int(sx) - int(kWidth / 2u);
        const int dx = (lateral * int(depth)) / kFocal;
        const int mapX = (int(camX) + dx) & 127;
        const unsigned h = arena_[along * kMapSide + unsigned(mapX)];
        int roadLateral = (mapX - 64 + 128) & 127;
        if (roadLateral > 64) roadLateral -= 128;
        const int across = roadLateral < 0 ? -roadLateral : roadLateral;
        if (across > 5 || h > 12u) continue;
        const unsigned level = clampShade(28 - int(depth * 10u / kMaxDepth));
        unsigned material = (across >= 4) ? Copper : Road;
        const unsigned stripePhase = (along + (frame_ >> 2)) & 31u;
        if (across <= 3 && across >= 2) material = Ember;
        else if (across == 0 && stripePhase < 3u) material = Turquoise;
        image_[py * kWidth + sx] = uint8_t(material * 32u + level);
      }
    }
  }

  uint8_t* arena_ = nullptr;
  uint8_t* image_ = nullptr;
  uint16_t colors_[256]{};
  uint32_t seed_ = kDefaultSeed;
  uint32_t frame_ = 0;
  uint32_t route_q8_ = 0;
  uint16_t eye_ = 41u;
  int16_t horizon_ = kDefaultHorizon;
  unsigned preset_ = 0;
};

constexpr SceneInfo CitadelVoxel::kInfo;

} // namespace

Scene* makeCitadelVoxel() { return new (std::nothrow) CitadelVoxel(); }

}}} // namespace visions::population::experimental
