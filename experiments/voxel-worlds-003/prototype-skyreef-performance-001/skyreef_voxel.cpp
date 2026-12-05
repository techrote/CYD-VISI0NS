#include "skyreef_voxel.h"

#include "visions/population/common.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <new>

namespace visions { namespace population {

#if defined(VISIONS_SKYREEF_COUNT_WORK)
uint32_t skyreefProjectionSamples = 0;
#endif

namespace {

constexpr unsigned kMapSide = 128u;
constexpr unsigned kMapCells = kMapSide * kMapSide;
constexpr unsigned kHeightBytes = kMapCells;
constexpr unsigned kMaterialBytes = kMapCells / 2u;
constexpr unsigned kImageBytes = unsigned(kWidth) * unsigned(kHeight);
constexpr unsigned kSceneBytes = kHeightBytes + kMaterialBytes + kImageBytes;
constexpr int kHorizonDefault = 72;
constexpr int kFocal = 176;
constexpr unsigned kIslandBaseHeight = 30u;
constexpr unsigned kCloudDeckHeight = 18u;
constexpr unsigned kMaxDepth = 88u;
constexpr unsigned kDepthStep = 2u;
constexpr unsigned kSamplesPerColumn = kMaxDepth / kDepthStep;
constexpr unsigned kMaxProjectionSamples = unsigned(kWidth) * kSamplesPerColumn;
constexpr uint32_t kMapMaskQ8 = 0x7fffu;
constexpr uint32_t kDefaultSeed = 0x534b5952u; // "SKYR"

static_assert(kSceneBytes == 101376u, "Skyreef arena budget changed");
static_assert(kSamplesPerColumn == 44u, "Skyreef projection bound changed");
static_assert(kMaxProjectionSamples == 14080u, "Skyreef work bound changed");
static_assert((128 - 18) * kFocal < 65536, "Skyreef reciprocal numerator bound changed");

constexpr std::array<uint16_t, kMaxDepth + 1u> makeDepthReciprocals() {
  std::array<uint16_t, kMaxDepth + 1u> values{};
  for (unsigned depth = 2; depth <= kMaxDepth; depth += kDepthStep)
    values[depth] = uint16_t(65536u / depth);
  return values;
}
constexpr auto kDepthReciprocal = makeDepthReciprocals();

inline int divideByDepth(int numerator, unsigned depth) {
  const bool negative = numerator < 0;
  const unsigned magnitude = unsigned(negative ? -numerator : numerator);
  unsigned quotient = (magnitude * kDepthReciprocal[depth]) >> 16;
  if ((quotient + 1u) * depth <= magnitude) ++quotient;
  return negative ? -int(quotient) : int(quotient);
}

struct Island {
  int16_t y;
  int8_t side;
  uint8_t radius_x;
  uint8_t radius_y;
  uint8_t lift;
  uint8_t theme;
};

constexpr Island kIslands[] = {
  {  8, -1, 10, 8, 25, 0}, { 21,  1, 11, 9, 27, 1},
  { 36,  1, 12, 9, 30, 2}, { 51, -1, 10,10, 24, 3},
  { 67, -1, 12, 9, 28, 0}, { 82,  1, 13,10, 32, 1},
  { 98,  1, 10, 9, 24, 2}, {114, -1, 12,10, 30, 3}
};

inline int wrappedDelta(int a, int b) {
  int delta = (a - b) & 127;
  if (delta > 63) delta -= 128;
  return delta;
}

inline uint32_t cellNoise(uint32_t seed, unsigned x, unsigned y) {
  return mix(seed ^ (x * 0x9e3779b9u) ^ (y * 0x85ebca6bu));
}

inline int effectiveHorizon(int16_t row) {
  return row < 0 ? kHorizonDefault : std::max(32, std::min(144, int(row)));
}

// A very shallow sinusoidal route gives the camera a legible, continuous
// forward path through alternating island gaps. Coordinates are Q8 cells.
inline int centerlineQ8(uint32_t y_q8) {
  const uint32_t phase = y_q8 * 2u;
  return 64 * 256 + sine(phase) * (3 * 256) / 32768;
}

inline int yawForSlope(int slope_q8) {
  // atan(slope/256) in 16-bit turns, sampled at 1/8-cell intervals.
  static constexpr int16_t kAtanTurns[9] = {
    -4836, -3674, -2554, -1280, 0, 1280, 2554, 3674, 4836
  };
  const int clamped = std::max(-128, std::min(128, slope_q8));
  const unsigned offset = unsigned(clamped + 128);
  const unsigned index = std::min(7u, offset / 32u);
  const unsigned fraction = offset - index * 32u;
  return kAtanTurns[index] +
    (int(kAtanTurns[index + 1u]) - kAtanTurns[index]) * int(fraction) / 32;
}

constexpr SceneInfo kSkyreefInfo = {
  "skyreef", "CLOUDREEF RUN", "Voxel flight",
  "Low forward flight between sculpted floating mesas above a luminous cloud sea.",
  "FLIGHT SPEED", "EYE HEIGHT",
  {"OPAL ARCHIPELAGO", "TEAL CLOUDSEA", "NIGHTGLASS REACH"},
  kSceneBytes, kDefaultSeed
};

class SkyreefVoxel final : public Scene {
 public:
  const SceneInfo& info() const override { return kSkyreefInfo; }
  bool supportsParallelUpdate() const override { return true; }

  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    height_ = arena.array<uint8_t>(kHeightBytes);
    material_ = arena.array<uint8_t>(kMaterialBytes);
    image_ = arena.array<uint8_t>(kImageBytes);
    if (!height_ || !material_ || !image_ || arena.used() != kSceneBytes) return false;

