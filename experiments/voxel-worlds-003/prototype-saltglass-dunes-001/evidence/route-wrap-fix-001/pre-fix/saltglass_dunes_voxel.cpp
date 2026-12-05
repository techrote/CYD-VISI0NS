#include "saltglass_dunes_voxel.h"
#include "visions/population/common.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <new>

namespace visions { namespace population {

#if defined(VISIONS_SALTGLASS_COUNT_WORK)
uint32_t saltglassProjectionSamples = 0;
#endif

namespace {

constexpr unsigned kSide = 128u;
constexpr unsigned kCells = kSide * kSide;
constexpr unsigned kHeightBytes = kCells;
constexpr unsigned kMaterialBytes = kCells / 2u;
constexpr unsigned kImageBytes = unsigned(kWidth) * unsigned(kHeight);
constexpr unsigned kDepthStep = 2u;
constexpr unsigned kMaxDepth = 72u;
constexpr unsigned kDepthCount = kMaxDepth / kDepthStep;
constexpr unsigned kHeightMax = 72u;
constexpr unsigned kHeightLevels = kHeightMax / 2u + 1u;
constexpr unsigned kMaxProjectionSamples = unsigned(kWidth) * kDepthCount;
constexpr unsigned kThemeEntries = 65u;
constexpr uint32_t kMapMaskQ8 = (kSide * 256u) - 1u;
constexpr int kFocal = 148;
constexpr int kDefaultHorizon = 72;
constexpr uint32_t kSeed = 0x53414c54u; // SALT
constexpr size_t kArenaBytes = kHeightBytes + kMaterialBytes + kImageBytes;

static_assert(kArenaBytes == 101376u, "Saltglass Dunes arena budget changed");
static_assert(kMaxProjectionSamples == 11520u, "Saltglass Dunes projection bound changed");

enum Material : unsigned { LowSand = 0u, DuneFace = 1u, Crest = 2u,
                           SaltPan = 3u, DarkRock = 4u, SilicaSpire = 5u };

struct Rgb { unsigned r, g, b; };

// Keep the three material palettes visually distinct while sharing the same
// inexpensive material/fog expansion path.
constexpr Rgb kMaterials[kPresetCount][6] = {
  {{102,38,40}, {207,95,49}, {255,190,105}, {125,154,163}, {54,43,58}, {245,126,185}},
  {{30,65,92}, {56,121,159}, {150,217,229}, {45,130,152}, {22,37,62}, {179,247,255}},
  {{37,76,52}, {119,142,61}, {222,210,117}, {60,130,105}, {42,48,38}, {184,250,194}}
};

constexpr Rgb kFog[kPresetCount] = {{14,18,36}, {8,21,42}, {11,24,31}};
constexpr Rgb kSkyTop[kPresetCount] = {{5,8,24}, {4,14,31}, {4,12,19}};
constexpr Rgb kSkyLine[kPresetCount] = {{91,48,53}, {20,87,115}, {46,99,83}};

constexpr unsigned clamp8(unsigned value) { return value > 255u ? 255u : value; }
constexpr unsigned channel(unsigned value) { return clamp8(value); }

constexpr Rgb scale(Rgb color, unsigned amount_q7) {
  return {channel(color.r * amount_q7 / 128u),
          channel(color.g * amount_q7 / 128u),
          channel(color.b * amount_q7 / 128u)};
}

constexpr Rgb blend(Rgb a, Rgb b, unsigned amount) {
  const unsigned inverse = 255u - amount;
  return {(a.r * inverse + b.r * amount + 127u) / 255u,
          (a.g * inverse + b.g * amount + 127u) / 255u,
          (a.b * inverse + b.b * amount + 127u) / 255u};
}

constexpr uint16_t pack565(Rgb color) {
  return uint16_t(((color.r & 248u) << 8) |
                  ((color.g & 252u) << 3) |
                  (color.b >> 3));
}

constexpr auto makeThemes() {
  std::array<std::array<uint16_t, kThemeEntries>, kPresetCount> result{};
  for (unsigned preset = 0; preset < kPresetCount; ++preset) {
    for (unsigned code = 0; code < 16u; ++code) {
      const unsigned material = code & 7u;
      const unsigned light = (code & 8u) ? 150u : 94u;
      const Rgb base = scale(kMaterials[preset][material < 6u ? material : 0u], light);
      for (unsigned fog = 0; fog < 4u; ++fog) {
        const unsigned index = 1u + code * 4u + fog;
        result[preset][index] = pack565(blend(base, kFog[preset], fog * 55u));
      }
    }
  }
  return result;
}

constexpr auto kThemes = makeThemes();

inline unsigned noise(uint32_t seed, unsigned z, unsigned x) {
  return mix(seed ^ ((z / 3u) * 0x9e3779b9u) ^ ((x / 3u) * 0x85ebca6bu)) & 255u;
}

inline unsigned fogBand(unsigned depth) {
  return depth <= 8u ? 0u : depth <= 22u ? 1u : depth <= 44u ? 2u : 3u;
}

inline uint16_t skyColor(unsigned preset, int y, int horizon) {
  if (y <= horizon) {
    const unsigned t = unsigned(std::max(0, y)) * 255u /
                       unsigned(std::max(1, horizon));
    return pack565(blend(kSkyTop[preset], kSkyLine[preset], t));
  }
  const unsigned t = std::min(190u, unsigned(y - horizon) * 3u);
  return pack565(blend(kSkyLine[preset], kFog[preset], t));
}

class SaltglassDunes final : public Scene {
 public:
  const SceneInfo& info() const override { return kSaltglassDunesVoxelInfo; }
  bool supportsParallelUpdate() const override { return true; }

  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    height_ = arena.array<uint8_t>(kHeightBytes);
    material_ = arena.array<uint8_t>(kMaterialBytes);
    image_ = arena.array<uint8_t>(kImageBytes);
    if (!height_ || !material_ || !image_ || arena.used() != kArenaBytes) return false;

