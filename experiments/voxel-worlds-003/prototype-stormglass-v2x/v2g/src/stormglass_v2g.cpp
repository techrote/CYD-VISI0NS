#include "visions/population/common.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <new>

namespace visions { namespace population {
#if defined(VISIONS_STORMGLASS_V2G_HOST_METRICS)
uint32_t stormglassV2gProjectionSamples = 0u;
#endif
namespace {

constexpr unsigned kMapSide = 128u;
constexpr unsigned kMapCells = kMapSide * kMapSide;
constexpr unsigned kHeightBytes = kMapCells;
constexpr unsigned kMaterialBytes = kMapCells / 2u;
constexpr unsigned kImageBytes = unsigned(kWidth) * unsigned(kHeight);
constexpr unsigned kArenaBytes = kHeightBytes + kMaterialBytes + kImageBytes;
constexpr unsigned kMaxDepth = 192u;
constexpr unsigned kDepthStep = 4u;
constexpr unsigned kSamplesPerColumn = kMaxDepth / kDepthStep;
constexpr unsigned kMaxProjectionSamples = unsigned(kWidth) * kSamplesPerColumn;
constexpr unsigned kWorldMaskQ8 = 0x7fffu;
constexpr int kFocal = 188;
constexpr int kDefaultHorizon = 82;
constexpr uint32_t kDefaultSeed = 0x53564747u; // SVGG
// The route tracks the active spiral field outside the eyewall. Looking inward
// keeps the calm eye and beacon ahead without flying through the wall itself.
constexpr unsigned kOrbitRadiusQ8 = 44u * 256u;

static_assert(kArenaBytes == 101376u, "Stormglass v2g arena budget changed");
static_assert(kSamplesPerColumn == 48u, "Stormglass v2g projection bound changed");
static_assert(kMaxProjectionSamples == 15360u, "Stormglass v2g sample bound changed");
static_assert((128u - 8u) * unsigned(kFocal) < 65536u,
              "Stormglass v2g reciprocal projection bound changed");

constexpr std::array<uint16_t, kMaxDepth + 1u> makeDepthReciprocals() {
  std::array<uint16_t, kMaxDepth + 1u> values{};
  for (unsigned depth = kDepthStep; depth <= kMaxDepth; depth += kDepthStep)
    values[depth] = uint16_t(65536u / depth);
  return values;
}
constexpr auto kDepthReciprocal = makeDepthReciprocals();

// atan(minor / major), in phase units for the first octant. The table is
// deliberately small; linear interpolation is enough for a baked voxel map.
constexpr uint16_t kAtanOctant[17] = {
  0, 651, 1297, 1933, 2555, 3159, 3741, 4300, 4835,
  5343, 5824, 6277, 6710, 7114, 7494, 7852, 8192
};

enum Material : unsigned {
  DeepWater = 0u, StormWater = 1u, RainBand = 2u, FoamCrest = 3u,
  EyeWater = 4u, EyeWall = 5u, BeaconShelf = 6u, EyeBeacon = 7u
};

struct CloudRibbon {
  std::array<uint8_t, kWidth> top{};
  std::array<uint8_t, kWidth> bottom{};
  std::array<uint8_t, kWidth> color{};
};

inline int divideByDepth(int numerator, unsigned depth) {
  const bool negative = numerator < 0;
  const unsigned magnitude = unsigned(negative ? -numerator : numerator);
  unsigned quotient = (magnitude * kDepthReciprocal[depth]) >> 16;
  while ((quotient + 1u) * depth <= magnitude) ++quotient;
  while (quotient * depth > magnitude) --quotient;
  return negative ? -int(quotient) : int(quotient);
}

inline int divideByScaledDepth(int numerator, unsigned depth) {
  const int quotient = divideByDepth(numerator, depth);
  return quotient < 0 ? -((-quotient) >> 1) : quotient >> 1;
}

inline int wrappedDelta(int coordinate, int center) {
  int delta = (coordinate - center) & 127;
  if (delta > 63) delta -= 128;
  return delta;
}

inline unsigned integerSqrt(unsigned value) {
  unsigned result = 0u;
  unsigned bit = 1u << 14;
  while (bit > value) bit >>= 2;
  while (bit) {
    if (value >= result + bit) {
      value -= result + bit;
      result = (result >> 1) + bit;
    } else {
      result >>= 1;
    }
    bit >>= 2;
  }
  return result;
}

inline unsigned atanRatio(unsigned minor, unsigned major) {
  if (!major) return 0u;
  const unsigned index = std::min(16u, (minor * 16u + major / 2u) / major);
  return kAtanOctant[index];
}

// Phase convention matches sine(phase) for x and sine(phase + quarter turn) for y.
inline uint32_t angleFromNorth(int dx, int dy) {
  const unsigned ax = unsigned(dx < 0 ? -dx : dx);
  const unsigned ay = unsigned(dy < 0 ? -dy : dy);
  unsigned angle;
  if (ax <= ay) angle = atanRatio(ax, ay);
  else angle = 16384u - atanRatio(ay, ax);
  if (dx >= 0) {
    if (dy < 0) angle = 32768u - angle;
  } else {
    if (dy < 0) angle = 32768u + angle;
    else angle = 65536u - angle;
  }
  return angle & 0xffffu;
}

inline uint32_t cellNoise(uint32_t seed, unsigned x, unsigned y) {
  return mix(seed ^ (x * 0x9e3779b9u) ^ (y * 0x85ebca6bu));
}

inline int effectiveHorizon(int16_t row) {
  return row < 0 ? kDefaultHorizon : std::max(32, std::min(144, int(row)));
}

constexpr SceneInfo kStormglassV2gInfo = {
  "stormglass-v2g", "EYEWALL RUN", "Voxel hurricane ocean",
  "A low probe orbit through spiral rain bands toward a lighthouse in the calm eye.",
  "ORBIT PACE", "FLIGHT HEIGHT",
  {"EYE OF GLASS", "ELECTRIC GALE", "COPPER VORTEX"},
  kArenaBytes, kDefaultSeed
};

class StormglassV2g final : public Scene {
 public:
  const SceneInfo& info() const override { return kStormglassV2gInfo; }
  bool supportsParallelUpdate() const override { return true; }
#if defined(VISIONS_STORMGLASS_V2G_HOST_METRICS)
  int hostCameraEye() const { return camera_eye_; }
  uint32_t hostOrbitPhase() const { return orbit_phase_; }
#endif

  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    height_ = arena.array<uint8_t>(kHeightBytes);
    material_ = arena.array<uint8_t>(kMaterialBytes);
    image_ = arena.array<uint8_t>(kImageBytes);
    if (!height_ || !material_ || !image_ || arena.used() != kArenaBytes) return false;
    seed_ = seed ? seed : kDefaultSeed;
    preset_ = preset % kPresetCount;
    frame_ = 0u;
    orbit_phase_ = seed_ & 0xffffu;
    camera_eye_ = 25;
    horizon_ = kDefaultHorizon;
    horizon_override_ = -1;
    updateCamera();
    buildWorld();
    smoothHeightMap();
    buildSky();
    buildClouds();
    project(nullptr);
    return !arena.failed();
  }