    seed_ = seed ? seed : kDefaultSeed;
    preset_ = preset % kPresetCount;
    frame_ = 0;
    camera_y_q8_ = 0;
    camera_x_q8_ = centerlineQ8(camera_y_q8_);
    camera_eye_ = 54;
    horizon_override_ = -1;
    horizon_ = kHorizonDefault;
    buildWorld();
    buildSkyRows();
    project(camera_eye_, nullptr);
    return !arena.failed();
  }

  void update(const FrameContext& frame) override {
    horizon_override_ = frame.horizon_row;
    horizon_ = effectiveHorizon(frame.horizon_row);
    const unsigned speed = unsigned(unit(frame.params.x) * 255.0f + 0.5f);
    camera_y_q8_ = (camera_y_q8_ + 48u + speed * 72u / 255u) & kMapMaskQ8;
    camera_x_q8_ = uint32_t(centerlineQ8(camera_y_q8_)) & kMapMaskQ8;
    camera_eye_ = 48 + int(unit(frame.params.y) * 12.0f + 0.5f);
    const int x_before = centerlineQ8((camera_y_q8_ - 256u) & kMapMaskQ8);
    const int x_after = centerlineQ8((camera_y_q8_ + 256u) & kMapMaskQ8);
    const int slope_q8 = (x_after - x_before) / 2;
    angle_ = uint32_t(16384 - yawForSlope(slope_q8));
    ++frame_;
    buildSkyRows();
    project(camera_eye_, frame.compute);
  }

  void setHorizonRow(int16_t row, const Parameters& parameters) override {
    horizon_override_ = row;
    horizon_ = effectiveHorizon(row);
    camera_eye_ = 48 + int(unit(parameters.y) * 12.0f + 0.5f);
    buildSkyRows();
    project(camera_eye_, nullptr);
  }

