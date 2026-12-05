#include "rift_voxel.h"
#include "visions/population/common.h"
#include "visions/population/depth_reciprocal.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <new>

namespace visions { namespace population {
namespace {

constexpr unsigned kMapSide = 128u;
constexpr unsigned kMapCells = kMapSide * kMapSide;
constexpr unsigned kHeightBytes = kMapCells;
constexpr unsigned kMaterialBytes = kMapCells / 2u;
constexpr unsigned kFrameBytes = unsigned(kWidth) * unsigned(kHeight);
constexpr unsigned kSceneBytes = kHeightBytes + kMaterialBytes + kFrameBytes;
constexpr int kFocal = 142;
// Keep the accepted low-camera framing and 96-cell route depth. A shorter,
// more downward alternative was auditioned and rejected for these palettes.
constexpr int kHorizon = 72;
constexpr unsigned kMaxDepth = 96u;
constexpr unsigned kDepthStep = 2u;
constexpr unsigned kMaxSamplesPerFrame = unsigned(kWidth) * (kMaxDepth / kDepthStep);
constexpr unsigned kThemeEntries = 65u;
constexpr unsigned kFogLevels = 4u;
constexpr uint32_t kMapMaskQ8 = 0x7fffu;
constexpr uint32_t kDefaultSeed = 0x52494654u;

static_assert(kSceneBytes == 101376u, "Rift Causeway arena budget changed");
static_assert(kMaxSamplesPerFrame == 15360u, "Rift Causeway ray bound changed");
static_assert((112u - 12u) * unsigned(kFocal) < 16384u,
              "Rift Causeway reciprocal projection bound changed");

enum Material : unsigned {
  Lava = 0u, Floor = 1u, Bank = 2u, Strata = 3u,
  Wall = 4u, Dust = 5u, Glass = 6u, Arch = 7u
};

struct Rgb {
  unsigned r, g, b;
};

constexpr Rgb kBaseColors[kPresetCount][8] = {
  // Amber Rift: lava, floor, bank, strata, wall, dust, glass, arch.
  {{255,100,20},{53,38,42},{87,47,38},{137,74,42},
   {91,49,48},{135,89,64},{253,194,92},{167,82,45}},
  // Blue Glass Rift.
  {{42,221,211},{31,58,67},{30,73,85},{42,118,128},
   {32,66,88},{55,96,109},{143,255,242},{31,109,135}},
  // Cinder Crown.
  {{255,58,46},{52,28,48},{85,35,47},{125,45,69},
   {71,31,66},{128,48,66},{255,143,99},{120,40,73}}
};
constexpr Rgb kFogColors[kPresetCount] = {
  {57,33,43}, {20,72,83}, {62,18,43}
};
constexpr Rgb kSkyTop[kPresetCount] = {
  {6,11,25}, {4,13,27}, {11,7,22}
};
constexpr Rgb kSkyHorizon[kPresetCount] = {
  {50,25,43}, {15,64,83}, {54,14,41}
};

constexpr unsigned channel(unsigned value) {
  return value > 255u ? 255u : value;
}
constexpr Rgb scaleRgb(Rgb c, unsigned factor_q7) {
  return {channel(c.r * factor_q7 / 128u),
          channel(c.g * factor_q7 / 128u),
          channel(c.b * factor_q7 / 128u)};
}
constexpr Rgb mixRgb(Rgb a, Rgb b, unsigned amount) {
  const unsigned inverse = 255u - amount;
  return {(a.r * inverse + b.r * amount + 127u) / 255u,
          (a.g * inverse + b.g * amount + 127u) / 255u,
          (a.b * inverse + b.b * amount + 127u) / 255u};
}
constexpr uint16_t pack565(Rgb c) {
  return uint16_t(((c.r & 248u) << 8) |
                  ((c.g & 252u) << 3) |
                  (c.b >> 3));
}
constexpr auto makeTheme() {
  std::array<std::array<uint16_t, kThemeEntries>, kPresetCount> colors{};
  for (unsigned preset = 0; preset < kPresetCount; ++preset) {
    for (unsigned material_code = 0; material_code < 16u; ++material_code) {
      const unsigned material = material_code & 7u;
      const unsigned bright = (material_code & 8u) ? 148u : 96u;
      const Rgb lit = scaleRgb(kBaseColors[preset][material], bright);
      for (unsigned fog = 0; fog < kFogLevels; ++fog) {
        const unsigned fog_mix = fog * 56u;
        const unsigned index = 1u + material_code * kFogLevels + fog;
        colors[preset][index] = pack565(mixRgb(lit, kFogColors[preset], fog_mix));
      }
    }
  }
  return colors;
}
constexpr auto kThemeColors = makeTheme();

inline unsigned noise(uint32_t seed, unsigned z, unsigned y, unsigned cell) {
  const unsigned period = kMapSide / cell;
  const unsigned gx = (z / cell) % period;
  const unsigned gy = (y / cell) % period;
  return mix(seed ^ (gx * 0x045d9f3bu) ^ (gy * 0x119de1f3u)) & 255u;
}

inline int wrappedDelta(int a, int b) {
  int d = (a - b) & 127;
  return d > 63 ? d - 128 : d;
}

inline int divideProjection(int numerator, unsigned depth) {
  const bool negative = numerator < 0;
  const unsigned magnitude = unsigned(negative ? -numerator : numerator);
  unsigned quotient = (magnitude * detail::kVoxelDepthReciprocal[depth]) >> 16;
  if ((quotient + 1u) * depth <= magnitude) ++quotient;
  return negative ? -int(quotient) : int(quotient);
}

inline unsigned fogLevel(unsigned depth) {
  return depth < 24u ? 0u : depth < 48u ? 1u : depth < 80u ? 2u : 3u;
}

inline uint16_t skyColor(unsigned preset, int y, int horizon) {
  Rgb color;
  if (y <= horizon) {
    const unsigned t = unsigned(std::max(0, y)) * 255u / unsigned(horizon);
    color = mixRgb(kSkyTop[preset], kSkyHorizon[preset], t);
  } else {
    const unsigned t = std::min(190u, unsigned(y - horizon) * 2u);
    color = mixRgb(kSkyHorizon[preset], kFogColors[preset], t);
  }
  return pack565(color);
}

} // namespace

const SceneInfo kRiftVoxelInfo = {
  "riftvoxel", "RIFT CAUSEWAY", "Voxel landscapes",
  "Low-camera fault canyon with terraced walls, advancing stone ribs and an animated central seam",
  "Cruise speed", "Eye height",
  {"Amber Rift", "Blue Glass Rift", "Cinder Crown"},
  kSceneBytes, kDefaultSeed
};

namespace {

class RiftVoxel final : public Scene {
 public:
  const SceneInfo& info() const override { return kRiftVoxelInfo; }
  bool supportsParallelUpdate() const override { return true; }

  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    height_ = arena.array<uint8_t>(kHeightBytes);
    material_ = arena.array<uint8_t>(kMaterialBytes);
    image_ = arena.array<uint8_t>(kFrameBytes);
    if (!height_ || !material_ || !image_) return false;
    if (arena.used() != kSceneBytes) return false;