  void update(const FrameContext& frame) override {
    horizon_override_ = frame.horizon_row;
    const int next_horizon = effectiveHorizon(frame.horizon_row);
    if (next_horizon != horizon_) {
      horizon_ = next_horizon;
      buildSky();
    }
    const unsigned pace = unsigned(unit(frame.params.x) * 255.0f + 0.5f);
    orbit_phase_ += 72u + pace * 74u / 255u;
    camera_eye_ = 22 + int(unit(frame.params.y) * 6.0f + 0.5f);
    ++frame_;
    updateCamera();
    buildClouds();
    project(frame.compute);
  }

  void setHorizonRow(int16_t row, const Parameters& parameters) override {
    horizon_override_ = row;
    const int next_horizon = effectiveHorizon(row);
    if (next_horizon != horizon_) {
      horizon_ = next_horizon;
      buildSky();
    }
    camera_eye_ = 22 + int(unit(parameters.y) * 6.0f + 0.5f);
    buildClouds();
    project(nullptr);
  }

  void renderSpan(int x, int y, int count, uint16_t* dst,
                  const RenderContext& render) const override {
    const uint8_t* source = image_ + unsigned(y) * unsigned(kWidth) + unsigned(x);
    const unsigned row = unsigned(y);
    for (int i = 0; i < count; ++i) {
      const unsigned code = source[i];
      if (code) {
        if (preset_ == 2u && code >= 126u) dst[i] = copperColor(code);
        else dst[i] = render.palette[std::min(255u, code + (preset_ == 1u ? 5u : 0u))];
        continue;
      }

      const unsigned px = unsigned(x + i);
      unsigned sky = sky_code_[row];
      const unsigned edge_distance = unsigned(std::abs(int(px) - kWidth / 2));
      if (row >= unsigned(std::max(0, horizon_ - 35)) && row < unsigned(horizon_)) {
        const unsigned vertical = unsigned(horizon_) - row;
        const unsigned glow = edge_distance / 7u + vertical / 3u;
        if (glow < 28u) sky += 28u - glow;
      }

      bool cloud = false;
      for (unsigned ribbon = 0; ribbon < kCloudCount; ++ribbon) {
        const unsigned top = cloud_[ribbon].top[px];
        const unsigned bottom = cloud_[ribbon].bottom[px];
        if (row >= top && row <= bottom) {
          const unsigned edge = std::min(row - top, bottom - row);
          const unsigned core = ((px * (ribbon ? 7u : 11u) + row * 3u +
                                  (frame_ >> (ribbon ? 1u : 2u))) & 31u);
          sky = unsigned(cloud_[ribbon].color[px]) + (edge < 2u ? 10u : 0u) +
                (core < 4u ? 12u : core > 27u ? 4u : 0u);
          cloud = true;
          break;
        }
      }
      if (preset_ == 2u && cloud) dst[i] = copperColor(std::min(255u, sky));
      else dst[i] = render.palette[std::min(255u, sky + (preset_ == 1u ? 4u : 0u))];
    }
  }