    seed_ = seed ? seed : kSeed;
    preset_ = preset % kPresetCount;
    frame_ = 0;
    camera_z_q8_ = 0;
    eye_ = 32;
    horizon_ = kDefaultHorizon;
    for (int x = 0; x < kWidth; ++x)
      ray_q8_[unsigned(x)] = int16_t(((x - kWidth / 2) * 256) / kFocal);
    buildWorld();
    rebuildProjection();
    project(nullptr);
    return !arena.failed();
  }

  void update(const FrameContext& frame) override {
    const unsigned pace = unsigned(unit(frame.params.x) * 255.0f + 0.5f);
    camera_z_q8_ = (camera_z_q8_ + 76u + pace * 92u / 255u) & kMapMaskQ8;
    const int requested_eye = 27 + int(unit(frame.params.y) * 12.0f + 0.5f);
    const int requested_horizon = effectiveHorizon(frame.horizon_row);
    if (requested_eye != eye_ || requested_horizon != horizon_) {
      eye_ = requested_eye;
      horizon_ = requested_horizon;
      rebuildProjection();
    }
    ++frame_;
    project(frame.compute);
  }

  void setHorizonRow(int16_t row, const Parameters& params) override {
    eye_ = 27 + int(unit(params.y) * 12.0f + 0.5f);
    horizon_ = effectiveHorizon(row);
    rebuildProjection();
    project(nullptr);
  }

  void renderSpan(int x, int y, int count, uint16_t* dst,
                  const RenderContext&) const override {
    const uint16_t background = skyColor(preset_, y, horizon_);
    const uint8_t* source = image_ + unsigned(y) * unsigned(kWidth) + unsigned(x);
    for (int i = 0; i < count; ++i) {
      const unsigned code = source[i];
      dst[i] = code ? kThemes[preset_][code] : background;
    }
  }