    preset_ = preset % kPresetCount;
    seed_ = seed ? seed : kDefaultSeed;
    frame_ = 0;
    camera_z_q8_ = 0;
    camera_height_ = 16;
    horizon_row_ = kHorizon;
    buildCenterline();
    buildWorld();
    project(camera_height_, nullptr);
    return !arena.failed();
  }

  void update(const FrameContext& frame) override {
    const unsigned speed = unsigned(unit(frame.params.x) * 255.0f + 0.5f);
    camera_z_q8_ = (camera_z_q8_ + 80u + speed * 112u / 255u) & kMapMaskQ8;
    camera_height_ = 12 + int(unit(frame.params.y) * 8.0f + 0.5f);
    horizon_row_ = effectiveHorizon(frame.horizon_row);
    ++frame_;
    project(camera_height_, frame.compute);
  }

  void setHorizonRow(int16_t row, const Parameters& params) override {
    horizon_row_ = effectiveHorizon(row);
    camera_height_ = 12 + int(unit(params.y) * 8.0f + 0.5f);
    project(camera_height_, nullptr);
  }

  void renderSpan(int x, int y, int count, uint16_t* dst,
                  const RenderContext& render) const override {
    (void)render;
    const uint16_t sky = skyColor(preset_, y, horizon_row_);
    const uint8_t* source = image_ + unsigned(y) * unsigned(kWidth) + unsigned(x);
    for (int i = 0; i < count; ++i) {
      const unsigned code = source[i];
      dst[i] = code ? kThemeColors[preset_][code] : sky;
    }
  }

