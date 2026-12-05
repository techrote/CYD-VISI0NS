#include "abyssal_archive_voxel.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <new>

namespace visions { namespace population {
#if defined(VISIONS_ABYSSAL_COUNT_WORK)
AbyssalArchiveWorkCounters gAbyssalArchiveWork{};
#define ABYSSAL_COUNT(field, amount) (gAbyssalArchiveWork.field += uint32_t(amount))
#else
#define ABYSSAL_COUNT(field, amount) ((void)0)
#endif
namespace {

constexpr unsigned kSide = 128u;
constexpr unsigned kCells = kSide * kSide;
constexpr unsigned kHeightBytes = kCells;
constexpr unsigned kMaterialBytes = kCells / 2u;
constexpr unsigned kFrameBytes = unsigned(kWidth) * unsigned(kHeight);
constexpr unsigned kArenaBytes = kHeightBytes + kMaterialBytes + kFrameBytes;
constexpr unsigned kMaxDepth = 88u;
constexpr int kFocal = 184;
constexpr int kDefaultHorizon = 66;
constexpr uint32_t kMask = kSide - 1u;

constexpr auto makeReciprocals() {
  std::array<uint16_t, kMaxDepth + 1u> values{};
  for (unsigned d = 1; d <= kMaxDepth; ++d) values[d] = uint16_t(65536u / d);
  return values;
}
constexpr auto kDepthReciprocalQ16 = makeReciprocals();
constexpr auto makeHorizonReciprocals() {
  std::array<uint16_t, 145u> values{};
  for (unsigned row = 1; row < values.size(); ++row) values[row] = uint16_t(65536u / row);
  return values;
}
constexpr auto kHorizonReciprocalQ16 = makeHorizonReciprocals();

static_assert(kArenaBytes == 101376u, "Abyssal Archive must fit the established scene arena");
static_assert(kFocal * 63 < 65536, "Q16 depth reciprocal correction bound changed");
static_assert((kHeight - 1) * 255 < 65536, "Q16 sky reciprocal correction bound changed");

enum Material : unsigned {
  Water = 0u, Tile = 1u, BlueStone = 2u, IceWall = 3u,
  Pillar = 4u, Lamp = 5u, Coral = 6u, Deep = 7u
};

struct Rgb { unsigned r, g, b; };

constexpr unsigned clamp8(unsigned n) { return n > 255u ? 255u : n; }
constexpr uint16_t pack565(Rgb c) {
  return uint16_t(((c.r & 248u) << 8) | ((c.g & 252u) << 3) | (c.b >> 3));
}
constexpr Rgb mix(Rgb a, Rgb b, unsigned t) {
  return {clamp8((a.r * (255u-t) + b.r*t + 127u) / 255u),
          clamp8((a.g * (255u-t) + b.g*t + 127u) / 255u),
          clamp8((a.b * (255u-t) + b.b*t + 127u) / 255u)};
}
constexpr uint32_t hash(uint32_t x) {
  x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15;
  x *= 0x846ca68bu; return x ^ (x >> 16);
}
constexpr int tri(unsigned p) {
  const int q = int(p & 127u);
  return q < 64 ? q : 127 - q;
}
constexpr unsigned packedMaterial(const uint8_t* map, unsigned index) {
  const uint8_t v = map[index >> 1];
  return (index & 1u) ? unsigned(v >> 4) : unsigned(v & 15u);
}
void storeMaterial(uint8_t* map, unsigned index, unsigned value) {
  uint8_t& v = map[index >> 1];
  if (index & 1u) v = uint8_t((v & 15u) | ((value & 15u) << 4));
  else v = uint8_t((v & 0xf0u) | (value & 15u));
}

constexpr Rgb kBase[kPresetCount][8] = {
  {{9,67,89}, {31,137,151}, {34,75,105}, {17,42,70}, {49,104,131}, {255,183,96}, {83,212,201}, {4,12,29}},
  {{16,58,80}, {66,137,158}, {43,82,115}, {34,56,76}, {111,153,161}, {255,187,116}, {161,207,175}, {5,15,28}},
  {{6,54,88}, {16,126,160}, {34,71,117}, {20,41,82}, {44,123,164}, {239,156,106}, {224,105,137}, {7,11,34}}
};
constexpr Rgb kFog = {3,12,28};
constexpr auto makeTheme() {
  std::array<std::array<std::array<uint16_t, 4>, 8>, kPresetCount> values{};
  for (unsigned p = 0; p < kPresetCount; ++p)
    for (unsigned m = 0; m < 8u; ++m)
      for (unsigned f = 0; f < 4u; ++f)
        values[p][m][f] = pack565(mix(kBase[p][m], kFog, f * 53u));
  return values;
}
constexpr auto kTheme = makeTheme();

constexpr SceneInfo kInfo = {
  "abyssalarchive", "ABYSSAL ARCHIVE", "Voxel interiors",
  "Low camera glide through a drowned, rib-vaulted archive with blue tile, luminous niches and coral growth",
  "Route pace", "Eye height",
  {"The Blue Archive", "Silted Gallery", "Coral Reliquary"},
  kArenaBytes, 0xA8A55A17u
};

class AbyssalArchive final : public Scene {
 public:
  const SceneInfo& info() const override { return kInfo; }

  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    height_ = arena.array<uint8_t>(kHeightBytes);
    material_ = arena.array<uint8_t>(kMaterialBytes);
    image_ = arena.array<uint8_t>(kFrameBytes);
    if (!height_ || !material_ || !image_ || arena.used() != kArenaBytes) return false;
    seed_ = seed ? seed : kInfo.default_seed;
    preset_ = preset % kPresetCount;
    frame_ = camera_z_ = 0;
    eye_ = 16;
    horizon_ = kDefaultHorizon;
    for (int x = 0; x < kWidth; ++x)
      ray_q8_[unsigned(x)] = int16_t(((x - kWidth / 2) * 256) / kFocal);
    rebuildProjectionTables(true);
    buildWorld();
    project();
    return !arena.failed();
  }

