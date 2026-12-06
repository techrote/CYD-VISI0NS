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
#ifndef VISIONS_SALTGLASS_MAX_DEPTH
#define VISIONS_SALTGLASS_MAX_DEPTH 72u
#endif
constexpr unsigned kMaxDepth = VISIONS_SALTGLASS_MAX_DEPTH;
static_assert(kMaxDepth >= 24u && kMaxDepth <= 72u && (kMaxDepth % kDepthStep) == 0u,
              "Saltglass max depth must be an even value from 24 through 72");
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
static_assert(kMaxProjectionSamples <= 11520u, "Saltglass Dunes projection bound changed");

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

inline unsigned latticeByte(uint32_t seed, unsigned gx, unsigned gy) {
  return mix(seed ^ (gx * 0x9e3779b9u) ^ (gy * 0x85ebca6bu)) >> 24;
}

// Four periodic value-noise octaves form a continuous 128×128 torus. Each
// octave's lattice repeats exactly at the map seam; bilinear interpolation
// keeps neighboring cells on both sides of the seam close in value.
inline unsigned periodicValueNoise(uint32_t seed, unsigned x, unsigned z,
                                   unsigned cell_size) {
  const unsigned lattice_side = kSide / cell_size;
  const unsigned lattice_mask = lattice_side - 1u;
  const unsigned gx = (x / cell_size) & lattice_mask;
  const unsigned gz = (z / cell_size) & lattice_mask;
  const unsigned fx = ((x % cell_size) * 256u) / cell_size;
  const unsigned fz = ((z % cell_size) * 256u) / cell_size;
  const unsigned x1 = (gx + 1u) & lattice_mask;
  const unsigned z1 = (gz + 1u) & lattice_mask;
  const unsigned a = latticeByte(seed, gx, gz);
  const unsigned b = latticeByte(seed, x1, gz);
  const unsigned c = latticeByte(seed, gx, z1);
  const unsigned d = latticeByte(seed, x1, z1);
  const unsigned top = (a * (256u - fx) + b * fx + 128u) >> 8;
  const unsigned bottom = (c * (256u - fx) + d * fx + 128u) >> 8;
  return (top * (256u - fz) + bottom * fz + 128u) >> 8;
}

inline uint32_t periodicNoise(uint32_t seed, unsigned x, unsigned z) {
  const unsigned fine = periodicValueNoise(seed ^ 0x243f6a88u, x, z, 4u);
  const unsigned medium = periodicValueNoise(seed ^ 0x85a308d3u, x, z, 8u);
  const unsigned broad = periodicValueNoise(seed ^ 0x13198a2eu, x, z, 16u);
  const unsigned large = periodicValueNoise(seed ^ 0x03707344u, x, z, 32u);
  return fine | (medium << 8) | (broad << 16) | (large << 24);
}

inline int routeCenterQ8(uint32_t z_q8) {
  // Two phase units per Q8 route unit produce exactly one cycle per 128 cells.
  return 64 * 256 + sine(z_q8 * 2u) * (3 * 256) / 32768;
}

inline unsigned routeCenterCell(unsigned z) {
  return unsigned(routeCenterQ8((z & (kSide - 1u)) * 256u) >> 8) & (kSide - 1u);
}

struct TerrainCell { uint8_t height; uint8_t material; };
inline int wrappedDelta(int a, int b);