  uint64_t stateHash() const override {
    uint64_t hash = hashBytes(height_, kHeightBytes);
    hash = hashBytes(material_, kMaterialBytes, hash);
    hash = hashBytes(image_, kFrameBytes, hash);
    hash = hashBytes(centerline_q8_.data(), sizeof(centerline_q8_), hash);
    hash = hashWord(hash, seed_);
    hash = hashWord(hash, preset_);
    hash = hashWord(hash, camera_z_q8_);
    hash = hashWord(hash, uint32_t(camera_height_));
    hash = hashWord(hash, uint32_t(horizon_row_));
    return hashWord(hash, frame_);
  }

 private:
  uint8_t* height_ = nullptr;
  uint8_t* material_ = nullptr;
  uint8_t* image_ = nullptr;
  std::array<uint16_t, kMapSide> centerline_q8_{};
  // Cache the current camera-fraction interpolation once per frame. The base
  // route stays unchanged; the cache is derived from camera_z_q8_ and is not
  // part of canonical state or the scene arena.
  std::array<uint16_t, kMapSide> frame_centerline_q8_{};
  uint32_t seed_ = 0;
  uint32_t frame_ = 0;
  uint32_t camera_z_q8_ = 0;
  int camera_height_ = 16;
  int horizon_row_ = kHorizon;
  unsigned preset_ = 0;

  static int effectiveHorizon(int16_t row) {
    return row < 0 ? kHorizon : std::max(32, std::min(144, int(row)));
  }

  void buildCenterline() {
    const uint32_t phase = mix(seed_ ^ 0x52494654u) & 65535u;
    for (unsigned z = 0; z < kMapSide; ++z) {
      const int broad = sine(z * 512u + phase) * 7 / 65536;
      const int bend = sine(z * 1024u + phase * 3u + 0x2d00u) * 5 / 65536;
      const unsigned center = unsigned(64 + broad + bend) & 127u;
      centerline_q8_[z] = uint16_t(center << 8);
    }
  }

  int centerlineAtQ8(uint32_t position_q8) const {
    const uint32_t wrapped = position_q8 & kMapMaskQ8;
    const unsigned z0 = wrapped >> 8;
    const unsigned z1 = (z0 + 1u) & 127u;
    const unsigned fraction = wrapped & 255u;
    const int c0 = centerline_q8_[z0];
    const int c1 = centerline_q8_[z1];
    int delta = c1 - c0;
    if (delta > 16384) delta -= 32768;
    else if (delta < -16384) delta += 32768;
    return (c0 + delta * int(fraction) / 256) & int(kMapMaskQ8);
  }

  void buildFrameCenterline() {
    const uint32_t fraction = camera_z_q8_ & 255u;
    for (unsigned z = 0; z < kMapSide; ++z) {
      const uint32_t position_q8 = (z << 8) | fraction;
      frame_centerline_q8_[z] = uint16_t(centerlineAtQ8(position_q8));
    }
  }

  void storeMaterial(unsigned index, unsigned code) {
    uint8_t& packed = material_[index >> 1];
    if (index & 1u)
      packed = uint8_t((packed & 0x0fu) | ((code & 0x0fu) << 4));
    else
      packed = uint8_t((packed & 0xf0u) | (code & 0x0fu));
  }

  unsigned loadMaterial(unsigned index) const {
    return (material_[index >> 1] >> ((index & 1u) * 4u)) & 0x0fu;
  }