  void update(const FrameContext& frame) override {
    const unsigned pace = unsigned(std::max(0.0f, std::min(1.0f, frame.params.x)) * 255.0f + 0.5f);
    camera_z_ = (camera_z_ + 1u + pace / 64u) & kMask;
    const int nextEye = 13 + int(std::max(0.0f, std::min(1.0f, frame.params.y)) * 7.0f + 0.5f);
    const int nextHorizon = frame.horizon_row < 0 ? kDefaultHorizon : std::max(32, std::min(144, int(frame.horizon_row)));
    const bool horizonChanged = nextHorizon != horizon_;
    const bool projectionChanged = nextEye != eye_ || horizonChanged;
    eye_ = nextEye;
    horizon_ = nextHorizon;
    if (projectionChanged) rebuildProjectionTables(horizonChanged);
    ++frame_;
    project();
  }

  void setHorizonRow(int16_t row, const Parameters& params) override {
    const int nextEye = 13 + int(std::max(0.0f, std::min(1.0f, params.y)) * 7.0f + 0.5f);
    const int nextHorizon = row < 0 ? kDefaultHorizon : std::max(32, std::min(144, int(row)));
    const bool horizonChanged = nextHorizon != horizon_;
    horizon_ = row < 0 ? kDefaultHorizon : std::max(32, std::min(144, int(row)));
    eye_ = nextEye;
    rebuildProjectionTables(horizonChanged);
    project();
  }

  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext&) const override {
    const uint8_t* source = image_ + unsigned(y) * unsigned(kWidth) + unsigned(x);
    for (int i = 0; i < count; ++i) {
      const uint8_t code = source[i];
      dst[i] = code == 0u ? sky_[unsigned(y)] : kTheme[preset_][(code - 1u) >> 2][(code - 1u) & 3u];
    }
  }

  uint64_t stateHash() const override {
    uint64_t h = hashBytes(height_, kHeightBytes);
    h = hashBytes(material_, kMaterialBytes, h);
    h = hashBytes(image_, kFrameBytes, h);
    h = hashBytes(&seed_, sizeof(seed_), h);
    h = hashBytes(&camera_z_, sizeof(camera_z_), h);
    h = hashBytes(&frame_, sizeof(frame_), h);
    h = hashBytes(&eye_, sizeof(eye_), h);
    h = hashBytes(&horizon_, sizeof(horizon_), h);
    return hashBytes(&preset_, sizeof(preset_), h);
  }

 private:
  uint8_t* height_ = nullptr;
  uint8_t* material_ = nullptr;
  uint8_t* image_ = nullptr;
  uint32_t seed_ = 0;
  uint32_t frame_ = 0;
  uint32_t camera_z_ = 0;
  int eye_ = 16;
  int horizon_ = kDefaultHorizon;
  unsigned preset_ = 0;
  std::array<int16_t, kWidth> ray_q8_{};
  std::array<int16_t, kMaxDepth + 1u> ground_row_{};
  std::array<uint16_t, kHeight> sky_{};

#if defined(__GNUC__)
  __attribute__((always_inline))
#endif
  static inline unsigned projectPositive(unsigned numerator, unsigned depth) {
    unsigned q = (numerator * kDepthReciprocalQ16[depth]) >> 16;
    if ((q + 1u) * depth <= numerator) ++q;
    return q;
  }