  uint64_t stateHash() const override {
    uint64_t hash = hashBytes(height_, kHeightBytes);
    hash = hashBytes(material_, kMaterialBytes, hash);
    hash = hashBytes(image_, kImageBytes, hash);
    hash = hashWord(hash, seed_);
    hash = hashWord(hash, preset_);
    hash = hashWord(hash, frame_);
    hash = hashWord(hash, orbit_phase_);
    hash = hashWord(hash, camera_x_q8_);
    hash = hashWord(hash, camera_y_q8_);
    hash = hashWord(hash, uint32_t(camera_eye_));
    hash = hashWord(hash, uint32_t(horizon_override_));
    return hashWord(hash, yaw_);
  }

 private:
  static constexpr unsigned kCloudCount = 2u;
  uint8_t* height_ = nullptr;
  uint8_t* material_ = nullptr;
  uint8_t* image_ = nullptr;
  std::array<uint8_t, kHeight> sky_code_{};
  std::array<CloudRibbon, kCloudCount> cloud_{};
  uint32_t seed_ = kDefaultSeed;
  uint32_t frame_ = 0u;
  uint32_t orbit_phase_ = 0u;
  uint32_t camera_x_q8_ = 0u;
  uint32_t camera_y_q8_ = 0u;
  uint32_t yaw_ = 0u;
  unsigned preset_ = 0u;
  int camera_eye_ = 25;
  int horizon_ = kDefaultHorizon;
  int horizon_override_ = -1;

  void storeMaterial(unsigned index, unsigned code) {
    uint8_t& packed = material_[index >> 1];
    if (index & 1u) packed = uint8_t((packed & 0x0fu) | ((code & 0x0fu) << 4));
    else packed = uint8_t((packed & 0xf0u) | (code & 0x0fu));
  }

  unsigned loadMaterial(unsigned index) const {
    return (material_[index >> 1] >> ((index & 1u) * 4u)) & 0x0fu;
  }

  static uint16_t copperColor(unsigned code) {
    const unsigned level = std::min(255u, code);
    return rgb565(42u + level * 213u / 255u,
                  8u + level * 112u / 255u,
                  4u + level * 52u / 255u);
  }

  void updateCamera() {
    const int radial_breathe = sine(orbit_phase_ * 2u + seed_) * (2 * 256) / 32768;
    const int radius_q8 = int(kOrbitRadiusQ8) + radial_breathe;
    camera_x_q8_ = uint32_t(64 * 256 + sine(orbit_phase_) * radius_q8 / 32768) & kWorldMaskQ8;
    camera_y_q8_ = uint32_t(64 * 256 + sine(orbit_phase_ + 16384u) * radius_q8 / 32768) & kWorldMaskQ8;
    // Keep the eye beacon just inside the center third while yawing along the
    // orbit enough for the eyewall and spiral bands to sweep across the view.
    yaw_ = orbit_phase_ + 32768u - 5000u + sine(orbit_phase_ * 3u + 1700u) / 20;
  }