  void renderSpan(int x, int y, int count, uint16_t* dst,
                  const RenderContext& render) const override {
    const uint8_t* source = image_ + unsigned(y) * unsigned(kWidth) + unsigned(x);
    const int dy = y - sun_y_;
    const bool sun_row = std::abs(dy) <= 30;
    for (int i = 0; i < count; ++i) {
      const unsigned code = source[i];
      if (code) {
        dst[i] = render.palette[code];
        continue;
      }
      unsigned sky = sky_row_[y];
      if (sun_row) {
        const int dx = x + i - sun_x_;
        const int radius2 = dx * dx + dy * dy;
        if (radius2 < 36) sky = sun_core_;
        else if (radius2 < 196) sky = sun_rim_;
        else if (radius2 < 900)
          sky = sun_glow_ + unsigned(900 - radius2) / 80u;
      }
      dst[i] = render.palette[sky];
    }
  }

  uint64_t stateHash() const override {
    uint64_t hash = hashBytes(height_, kHeightBytes);
    hash = hashBytes(material_, kMaterialBytes, hash);
    hash = hashBytes(image_, kImageBytes, hash);
    hash = hashWord(hash, seed_);
    hash = hashWord(hash, frame_);
    hash = hashWord(hash, camera_y_q8_);
    hash = hashWord(hash, camera_x_q8_);
    hash = hashWord(hash, uint32_t(angle_));
    hash = hashWord(hash, uint32_t(camera_eye_));
    hash = hashWord(hash, uint32_t(horizon_override_));
    return hash;
  }

 private:
  uint8_t* height_ = nullptr;
  uint8_t* material_ = nullptr;
  uint8_t* image_ = nullptr;
  std::array<uint8_t, kHeight> sky_row_{};
  uint32_t seed_ = kDefaultSeed;
  uint32_t frame_ = 0;
  uint32_t camera_y_q8_ = 0;
  uint32_t camera_x_q8_ = 0;
  uint32_t angle_ = 16384u;
  int camera_eye_ = 54;
  int horizon_ = kHorizonDefault;
  int horizon_override_ = -1;
  int sun_x_ = 258;
  int sun_y_ = kHorizonDefault - 7;
  unsigned sun_core_ = 214u;
  unsigned sun_rim_ = 177u;
  unsigned sun_glow_ = 100u;
  unsigned preset_ = 0;
#if defined(VISIONS_SKYREEF_COUNT_WORK)
  uint8_t work_count_[kWidth]{};
#endif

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
    std::memset(material_, 0, kMaterialBytes);
    for (unsigned y = 0; y < kMapSide; ++y) {
      for (unsigned x = 0; x < kMapSide; ++x) {
        const unsigned index = y * kMapSide + x;
        const uint32_t noise = cellNoise(seed_, x, y);
        const uint32_t cloudNoise = cellNoise(seed_, x / 8u, y / 7u);
        int height = 17 + int((cloudNoise >> 29) & 3u);
        unsigned code = 1u | (((cloudNoise >> 24) & 1u) << 3); // coarse cloud deck
        for (const Island& island : kIslands) {
          const int center_x = ((centerlineQ8(unsigned(island.y) * 256u) >> 8) +
                                int(island.side) * 22) & 127;
          const int dx = std::abs(wrappedDelta(int(x), center_x));
          const int dy = std::abs(wrappedDelta(int(y), int(island.y)));
          const int radius_adjust = preset_ == 1u ? 1 : preset_ == 2u ? -1 : 0;
          const int rx = int(island.radius_x) + radius_adjust;
          const int ry = int(island.radius_y) + (preset_ == 1u ? 1 : 0);
          const int a = dx * ry, b = dy * rx;
          const int norm = std::max(a, b) + std::min(a, b) / 2;
          const int radius = rx * ry;
          if (norm >= radius) continue;

          const int edge_q8 = (radius - norm) * 256 / radius;
          const int lift_adjust = preset_ == 1u ? -3 : preset_ == 2u ? 2 : 0;
          const int lift = std::max(20, int(island.lift) + lift_adjust);
          const int plateau_q8 = std::min(256, edge_q8 * 3);
          int top = 42 + lift * plateau_q8 / 256;
          top += int((noise >> 12) & 3u) - 1;
          top = (top / 3) * 3; // broad, chunky voxel terraces
          unsigned material;
          const unsigned theme = (unsigned(island.theme) + preset_) & 3u;
          if (edge_q8 < 48) material = 2u;       // dark basalt lip
          else if (edge_q8 < 128) material = theme == 1u ? 4u : 3u;
          else if (edge_q8 < 214) material = theme == 3u ? 5u : 4u;
          else material = theme == 2u ? 6u : 5u;
          if (edge_q8 > 205 && (noise % 127u) == 0u) {
            top = std::min(86, top + 5 + int((noise >> 8) & 3u));
            material = 6u; // sparse bright shards, embedded in the world map
          }
          height = top;
          code = material | (((noise >> 23) & 1u) << 3);
        }
        height_[index] = uint8_t(std::max(0, std::min(127, height)));
        storeMaterial(index, code);
      }
    }
  }