  static unsigned divideQ16(unsigned numerator, unsigned denominator, unsigned reciprocal) {
    unsigned q = (numerator * reciprocal) >> 16;
    if ((q + 1u) * denominator <= numerator) ++q;
    return q;
  }

  void rebuildProjectionTables(bool rebuildSky) {
    for (unsigned depth = 2; depth <= kMaxDepth; ++depth)
      ground_row_[depth] = int16_t(std::min(kHeight, horizon_ + int(projectPositive(unsigned(kFocal * eye_), depth))));
    if (rebuildSky) {
      const unsigned reciprocal = kHorizonReciprocalQ16[unsigned(horizon_)];
      for (int y = 0; y < kHeight; ++y) {
        const unsigned raw = divideQ16(unsigned(y * 255), unsigned(horizon_), reciprocal);
        const unsigned t = std::min(255u, raw);
        sky_[unsigned(y)] = pack565(mix(Rgb{3,12,29}, Rgb{7,55,73}, t));
      }
    }
  }

  void buildWorld() {
    for (unsigned z = 0; z < kSide; ++z) {
      const int center = 64 + (tri(z * 3u + (seed_ & 63u)) - 32) / 12;
      for (unsigned x = 0; x < kSide; ++x) {
        const int dx0 = int(x) - center;
        const int dx = dx0 > 64 ? dx0 - 128 : dx0 < -64 ? dx0 + 128 : dx0;
        const unsigned adx = unsigned(dx < 0 ? -dx : dx);
        const uint32_t n = hash(seed_ ^ (z * 0x45d9f3bu) ^ (x * 0x119de1f3u));
        unsigned floor_h = 10u + ((n >> 28) & 3u);
        unsigned mat = Water;
        if (adx < 23u) {
          if (adx >= 4u && adx <= 7u) mat = Tile;
          else if (adx >= 8u && adx <= 10u) mat = BlueStone;
          if (adx < 2u && (z & 7u) < 2u) { floor_h += 2u; mat = Tile; }
        } else {
          const unsigned rise = std::min(36u, (adx - 22u) * 2u);
          floor_h = 22u + rise + ((n >> 28) & 1u);
          mat = adx < 29u ? BlueStone : IceWall;
        }

        // Repeated, broken vault ribs: two rows of blocky piers and a sparse
        // overhead crown. They are world-fixed so the camera travels through.
        const unsigned rib_phase = (z + (seed_ >> 5)) % 22u;
        if (rib_phase < 2u && adx >= 21u && adx <= 25u) {
          floor_h = 45u + ((n >> 24) & 7u);
          mat = Pillar;
        }
        if (rib_phase == 1u && adx < 23u && adx > 16u) {
          floor_h = 34u + ((n >> 21) & 3u);
          mat = (adx & 1u) ? BlueStone : Tile;
        }

        // Warm lantern niches recur asymmetrically, while coral bulbs add a
        // restrained second accent without per-pixel lighting math.
        if (((z + (seed_ & 15u)) % 29u) <= 4u && adx >= 23u && adx <= 28u) {
          floor_h = 30u; mat = Lamp;
        } else if (((x * 3u + z * 5u + (seed_ >> 8)) % 67u) == 0u && adx > 8u) {
          floor_h = std::min(56u, floor_h + 12u); mat = Coral;
        }

        const unsigned idx = z * kSide + x;
        height_[idx] = uint8_t(std::min(63u, floor_h));
        storeMaterial(material_, idx, mat);
      }
    }
  }