  void buildWorld() {
    std::memset(material_, 0, kMaterialBytes);
    const int twist = preset_ == 1u ? 2300 : preset_ == 2u ? 1850 : 2100;
    const unsigned arm_count = preset_ == 1u ? 3u : preset_ == 2u ? 2u : 1u;
    for (unsigned y = 0; y < kMapSide; ++y) {
      for (unsigned x = 0; x < kMapSide; ++x) {
        const int dx = wrappedDelta(int(x), 64);
        const int dy = wrappedDelta(int(y), 64);
        const unsigned radius = integerSqrt(unsigned(dx * dx + dy * dy));
        const uint32_t angle = angleFromNorth(dx, dy);
        const unsigned index = y * kMapSide + x;
        const uint32_t noise = cellNoise(seed_ ^ (preset_ * 0x27d4eb2du), x, y);
        const unsigned ripple_phase = x * 811u + y * 503u + (seed_ & 0xffffu);
        const int ripple = sine(ripple_phase) / 30000 +
                           sine(ripple_phase * 2u + 391u) / 50000;
        int h = 15 + ripple;
        unsigned mat = StormWater;

        if (radius < 13u) {
          h = 13 + ripple / 2;
          mat = EyeWater;
        } else if (radius < 24u) {
          const int ring = int(24u - radius);
          const int angular = sine(angle + seed_) / 7500;
          h = 28 + ring / 3 + angular + int((noise >> 28) & 1u);
          mat = EyeWall;
          if (h > 21 && ((noise >> 23) & 15u) == 0u) mat = FoamCrest;
        } else if (radius < 58u) {
          int strongest = 0;
          for (unsigned arm = 0; arm < arm_count; ++arm) {
            const uint32_t phase = angle + uint32_t(radius * unsigned(twist)) +
                                   arm * (65536u / arm_count) + (seed_ >> 8);
            const int wave_value = sine(phase);
            if (wave_value > strongest) strongest = wave_value;
          }
          const int threshold = preset_ == 1u ? 11500 : 10000;
          if (strongest > threshold) {
            const int lift = (strongest - threshold) * 10 / (32768 - threshold);
            h += lift;
            mat = RainBand;
            if (strongest > 30000 && ((noise >> 21) & 15u) < 2u) mat = FoamCrest;
          }
        }

        // The calm eye has a small stepped island and a narrow, high lighthouse.
        if (radius < 6u) {
          h = std::max(h, 23 + int((6u - radius) / 2u));
          mat = BeaconShelf;
        }
        if (std::abs(dx) <= 2 && std::abs(dy) <= 2) {
          h = 48 + ((dx == 0 && dy == 0) ? 12 : 0) + int((noise >> 29) & 1u);
          mat = EyeBeacon;
        }

        height_[index] = uint8_t(std::max(2, std::min(63, h)));
        storeMaterial(index, mat);
      }
    }
  }

  // Bake a separable 1-2-1 height blur into the ocean/eyewall once. This softens
  // hard screen-space pillars without adding work to any animation frame; the
  // lighthouse and island keep their authored voxel edges.
  void smoothHeightMap() {
    std::array<uint8_t, kMapSide> first_row{};
    std::array<uint8_t, kMapSide> previous_row{};
    for (unsigned y = 0; y < kMapSide; ++y) {
      const unsigned row = y * kMapSide;
      const int original_first = height_[row];
      const unsigned last_index = row + kMapSide - 1u;
      unsigned previous_material = loadMaterial(last_index);
      int previous_height = height_[last_index];
      for (unsigned x = 0; x < kMapSide; ++x) {
        const unsigned index = row + x;
        const int center_height = height_[index];
        const unsigned center_material = loadMaterial(index);
        const unsigned next_index = x + 1u == kMapSide ? row : index + 1u;
        const int next_height = x + 1u == kMapSide ? original_first : height_[next_index];
        const unsigned next_material = loadMaterial(next_index);
        if (center_material <= EyeWall) {
          const int left = previous_material <= EyeWall ? previous_height : center_height;
          const int right = next_material <= EyeWall ? next_height : center_height;
          height_[index] = uint8_t((left + 2 * center_height + right + 2) >> 2);
        }
        previous_height = center_height;
        previous_material = center_material;
      }
    }

    // Preserve row 127 as the wrap neighbor before the vertical pass mutates it.
    for (unsigned x = 0; x < kMapSide; ++x) {
      first_row[x] = height_[x];
      previous_row[x] = height_[(kMapSide - 1u) * kMapSide + x];
    }
    for (unsigned y = 0; y < kMapSide; ++y) {
      const unsigned row = y * kMapSide;
      for (unsigned x = 0; x < kMapSide; ++x) {
        const unsigned index = row + x;
        const int center_height = height_[index];
        const unsigned center_material = loadMaterial(index);
        const unsigned next_index = y + 1u == kMapSide ? x : index + kMapSide;
        const int next_height = y + 1u == kMapSide ? first_row[x] : height_[next_index];
        const unsigned next_material = loadMaterial(next_index);
        if (center_material <= EyeWall) {
          const unsigned above_index = y ? index - kMapSide
                                         : (kMapSide - 1u) * kMapSide + x;
          const int above = loadMaterial(above_index) <= EyeWall ? previous_row[x] : center_height;
          const int below = next_material <= EyeWall ? next_height : center_height;
          height_[index] = uint8_t((above + 2 * center_height + below + 2) >> 2);
        }
        previous_row[x] = uint8_t(center_height);
      }
    }
  }