  void buildWorld() {
    const unsigned lane_width = preset_ == 1u ? 4u : 3u;
    for (unsigned z = 0; z < kMapSide; ++z) {
      const int center = int(centerline_q8_[z] >> 8);
      for (unsigned y = 0; y < kMapSide; ++y) {
        const unsigned index = z * kMapSide + y;
        const int distance = std::abs(wrappedDelta(int(y), center));
        const unsigned coarse = noise(seed_, z, y, 16u);
        const unsigned medium = noise(seed_ ^ 0x68bc21ebu, z, y, 8u);
        const unsigned fine = noise(seed_ ^ 0x02e5be93u, z, y, 2u);
        int height;
        unsigned material;
        if (distance == 0) {
          height = 4 + int(fine / 128u);
          material = Lava;
        } else if (unsigned(distance) <= lane_width) {
          height = 7 + int(medium / 42u);
          material = Floor;
        } else if (unsigned(distance) <= lane_width + 2u) {
          height = 10 + int(medium / 30u);
          material = Bank;
        } else if (unsigned(distance) <= lane_width + 7u) {
          const int tier = distance - int(lane_width) - 2;
          height = 12 + tier * 3 + int(medium / 48u) + int(fine / 120u);
          height = (height / 4) * 4;
          material = tier < 3 ? Strata : Bank;
        } else if (unsigned(distance) <= lane_width + 17u) {
          const int tier = (distance - int(lane_width) - 7) / 2;
          height = 26 + tier * 4 + int(coarse / 42u) + int(medium / 90u);
          height = (height / 4) * 4;
          material = (tier & 1) ? Strata : Wall;
        } else if (unsigned(distance) <= lane_width + 31u) {
          height = 50 + int(coarse / 11u) + int(medium / 28u);
          height = (height / 8) * 8;
          material = coarse > 190u ? Dust : Wall;
        } else {
          height = 24 + int(coarse / 11u) + int(medium / 28u);
          height = (height / 8) * 8;
          material = coarse > 150u ? Dust : Wall;
        }

        const uint32_t crystal_key =
          mix(seed_ ^ (z / 7u) * 0x9e3779b9u ^ (y / 3u) * 0x85ebca6bu);
        if (unsigned(distance) >= lane_width + 8u &&
            unsigned(distance) <= lane_width + 18u && crystal_key % 37u == 0u) {
          height = std::min(112, height + 24 + int((crystal_key >> 8) & 15u));
          material = Glass;
        }
        const unsigned brightness = ((coarse ^ (medium >> 1) ^ (fine >> 2)) >> 7) & 1u;
        height_[index] = uint8_t(std::max(0, std::min(127, height)));
        storeMaterial(index, material | (brightness << 3));
      }
    }
  }

  void projectColumns(int eye, unsigned work_begin, unsigned work_end,
                      bool interleave) {
    for (unsigned work = work_begin; work < work_end; ++work) {
      const int x = int(interleave
        ? (work < unsigned(kWidth / 2)
             ? work * 2u
             : (work - unsigned(kWidth / 2)) * 2u + 1u)
        : work);
      const int ray_q8 = (x - kWidth / 2) * 256 / kFocal;
      const int ray_step_q8 = ray_q8 * int(kDepthStep);
      const unsigned camera_z_cell = camera_z_q8_ >> 8;
      uint32_t lateral_offset_q8 = uint32_t(ray_step_q8) & kMapMaskQ8;
      unsigned ceiling = unsigned(kHeight);
      for (unsigned depth = kDepthStep;
           depth <= kMaxDepth && ceiling != 0u; depth += kDepthStep) {
        const unsigned z = (camera_z_cell + depth) & (kMapSide - 1u);
        const unsigned y = ((uint32_t(frame_centerline_q8_[z]) +
                             lateral_offset_q8) & kMapMaskQ8) >> 8;
        const unsigned index = z * kMapSide + y;
        const int top = horizon_row_ - divideProjection(
          (int(height_[index]) - eye) * kFocal, depth);
        if (top < int(ceiling)) {
          const unsigned clipped_top = unsigned(std::max(0, top));
          if (clipped_top < ceiling) {
            unsigned material_code = loadMaterial(index);
            const unsigned material = material_code & 7u;
            if (material == Lava) {
              const unsigned pulse = (frame_ * 5u + z * 13u + y * 17u) >> 3;
              material_code = material | ((pulse & 1u) << 3);
            }
            const unsigned palette_code =
              1u + material_code * kFogLevels + fogLevel(depth);
            for (unsigned row = clipped_top; row < ceiling; ++row)
              image_[row * unsigned(kWidth) + unsigned(x)] = uint8_t(palette_code);
            ceiling = clipped_top;
          }
        }
        lateral_offset_q8 = (lateral_offset_q8 + uint32_t(ray_step_q8)) & kMapMaskQ8;
      }
    }
  }