  void project() {
#if defined(VISIONS_ABYSSAL_COUNT_WORK)
    gAbyssalArchiveWork = {};
#endif
    for (int x = 0; x < kWidth; ++x) {
      ABYSSAL_COUNT(columns, 1u);
      // Ray slope is Q8 in world-cell units per depth cell.
      const int ray_q8 = ray_q8_[unsigned(x)];
      for (unsigned y = 0; y < unsigned(kHeight); ++y) {
        const unsigned p = y * unsigned(kWidth) + unsigned(x);
        image_[p] = 0u;
        ABYSSAL_COUNT(clear_writes, 1u);
      }

      int floorClip = kHeight;
      // Near-to-far: each ground row is filled once; a nearby wall ends this
      // column's march because it occludes the route behind it.
      for (int depth = 2; depth <= int(kMaxDepth); ++depth) {
        ABYSSAL_COUNT(depth_samples, 1u);
        const int lateral = (ray_q8 * depth) >> 8;
        const unsigned worldZ = (camera_z_ + unsigned(depth)) & kMask;
        const int center = 64 + (tri(worldZ * 3u + (seed_ & 63u)) - 32) / 12;
        const unsigned worldX = unsigned((center + lateral) & int(kMask));
        const unsigned index = worldZ * kSide + worldX;
        const unsigned h = height_[index];
        const unsigned mat = packedMaterial(material_, index);
        const int groundY = ground_row_[unsigned(depth)];
        const unsigned aboveEye = h > unsigned(eye_) ? h - unsigned(eye_) : 0u;
        const int topY = horizon_ - int(projectPositive(unsigned(kFocal) * aboveEye, unsigned(depth)));

        if (groundY < floorClip) {
          const unsigned fog = depth < 18 ? 0u : depth < 36 ? 1u : depth < 60 ? 2u : 3u;
          uint8_t code = uint8_t(1u + mat * 4u + fog);
          if (mat == Water && ((frame_ / 7u + worldX * 5u + worldZ * 3u) & 31u) == 0u)
            code = uint8_t(1u + unsigned(Coral) * 4u + fog);
          for (int y = std::max(0, groundY); y < floorClip && y < kHeight; ++y)
            { image_[unsigned(y) * unsigned(kWidth) + unsigned(x)] = code; ABYSSAL_COUNT(floor_writes, 1u); }
          floorClip = std::max(0, groundY);
        }

        // A monumental transverse gate appears every 64 world cells. Its
        // lintel and paired posts are projected from world-space depth, so the
        // camera passes through the opening rather than scrolling a screen UI.
        const unsigned gatePhase = (worldZ + (seed_ >> 3)) & 63u;
        const unsigned absLateral = unsigned(lateral < 0 ? -lateral : lateral);
        if (gatePhase < 2u && depth >= 12) {
          const int lintelBottom = horizon_ - int(projectPositive(unsigned(kFocal * 4), unsigned(depth)));
          if (absLateral >= 8u && absLateral <= 10u) {
            const uint8_t post = uint8_t(1u + unsigned(Pillar) * 4u + (depth < 30 ? 0u : depth < 52 ? 1u : 2u));
            for (int y = std::max(0, lintelBottom); y < std::min(kHeight, groundY); ++y) {
              image_[unsigned(y) * unsigned(kWidth) + unsigned(x)] = post;
              ABYSSAL_COUNT(wall_writes, 1u);
            }
            break;
          } else if (absLateral < 8u && lintelBottom >= 0) {
            const uint8_t lintel = uint8_t(1u + unsigned(Lamp) * 4u + (depth < 30 ? 0u : depth < 52 ? 1u : 2u));
            for (int y = 0; y <= lintelBottom; ++y) {
              const unsigned p = unsigned(y) * unsigned(kWidth) + unsigned(x);
              if (image_[p] == 0u) { image_[p] = lintel; ABYSSAL_COUNT(rib_writes, 1u); }
            }
          }
        }

        const bool wall = mat != Water && mat != Tile && h > unsigned(eye_ + 2);
        if (wall && topY < groundY) {
          const unsigned fog = depth < 16 ? 0u : depth < 32 ? 1u : depth < 56 ? 2u : 3u;
          const uint8_t code = uint8_t(1u + mat * 4u + fog);
          const int y0 = std::max(0, topY);
          const int y1 = std::min(kHeight - 1, groundY);
          for (int y = y0; y <= y1; ++y) { image_[unsigned(y) * unsigned(kWidth) + unsigned(x)] = code; ABYSSAL_COUNT(wall_writes, 1u); }
          break;
        }

        // Broken stone-vault rings break up the open water ceiling. Their
        // spacing and chipped edges are encoded in the world route, not time.
        const unsigned phase = (worldZ + (seed_ >> 5)) % 22u;
        if ((phase == 0u || phase == 1u) && depth >= 17) {
          const int ceilingY = horizon_ - int(projectPositive(unsigned(kFocal * (22 - eye_)), unsigned(depth)));
          const int stop = std::min(kHeight - 1, ceilingY);
          const unsigned fog = depth < 28 ? 1u : depth < 56 ? 2u : 3u;
          const uint8_t rib = uint8_t(1u + unsigned(Pillar) * 4u + fog);
          for (int y = 0; y <= stop; ++y) {
            if (image_[unsigned(y) * unsigned(kWidth) + unsigned(x)] == 0u)
              { image_[unsigned(y) * unsigned(kWidth) + unsigned(x)] = rib; ABYSSAL_COUNT(rib_writes, 1u); }
          }
        }
      }
    }
  }
};

} // namespace

Scene* makeAbyssalArchiveVoxel() { return new (std::nothrow) AbyssalArchive(); }

}} // namespace visions::population