  void buildSky() {
    for (unsigned y = 0; y < unsigned(kHeight); ++y) {
      const unsigned rise = y * 39u / unsigned(std::max(1, horizon_));
      sky_code_[y] = uint8_t(std::min(61u, 3u + rise));
    }
  }

  void buildClouds() {
    for (unsigned x = 0; x < unsigned(kWidth); ++x) {
      const uint32_t px = x * 127u;
      const int curl_a = sine(px + frame_ * 79u + seed_) / 3900 +
                         sine(px * 2u + frame_ * 41u + 3700u) / 7200;
      const int curl_b = sine(px * 3u - frame_ * 57u + (seed_ >> 5)) / 5200 +
                         sine(px + frame_ * 31u + 9900u) / 8800;
      const int eye_dx = int(x) - kWidth / 2;
      const int eye_bowl = eye_dx * eye_dx / 650;
      const int center_a = horizon_ - 23 + curl_a + eye_bowl / 2;
      const int center_b = horizon_ - 46 + curl_b - eye_bowl / 2;
      const int half_a = 8 + int((cellNoise(seed_, x / 9u, frame_ / 5u) >> 30) & 1u);
      const int half_b = 5 + int((cellNoise(seed_ ^ 0x9e3779b9u, x / 7u, frame_ / 4u) >> 30) & 1u);
      cloud_[0].top[x] = uint8_t(std::max(0, center_a - half_a));
      cloud_[0].bottom[x] = uint8_t(std::max(0, std::min(horizon_ - 1, center_a + half_a)));
      cloud_[1].top[x] = uint8_t(std::max(0, center_b - half_b));
      cloud_[1].bottom[x] = uint8_t(std::max(0, std::min(horizon_ - 1, center_b + half_b)));
      cloud_[0].color[x] = uint8_t(53u + ((cellNoise(seed_, x / 6u, frame_ / 7u) >> 27) & 7u));
      cloud_[1].color[x] = uint8_t(65u + ((cellNoise(seed_ ^ 0x85ebca6bu, x / 5u,
                                                     frame_ / 6u) >> 27) & 7u));
    }
  }

  int materialCode(unsigned material, int h, int light,
                   unsigned wx, unsigned wy) const {
    int base;
    switch (material) {
      case DeepWater: base = 29 + h; break;
      case StormWater: base = 45 + h; break;
      case RainBand: base = 96 + h; break;
      case FoamCrest: base = 150 + h; break;
      case EyeWater: base = 62 + h; break;
      case EyeWall: base = 88 + h; break;
      case BeaconShelf: base = 166 + h; break;
      case EyeBeacon: base = 222 + (h & 7); break;
      default: base = 56 + h; break;
    }
    const unsigned ripple = (wx * 9u + wy * 13u + (frame_ >> 2)) & 15u;
    base += light + int(ripple >> 2);
    if (material == FoamCrest && ((frame_ + wx * 7u + wy * 3u) & 15u) < 4u) base += 10;
    if (material == EyeBeacon && ((wx + wy + frame_ / 10u) & 3u) == 0u) base += 8;
    return std::max(1, std::min(255, base));
  }