TerrainCell makeTerrainCell(uint32_t seed, unsigned preset, unsigned z,
                            unsigned x, unsigned ribbon_x) {
  const uint32_t seed_phase = seed & 65535u;
  const uint32_t palette_phase = (preset % kPresetCount) * 4096u;
  const uint32_t phase = z * 512u + seed_phase + palette_phase;
  const int shoulder_wave = sine(phase);
  const int left_center = (int(ribbon_x) - 29 + sine(phase + 16384u) * 9 / 32768) & 127;
  const int right_center = (int(ribbon_x) + 29 + sine(phase + 49152u) * 9 / 32768) & 127;
  const int left_distance = std::abs(wrappedDelta(int(x), left_center));
  const int right_distance = std::abs(wrappedDelta(int(x), right_center));
  const int left_amp = 8 + std::max(0, shoulder_wave) * 22 / 32768;
  const int right_amp = 8 + std::max(0, -shoulder_wave) * 22 / 32768;
  const int left_field = std::max(0, 28 - left_distance) * left_amp / 28;
  const int right_field = std::max(0, 28 - right_distance) * right_amp / 28;
  // Two additional broad, phase-offset fields keep the shoulders from reading
  // as rigid parallel walls. Their integer cycle counts divide the 128-cell
  // map, so both fields close exactly at the world seam.
  const int field_a = sine(z * 512u + x * 512u + seed_phase + palette_phase) * 4 / 32768;
  const int field_b = sine(z * 1024u + x * 512u + seed_phase + palette_phase + 16384u) * 3 / 32768;
  const uint32_t grain = periodicNoise(seed, x, z);
  const int ribbon_distance = std::abs(wrappedDelta(int(x), int(ribbon_x)));
  const int shoulder = std::max(left_field, right_field);
  int height = 17 + left_field + right_field + field_a + field_b +
               int((grain >> 30) & 3u) - 1;
  unsigned material = DuneFace;

  if (ribbon_distance <= 2) {
    height = 11 + int(grain & 3u);
    material = SaltPan;
  } else if (ribbon_distance <= 5) {
    height = 15 + int((grain >> 2) & 3u);
    material = LowSand;
  } else if (shoulder >= 24) {
    material = Crest;
  } else if (shoulder <= 7 && ((grain >> 8) & 15u) < 3u) {
    material = DarkRock;
    height += 2;
  }

  if (material == Crest && (grain & 31u) == 0u && ribbon_distance > 6) {
    height += 5 + int((grain >> 11) & 7u);
    material = SilicaSpire;
  }
  height = std::max(4, std::min(int(kHeightMax), height));
  height = (height / 2) * 2;
  const unsigned light = ((grain >> 7) ^ unsigned(shoulder)) & 1u;
  return {uint8_t(height), uint8_t(material | (light << 3))};
}

#if defined(VISIONS_SALTGLASS_TEST_HOOKS)
SaltglassWrapMetrics measureWrap(uint32_t seed, unsigned preset) {
  unsigned max_height_step = 0;
  for (unsigned x = 0; x < kSide; ++x) {
    const auto before = makeTerrainCell(seed, preset, kSide - 1u, x,
                                        routeCenterCell(kSide - 1u));
    const auto after = makeTerrainCell(seed, preset, 0u, x, routeCenterCell(0u));
    const unsigned delta = unsigned(std::abs(int(before.height) - int(after.height)));
    max_height_step = std::max(max_height_step, delta);
  }
  const uint32_t route_before = uint32_t(routeCenterQ8(kMapMaskQ8 - 7u));
  // At maximum pace the crossing step advances 168 Q8 units: 32760 → 160.
  const uint32_t route_after = uint32_t(routeCenterQ8(160u));
  const unsigned route_delta = unsigned(std::abs(int(route_before) - int(route_after)));
  return {max_height_step, route_delta};
}
#endif

inline int wrappedDelta(int a, int b) {
  int d = (a - b) & 127;
  return d > 63 ? d - 128 : d;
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

  void buildWorld() {
    for (unsigned z = 0; z < kSide; ++z) {
      route_center_[z] = uint8_t(routeCenterCell(z));
      for (unsigned x = 0; x < kSide; ++x) {
        const unsigned index = z * kSide + x;
        const TerrainCell cell = makeTerrainCell(seed_, preset_, z, x,
                                                  route_center_[z]);
        height_[index] = cell.height;
        storeMaterial(index, cell.material);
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

#if defined(VISIONS_SALTGLASS_TEST_HOOKS)
SaltglassWrapMetrics saltglassWrapMetrics(uint32_t seed, unsigned preset) {
  return measureWrap(seed ? seed : kSeed, preset % kPresetCount);
}
#endif

const SceneInfo kSaltglassDunesVoxelInfo = {
  "saltglass", "SALTGLASS DUNES", "Fast voxel landscapes",
  "A low flight over wind-folded dunes and a wandering luminous salt ribbon.",
  "FLIGHT PACE", "CAMERA HEIGHT",
  {"ROSEGLASS DAWN", "BLUE SALT MOON", "VERDIGRIS MIRAGE"},
  kArenaBytes, kSeed
};

Scene* makeSaltglassDunesVoxel() { return new (std::nothrow) SaltglassDunes(); }

}} // namespace visions::population