  uint64_t stateHash() const override {
    uint64_t hash = hashBytes(height_, kHeightBytes);
    hash = hashBytes(material_, kMaterialBytes, hash);
    hash = hashBytes(image_, kImageBytes, hash);
    hash = hashWord(hash, seed_);
    hash = hashWord(hash, preset_);
    hash = hashWord(hash, camera_z_q8_);
    hash = hashWord(hash, uint32_t(eye_));
    hash = hashWord(hash, uint32_t(horizon_));
    return hashWord(hash, frame_);
  }

 private:
  uint8_t* height_ = nullptr;
  uint8_t* material_ = nullptr;
  uint8_t* image_ = nullptr;
  uint8_t route_center_[kSide]{};
  int16_t ray_q8_[kWidth]{};
  // Heights are quantized to even levels, and screen rows are clipped to the
  // display. This compact 8-bit projection table is bit-equivalent on-screen
  // to storing unclipped signed rows for every possible byte height.
  uint8_t projected_row_[kDepthCount + 1u][kHeightLevels]{};
#if defined(VISIONS_SALTGLASS_COUNT_WORK)
  uint8_t work_count_[kWidth]{};
#endif
  uint32_t seed_ = kSeed;
  uint32_t frame_ = 0;
  uint32_t camera_z_q8_ = 0;
  int eye_ = 32;
  int horizon_ = kDefaultHorizon;
  unsigned preset_ = 0;

  static int effectiveHorizon(int16_t row) {
    return row < 0 ? kDefaultHorizon : std::max(32, std::min(144, int(row)));
  }

  void storeMaterial(unsigned index, unsigned code) {
    uint8_t& packed = material_[index >> 1];
    if (index & 1u) packed = uint8_t((packed & 0x0fu) | ((code & 0x0fu) << 4));
    else packed = uint8_t((packed & 0xf0u) | (code & 0x0fu));
  }

  unsigned loadMaterial(unsigned index) const {
    return (material_[index >> 1] >> ((index & 1u) * 4u)) & 0x0fu;
  }

  int saltRibbon(unsigned z) const {
    const int drift = sine(z * 256u + (seed_ & 65535u)) * 19 / 32768;
    return (64 + drift) & 127;
  }

  void buildWorld() {
    for (unsigned z = 0; z < kSide; ++z) {
      route_center_[z] = uint8_t(saltRibbon(z));
      const int ribbon_x = route_center_[z];
      const int broad = sine(z * 347u + (seed_ >> 4)) * 6 / 32768;
      for (unsigned x = 0; x < kSide; ++x) {
        const unsigned index = z * kSide + x;
        // Longitudinally drifting crests preserve the low central route while
        // letting the horizon reshape gradually into dunes rather than a
        // repeating sequence of transverse canyon walls.
        const int folded = (int(x) - 64 + int(z / 16u) + 32) & 63;
        const int distance = std::min(folded, 64 - folded);
        const int ripple = sine(z * 768u + x * 1216u + (seed_ >> 7)) * 4 / 32768;
        const unsigned grain = noise(seed_, z, x);
        int height = 20 + (32 - distance) * 3 / 4 + broad + ripple;
        unsigned material = DuneFace;

        const int ribbon_distance = std::abs(int(x) - ribbon_x);
        if (ribbon_distance <= 2) {
          height = 11 + int(grain & 3u);
          material = SaltPan;
        } else if (ribbon_distance <= 4) {
          height = 15 + int((grain >> 2) & 3u);
          material = LowSand;
        } else if (height >= 41) {
          material = Crest;
        } else if (grain < 15u) {
          material = DarkRock;
          height += 4;
        }

        // A sparse, chunk-coherent marker yields isolated silica needles;
        // only the center cell is raised, so a nearby landmark cannot turn
        // into a screen-wide wall.
        const uint32_t cluster = mix(seed_ ^ ((z / 3u) * 0x45d9f3bu) ^
                                     ((x / 3u) * 0x119de1f3u));
        if ((cluster % 181u) == 0u && (z % 3u) == 1u &&
            (x % 3u) == 1u && ribbon_distance > 6) {
          height = 40 + int((cluster >> 9) & 7u);
          material = SilicaSpire;
        }

        height = std::max(4, std::min(72, height));
        height = (height / 2) * 2;
        const unsigned light = ((grain ^ (grain >> 3) ^ unsigned(distance)) >> 5) & 1u;
        height_[index] = uint8_t(height);
        storeMaterial(index, material | (light << 3));
      }
    }
  }