  void projectColumns(unsigned begin, unsigned end) {
    const int yaw_s = sine(yaw_);
    const int yaw_c = sine(yaw_ + 16384u);
    for (unsigned column = begin; column < end; ++column) {
      const int screen_q15 = (int(column) * 2 - (kWidth - 1)) * 32768 / 282;
      const int ray_x = (yaw_s - yaw_c * screen_q15 / 32768) / 128;
      const int ray_y = (yaw_c + yaw_s * screen_q15 / 32768) / 128;
      uint32_t sample_x = camera_x_q8_ + uint32_t(ray_x);
      uint32_t sample_y = camera_y_q8_ + uint32_t(ray_y);
      int ceiling = kHeight;
      int previous_h = 0;
      for (unsigned depth = kDepthStep; depth <= kMaxDepth && ceiling > 0;
           depth += kDepthStep) {
#if defined(VISIONS_STORMGLASS_V2G_HOST_METRICS)
        ++stormglassV2gProjectionSamples;
#endif
        sample_x += uint32_t(ray_x);
        sample_y += uint32_t(ray_y);
        const unsigned wx = (sample_x >> 8) & 127u;
        const unsigned wy = (sample_y >> 8) & 127u;
        const unsigned index = wy * kMapSide + wx;
        const int h = height_[index];
        const unsigned mat = loadMaterial(index);
        const int top = std::max(0, std::min(kHeight - 1,
          horizon_ + divideByScaledDepth((camera_eye_ - h) * kFocal, depth)));
        if (top < ceiling) {
          const int h_x = height_[wy * kMapSide + ((wx + 1u) & 127u)];
          const int h_y = height_[((wy + 1u) & 127u) * kMapSide + wx];
          const int slope = std::max(-9, std::min(9, (h - h_x) + (h - h_y) / 2));
          const int light = std::max(-13, std::min(13, slope * 2 + 1));
          int code = materialCode(mat, h, light, wx, wy);
          const int fog = std::max(0, int(depth) - 132);
          code += (54 - code) * std::min(150, fog) / 220;
          if (std::abs(h - previous_h) >= 7 && mat >= RainBand && mat <= EyeWall)
            code = std::min(252, code + 9);
          const uint8_t body = uint8_t(std::max(1, std::min(255, code)));
          int y = ceiling - 1;
          for (; y >= top; --y) {
            uint8_t row_code = body;
            if (y == top) row_code = uint8_t(std::min(255, int(body) + (mat == FoamCrest ? 15 : 8)));
            else if (mat <= EyeWall) {
              if (mat <= RainBand || mat == EyeWater) {
              const unsigned shimmer = (unsigned(y) * 5u + wx * 3u + wy * 7u + (frame_ >> 2)) & 31u;
              if (shimmer < 3u) row_code = uint8_t(std::min(255, int(body) + 8));
              else if (shimmer > 28u) row_code = uint8_t(std::max(1, int(body) - 4));
              }
              const unsigned depth_shade = std::min(28u, unsigned(y - top) >> 1);
              row_code = uint8_t(row_code > depth_shade ? row_code - depth_shade : 1u);
            }
            image_[unsigned(y) * unsigned(kWidth) + column] = row_code;
          }
          ceiling = top;
          previous_h = h;
        }
      }
    }
  }

  void project(ComputeExecutor* compute) {
    std::fill(image_, image_ + kImageBytes, uint8_t(0));
#if defined(VISIONS_STORMGLASS_V2G_HOST_METRICS)
    stormglassV2gProjectionSamples = 0u;
#endif
    if (!compute) {
      projectColumns(0, kWidth);
    } else {
      struct Job { StormglassV2g* scene; } job{this};
      compute->forRows(unsigned(kWidth), [](void* context, unsigned begin, unsigned end) {
        static_cast<Job*>(context)->scene->projectColumns(begin, end);
      }, &job);
    }
  }
};

static_assert(sizeof(StormglassV2g) < 3072u,
              "Stormglass v2g scene object exceeds fixed-cache budget");

} // namespace

Scene* makeStormglassV2g() { return new (std::nothrow) StormglassV2g; }

size_t stormglassV2gObjectBytes() { return sizeof(StormglassV2g); }
#if defined(VISIONS_STORMGLASS_V2G_HOST_METRICS)
int stormglassV2gHostCameraEye(const Scene* scene) {
  return static_cast<const StormglassV2g*>(scene)->hostCameraEye();
}
uint32_t stormglassV2gHostOrbitPhase(const Scene* scene) {
  return static_cast<const StormglassV2g*>(scene)->hostOrbitPhase();
}
#endif

}} // namespace visions::population