  void buildSkyRows() {
    const unsigned top = preset_ == 2u ? 9u : preset_ == 1u ? 12u : 8u;
    const unsigned horizon = preset_ == 2u ? 58u : preset_ == 1u ? 62u : 66u;
    const unsigned lower = preset_ == 2u ? 94u : preset_ == 1u ? 91u : 96u;
    for (int y = 0; y < kHeight; ++y) {
      unsigned code;
      if (y < horizon_) {
        code = top + unsigned(y) * (horizon - top) / unsigned(std::max(1, horizon_));
      } else {
        code = horizon + std::min(28u, unsigned(y - horizon_) / 3u);
        code = std::min(code, lower);
      }
      sky_row_[unsigned(y)] = uint8_t(code);
    }
    sun_x_ = preset_ == 1u ? 251 : preset_ == 2u ? 266 : 258;
    sun_y_ = std::max(6, horizon_ - 7);
    sun_core_ = preset_ == 1u ? 206u : preset_ == 2u ? 221u : 214u;
    sun_rim_ = preset_ == 1u ? 178u : preset_ == 2u ? 187u : 177u;
    sun_glow_ = preset_ == 1u ? 116u : preset_ == 2u ? 112u : 100u;
  }

  void projectColumns(int eye, unsigned begin, unsigned end) {
    const int dir_x = sine(angle_ + 16384u);
    const int dir_y = sine(angle_);
    for (unsigned x = begin; x < end; ++x) {
      const int lateral_q8 = (int(x) - kWidth / 2) * 256 / kFocal;
      const int ray_x = dir_x - dir_y * lateral_q8 / 256;
      const int ray_y = dir_y + dir_x * lateral_q8 / 256;
      int sample_x = int(camera_x_q8_) + ray_x * int(kDepthStep * 256u) / 32768;
      int sample_y = int(camera_y_q8_) + ray_y * int(kDepthStep * 256u) / 32768;
      unsigned ceiling = unsigned(kHeight);
#if defined(VISIONS_SKYREEF_COUNT_WORK)
      uint8_t visits = 0;
#endif
      for (unsigned depth = kDepthStep; depth <= kMaxDepth && ceiling; depth += kDepthStep) {
#if defined(VISIONS_SKYREEF_COUNT_WORK)
        ++visits;
#endif
        const unsigned wx = (unsigned(sample_x >> 8)) & (kMapSide - 1u);
        const unsigned wy = (unsigned(sample_y >> 8)) & (kMapSide - 1u);
        const unsigned index = wy * kMapSide + wx;
        const int height = height_[index];
        const int top = horizon_ - divideByDepth((height - eye) * kFocal, depth);
        if (top < int(ceiling)) {
          const unsigned clipped_top = unsigned(std::max(0, top));
          if (clipped_top < ceiling) {
            const unsigned packed = loadMaterial(index);
            const unsigned material = packed & 7u;
            const int base = material == 1u ? 94
              : material == 2u ? 78
              : material == 3u ? (preset_ == 2u ? 112 : 104)
              : material == 4u ? (preset_ == 1u ? 137 : 128)
              : material == 5u ? (preset_ == 1u ? 164 : 171)
              : material == 6u ? 203 : 72;
            const int fog = int(depth > 8u ? std::min(5u, (depth - 8u) / 16u) : 0u);
            const int variant = (packed & 8u) ? 4 : -3;
            int color = base + variant - fog * 4;
            unsigned body_end = ceiling;
            unsigned shadow_end = ceiling;
            unsigned cloud_begin = ceiling;
            if (material >= 2u) {
              const int underside_y = horizon_ - divideByDepth(
                (int(kIslandBaseHeight) - eye) * kFocal, depth);
              const int cloud_y = horizon_ - divideByDepth(
                (int(kCloudDeckHeight) - eye) * kFocal, depth);
              const unsigned underside = unsigned(std::max(0, std::min(kHeight, underside_y)));
              const unsigned cloud_top = unsigned(std::max(0, std::min(kHeight, cloud_y)));
              body_end = std::max(clipped_top, std::min(ceiling, underside));
              shadow_end = std::min(ceiling, std::min(cloud_top, body_end + 8u));
              cloud_begin = std::max(shadow_end, cloud_top);
            }
            for (unsigned row = clipped_top; row < body_end; ++row) {
              const int band = material == 1u
                ? (int(row / 5u) + int(wx / 4u) + int(wy / 4u)) & 15
                : (int(row) + int(wx * 3u) + int(wy * 5u)) & 31;
              const int strata = material == 1u
                ? (band < 2 ? -3 : band > 13 ? 2 : 0)
                : (band < 3 ? -8 : band > 27 ? 3 : 0);
              const int edge = int(row) == top ? 12 : 0;
              const int code = std::max(1, std::min(255, color + strata + edge));
              image_[row * unsigned(kWidth) + x] = uint8_t(code);
            }
            if (material >= 2u) {
              const uint8_t shadow_code = uint8_t(22 + fog * 2);
              for (unsigned row = body_end; row < shadow_end; ++row)
                image_[row * unsigned(kWidth) + x] = shadow_code;
              // The untouched rows [shadow_end, cloud_top) reveal the
              // atmosphere through a bounded gap under the floating mesa.
              const uint8_t cloud_code = uint8_t(std::max(1, 91 + variant - fog * 3));
              for (unsigned row = cloud_begin; row < ceiling; ++row)
                image_[row * unsigned(kWidth) + x] = cloud_code;
            }
            ceiling = clipped_top;
          }
        }
        sample_x += ray_x * int(kDepthStep * 256u) / 32768;
        sample_y += ray_y * int(kDepthStep * 256u) / 32768;
      }
#if defined(VISIONS_SKYREEF_COUNT_WORK)
      work_count_[x] = visits;
#endif
    }
  }

  void project(int eye, ComputeExecutor* compute) {
    std::memset(image_, 0, kImageBytes);
#if defined(VISIONS_SKYREEF_COUNT_WORK)
    skyreefProjectionSamples = 0;
#endif
    if (!compute) {
      projectColumns(eye, 0, unsigned(kWidth));
    } else {
      struct ProjectionJob { SkyreefVoxel* scene; int eye; } job{this, eye};
      compute->forRows(unsigned(kWidth), [](void* context, unsigned begin, unsigned end) {
        auto& work = *static_cast<ProjectionJob*>(context);
        work.scene->projectColumns(work.eye, begin, end);
      }, &job);
    }
#if defined(VISIONS_SKYREEF_COUNT_WORK)
    for (unsigned x = 0; x < unsigned(kWidth); ++x)
      skyreefProjectionSamples += work_count_[x];
#endif
  }
};

} // namespace

Scene* makeSkyreefVoxel() { return new(std::nothrow) SkyreefVoxel; }

}} // namespace visions::population