  void rebuildProjection() {
    for (unsigned d = 1; d <= kDepthCount; ++d) {
      const int depth = int(d * kDepthStep);
      for (unsigned h = 0; h < kHeightLevels; ++h) {
        const int numerator = (int(h * 2u) - eye_) * kFocal;
        const int row = horizon_ - numerator / depth;
        projected_row_[d][h] = uint8_t(std::max(0, std::min(kHeight, row)));
      }
    }
  }

  void projectColumn(unsigned x) {
    const int ray = ray_q8_[x];
    const unsigned camera_z = camera_z_q8_ >> 8;
    unsigned ceiling = unsigned(kHeight);
#if defined(VISIONS_SALTGLASS_COUNT_WORK)
    uint8_t visits = 0;
#endif
    for (unsigned d = 1; d <= kDepthCount && ceiling; ++d) {
#if defined(VISIONS_SALTGLASS_COUNT_WORK)
      ++visits;
#endif
      const unsigned depth = d * kDepthStep;
      const unsigned z = (camera_z + depth) & (kSide - 1u);
      const int lateral_q8 = (int(route_center_[z]) << 8) + ray * int(depth);
      const unsigned lateral = (unsigned(lateral_q8) & kMapMaskQ8) >> 8;
      const unsigned index = z * kSide + lateral;
      const unsigned top = projected_row_[d][height_[index] >> 1];
      if (top >= ceiling) continue;

      const unsigned clipped = top;
      unsigned code = loadMaterial(index);
      code = 1u + code * 4u + fogBand(depth);
      uint8_t* destination = image_ + unsigned(x);
      for (unsigned row = clipped; row < ceiling; ++row)
        destination[row * unsigned(kWidth)] = uint8_t(code);
      ceiling = clipped;
    }
#if defined(VISIONS_SALTGLASS_COUNT_WORK)
    work_count_[x] = visits;
#endif
  }

  void project(ComputeExecutor* compute) {
    std::memset(image_, 0, kImageBytes);
#if defined(VISIONS_SALTGLASS_COUNT_WORK)
    saltglassProjectionSamples = 0;
#endif
    if (!compute) {
      for (unsigned x = 0; x < unsigned(kWidth); ++x) projectColumn(x);
    } else {
      compute->forRows(unsigned(kWidth), [](void* context, unsigned begin, unsigned end) {
        auto& scene = *static_cast<SaltglassDunes*>(context);
        for (unsigned x = begin; x < end; ++x) scene.projectColumn(x);
      }, this);
    }
#if defined(VISIONS_SALTGLASS_COUNT_WORK)
    for (unsigned x = 0; x < unsigned(kWidth); ++x)
      saltglassProjectionSamples += work_count_[x];
#endif
  }
};

} // namespace

const SceneInfo kSaltglassDunesVoxelInfo = {
  "saltglass", "SALTGLASS DUNES", "Fast voxel landscapes",
  "A low flight over wind-folded dunes and a wandering luminous salt ribbon.",
  "FLIGHT PACE", "CAMERA HEIGHT",
  {"ROSEGLASS DAWN", "BLUE SALT MOON", "VERDIGRIS MIRAGE"},
  kArenaBytes, kSeed
};

Scene* makeSaltglassDunesVoxel() { return new (std::nothrow) SaltglassDunes(); }

}} // namespace visions::population