  void paintSpan(int x, int y0, int y1, uint8_t color) {
    if (x < 0 || x >= kWidth) return;
    if (y0 > y1) std::swap(y0, y1);
    y0 = std::max(0, y0);
    y1 = std::min(kHeight - 1, y1);
    for (int y = y0; y <= y1; ++y)
      image_[unsigned(y) * unsigned(kWidth) + unsigned(x)] = color;
  }

  void drawRibAt(unsigned depth) {
    if (depth < 12u || depth > kMaxDepth) return;
    const int half_width = std::min(kWidth / 2, kFocal * 8 / int(depth));
    const int x0 = std::max(0, kWidth / 2 - half_width);
    const int x1 = std::min(kWidth - 1, kWidth / 2 + half_width);
    const unsigned fog = fogLevel(depth);
    const uint8_t color = uint8_t(1u + (15u * kFogLevels) + fog);
    for (int x = x0; x <= x1; ++x) {
      const int lateral = (x - kWidth / 2) * int(depth) / kFocal;
      const int distance = std::abs(lateral);
      if (distance > 8) continue;
      const int top_height = 30 + std::max(0, 8 - distance);
      const int bottom_height = top_height - 6;
      const int top_y = horizon_row_ - divideProjection(
        (top_height - camera_height_) * kFocal, depth);
      const int bottom_y = horizon_row_ - divideProjection(
        (bottom_height - camera_height_) * kFocal, depth);
      paintSpan(x, top_y, bottom_y, color);
      if (distance >= 6) {
        const int floor_y = horizon_row_ - divideProjection(
          (5 - camera_height_) * kFocal, depth);
        paintSpan(x, bottom_y + 1, floor_y, color);
      }
    }
  }

  void drawRibs() {
    static constexpr unsigned anchors[3] = {23u, 59u, 95u};
    unsigned depths[3]{};
    unsigned count = 0;
    for (unsigned anchor : anchors) {
      const uint32_t delta_q8 =
        (anchor * 256u - camera_z_q8_) & kMapMaskQ8;
      const unsigned depth = delta_q8 >> 8;
      if (depth >= 12u && depth <= 112u) depths[count++] = depth;
    }
    // Far ribs first; nearer route gates paint over them.
    for (unsigned i = 0; i < count; ++i)
      for (unsigned j = i + 1; j < count; ++j)
        if (depths[i] < depths[j]) std::swap(depths[i], depths[j]);
    for (unsigned i = 0; i < count; ++i) drawRibAt(depths[i]);
  }

  void project(int eye, ComputeExecutor* compute) {
    std::memset(image_, 0, kFrameBytes);
    buildFrameCenterline();
    if (compute) {
      struct Work { RiftVoxel* scene; int eye; } job{this, eye};
      compute->forRows(kWidth, [](void* context, unsigned begin, unsigned end) {
        auto& work = *static_cast<Work*>(context);
        work.scene->projectColumns(work.eye, begin, end, true);
      }, &job);
    } else {
      projectColumns(eye, 0, unsigned(kWidth), false);
    }
    drawRibs();
  }
};

} // namespace

Scene* makeRiftVoxel() { return new(std::nothrow) RiftVoxel; }

}} // namespace visions::population

