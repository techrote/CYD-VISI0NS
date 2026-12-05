#include "visions/population/common.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <new>

namespace visions { namespace population {

#if defined(VISIONS_STORMGLASS_V2C_COUNT_WORK)
uint32_t stormglassV2cProjectionSamples = 0;
#endif

namespace {

constexpr unsigned kMapSide = 128u;
constexpr unsigned kMapCells = kMapSide * kMapSide;
constexpr unsigned kHeightBytes = kMapCells;
constexpr unsigned kMaterialBytes = kMapCells / 2u;
constexpr unsigned kImageBytes = unsigned(kWidth) * unsigned(kHeight);
constexpr unsigned kStateBytes = kHeightBytes + kMaterialBytes + kImageBytes;
constexpr unsigned kMaxDepth = 256u;
constexpr unsigned kDepthStep = 4u;
constexpr unsigned kSamplesPerColumn = kMaxDepth / kDepthStep;
constexpr unsigned kMaxProjectionSamples = unsigned(kWidth) * kSamplesPerColumn;
constexpr unsigned kWorldMaskQ8 = 0x7fffu;
constexpr int kFocal = 198;
constexpr int kDefaultHorizon = 92;
constexpr uint32_t kDefaultSeed = 0x54494445u; // TIDE

static_assert(kStateBytes == 101376u, "Stormglass V2c arena budget changed");
static_assert(kSamplesPerColumn == 64u, "Stormglass V2c sample count changed");
static_assert(kMaxProjectionSamples == 20480u, "Stormglass V2c projection bound changed");
static_assert((128 - 8) * kFocal < 65536, "Stormglass V2c reciprocal bound changed");

constexpr std::array<uint16_t, kMaxDepth + 1u> makeDepthReciprocals() {
  std::array<uint16_t, kMaxDepth + 1u> values{};
  for (unsigned depth = kDepthStep; depth <= kMaxDepth; depth += kDepthStep)
    values[depth] = uint16_t(65536u / depth);
  return values;
}
constexpr auto kDepthReciprocal = makeDepthReciprocals();

enum Material : unsigned {
  Abyss = 0u, Bluewater = 1u, Sapphire = 2u, ReefFoam = 3u,
  Basalt = 4u, Coralstone = 5u, Saltstone = 6u, Spray = 7u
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

inline int wrappedDelta(int a, int b) {
  int delta = (a - b) & 127;
  if (delta > 63) delta -= 128;
  return delta;
}

inline uint32_t cellNoise(uint32_t seed, unsigned x, unsigned y) {
  return mix(seed ^ (x * 0x9e3779b9u) ^ (y * 0x85ebca6bu));
}

inline int effectiveHorizon(int16_t row) {
  return row < 0 ? kDefaultHorizon : std::max(32, std::min(144, int(row)));
}

// The route bends by whole wrapped map cells and returns exactly to its start
// at the 128-cell seam. The broad trough remains clear of the reef walls.
inline int centerlineQ8(uint32_t y_q8) {
  return 64 * 256 + sine(y_q8 * 2u + 16100u) * (4 * 256) / 32768 +
         sine(y_q8 * 6u + 5200u) * (1 * 256) / 32768;
}

constexpr SceneInfo kStormglassInfo = {
  "stormglass-v2c", "TIDECROWN CATENARY", "Voxel tide-canyon flight",
  "A low flight follows a luminous current between broken basalt reef walls.",
  "FLIGHT PACE", "TIDE CLEARANCE",
  {"BASALT CATHEDRAL", "GLASS TIDE", "EMBER SHELF"},
  kStateBytes, kDefaultSeed
};

class StormglassV2c final : public Scene {
 public:
  const SceneInfo& info() const override { return kStormglassInfo; }
  bool supportsParallelUpdate() const override { return true; }

  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    height_ = arena.array<uint8_t>(kHeightBytes);
    material_ = arena.array<uint8_t>(kMaterialBytes);
    image_ = arena.array<uint8_t>(kImageBytes);
    if (!height_ || !material_ || !image_ || arena.used() != kStateBytes) return false;
    seed_ = seed ? seed : kDefaultSeed;
    preset_ = preset % kPresetCount;
    frame_ = 0;
    camera_y_q8_ = 0;
    camera_x_q8_ = uint32_t(centerlineQ8(camera_y_q8_)) & kWorldMaskQ8;
    camera_eye_ = 32;
    horizon_override_ = -1;
    horizon_ = kDefaultHorizon;
    buildWorld();
    buildSkyClouds();
    project(nullptr);
    return !arena.failed();
  }

  void update(const FrameContext& frame) override {
    horizon_override_ = frame.horizon_row;
    const int next_horizon = effectiveHorizon(frame.horizon_row);
    if (next_horizon != horizon_) {
      horizon_ = next_horizon;
      buildSkyClouds();
    }

    const unsigned speed = unsigned(unit(frame.params.x) * 255.0f + 0.5f);
    camera_y_q8_ = (camera_y_q8_ + 36u + speed * 96u / 255u) & kWorldMaskQ8;
    camera_x_q8_ = uint32_t(centerlineQ8(camera_y_q8_)) & kWorldMaskQ8;
    camera_eye_ = 22 + int(unit(frame.params.y) * 20.0f + 0.5f);
    const int before = centerlineQ8((camera_y_q8_ - 512u) & kWorldMaskQ8);
    const int after = centerlineQ8((camera_y_q8_ + 512u) & kWorldMaskQ8);
    const int slope_q8 = (after - before) / 4;
    yaw_ = uint32_t(std::max(-1600, std::min(1600, slope_q8 * 20)));
    ++frame_;
    project(frame.compute);
  }

  void setHorizonRow(int16_t row, const Parameters& parameters) override {
    horizon_override_ = row;
    const int next_horizon = effectiveHorizon(row);
    if (next_horizon != horizon_) {
      horizon_ = next_horizon;
      buildSkyClouds();
    }
    camera_eye_ = 22 + int(unit(parameters.y) * 20.0f + 0.5f);
    project(nullptr);
  }

  void renderSpan(int x, int y, int count, uint16_t* dst,
                  const RenderContext& render) const override {
    const uint8_t* source = image_ + unsigned(y) * unsigned(kWidth) + unsigned(x);
    for (int i = 0; i < count; ++i) {
      const unsigned code = source[i];
      if (code) {
        dst[i] = render.palette[code];
        continue;
      }
      const unsigned px = unsigned(x + i);
      unsigned sky = sky_code_[unsigned(y)];
      if (unsigned(y) >= cloud_top_[px] && unsigned(y) <= cloud_bottom_[px])
        sky = cloud_code_[px];
      dst[i] = render.palette[sky];
    }
  }

  uint64_t stateHash() const override {
    uint64_t hash = hashBytes(height_, kHeightBytes);
    hash = hashBytes(material_, kMaterialBytes, hash);
    hash = hashBytes(image_, kImageBytes, hash);
    hash = hashBytes(sky_code_.data(), sky_code_.size(), hash);
    hash = hashBytes(cloud_top_.data(), cloud_top_.size(), hash);
    hash = hashBytes(cloud_bottom_.data(), cloud_bottom_.size(), hash);
    hash = hashBytes(cloud_code_.data(), cloud_code_.size(), hash);
    hash = hashWord(hash, seed_);
    hash = hashWord(hash, preset_);
    hash = hashWord(hash, frame_);
    hash = hashWord(hash, camera_y_q8_);
    hash = hashWord(hash, camera_x_q8_);
    hash = hashWord(hash, uint32_t(camera_eye_));
    hash = hashWord(hash, uint32_t(horizon_override_));
    return hashWord(hash, yaw_);
  }

 private:
  uint8_t* height_ = nullptr;
  uint8_t* material_ = nullptr;
  uint8_t* image_ = nullptr;
  std::array<uint8_t, kHeight> sky_code_{};
  std::array<uint8_t, kWidth> cloud_top_{};
  std::array<uint8_t, kWidth> cloud_bottom_{};
  std::array<uint8_t, kWidth> cloud_code_{};
#if defined(VISIONS_STORMGLASS_V2C_COUNT_WORK)
  std::array<uint8_t, kWidth> sample_counts_{};
#endif
  uint32_t seed_ = kDefaultSeed;
  uint32_t frame_ = 0;
  uint32_t camera_x_q8_ = 0;
  uint32_t camera_y_q8_ = 0;
  uint32_t yaw_ = 0;
  unsigned preset_ = 0;
  int camera_eye_ = 32;
  int horizon_ = kDefaultHorizon;
  int horizon_override_ = -1;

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

  // Bake a crossed-swell sea with a pair of broken basalt reefs. The two reef
  // walls open at different phases, so the route alternates between broad
  // water windows and close, stepped headlands while keeping a clear center.
  void buildWorld() {
    std::memset(material_, 0, kMaterialBytes);
    for (unsigned y = 0; y < kMapSide; ++y) {
      const int route_x = (centerlineQ8(y * 256u) >> 8) & 127;
      // A power-of-two period divides the 128-cell world exactly, keeping
      // both broken-wall gates continuous across the wrapped map seam.
      const unsigned wall_phase = (y + preset_ * 5u) & 31u;
      for (unsigned x = 0; x < kMapSide; ++x) {
        const unsigned index = y * kMapSide + x;
        const uint32_t noise = cellNoise(seed_, x, y);
        const unsigned phase_offset = preset_ * 6144u;
        // Each coordinate step is a multiple of 512 phase units, so these
        // broad waves tile exactly over 128 map cells without a seam ridge.
        const int wave_a = sine(x * 1536u + y * 512u + phase_offset + (seed_ & 0xffffu)) / 4550;
        const int wave_b = sine(0u - x * 512u + y * 1024u + (seed_ >> 8)) / 7000;
        const int wave_c = sine(x * 2048u - y * 1536u + (seed_ >> 3) + phase_offset * 2u) / 14800;
        const int side = wrappedDelta(int(x), route_x);
        const int cross = std::abs(side);
        int h = 12 + wave_a + wave_b + wave_c + int((noise >> 10) & 1u);
        if (cross <= 2) h -= 5;
        else if (cross <= 5) h -= 2;
        else if (cross <= 9) h += 2 + int((noise >> 27) & 1u);
        h = std::max(4, std::min(28, h));

        unsigned mat = h <= 7 ? Abyss : h <= 12 ? Bluewater : Sapphire;
        if (h >= 19 && wave_a > 1 && wave_b > 0 && ((noise >> 18) & 3u) != 0u)
          mat = ReefFoam;
        // The current is a broken, world-anchored ribbon. Bright bands move
        // with the camera through frame-dependent row streaks in the projector.
        if (cross <= 2 && ((y * 5u + unsigned(wave_a + 12) + preset_ * 3u) % 19u) < 3u)
          mat = ReefFoam;

        const bool leftWindow = wall_phase >= 11u && wall_phase <= 16u;
        const bool rightWindow = wall_phase >= 27u || wall_phase <= 2u;
        const bool reefWindow = (side < 0) ? leftWindow : rightWindow;
        if (!reefWindow && cross >= 10 && cross <= 44) {
          const uint32_t strata = cellNoise(seed_ ^ 0x6d2b79f5u,
                                             (x / 4u) * 4u, (y / 3u) * 3u);
          const int shoulder = cross - 10;
          int reef_h = 42 + std::min(52, shoulder * 2) + int((strata >> 10) & 7u) - 3;
          // Staggered stepped faces and occasional narrow gullies make each
          // flank read as a broken reef shelf, not an uninterrupted wall.
          const int step = (shoulder / 3 + int(y / 5u) + int(x / 9u)) & 7;
          if (step < 3) reef_h -= 7;
          if ((cross % 11) < 2) reef_h -= 5;
          if (shoulder >= 22 && ((strata >> 21) & 15u) == 0u) reef_h = 31;
          h = std::max(h, std::min(112, reef_h));
          mat = cross < 16 ? Basalt : ((strata & 127u) == 0u ? Coralstone : Saltstone);
          if (shoulder > 25 && ((strata >> 16) & 31u) == 0u) mat = Coralstone;
        }

        // Foam flares at the waterline and on the approach to each staggered
        // opening; it remains sparse so the channel silhouette stays legible.
        if (cross >= 5 && cross <= 10 && wave_a > 1 &&
            ((noise >> 20) & 7u) < 2u && mat <= Sapphire)
          mat = ReefFoam;

        height_[index] = uint8_t(h);
        storeMaterial(index, mat);
      }
    }
  }

  void buildSkyClouds() {
    for (unsigned y = 0; y < kHeight; ++y) {
      const unsigned rise = y * 48u / unsigned(std::max(1, horizon_));
      sky_code_[y] = uint8_t(std::min(68u, 8u + rise));
    }
    cloud_top_.fill(uint8_t(horizon_ + 1));
    cloud_bottom_.fill(uint8_t(horizon_));
    constexpr int cloud_centers[4] = {26, 105, 215, 301};
    constexpr int cloud_widths[4] = {52, 64, 70, 52};
    for (unsigned cloud = 0; cloud < 4u; ++cloud) {
      const int begin = std::max(0, cloud_centers[cloud] - cloud_widths[cloud]);
      const int end = std::min(kWidth - 1, cloud_centers[cloud] + cloud_widths[cloud]);
      for (int x = begin; x <= end; ++x) {
        const int distance = std::abs(x - cloud_centers[cloud]);
        const int lift = (cloud_widths[cloud] - distance) / 11;
        const uint32_t n = mix(seed_ ^ (unsigned(x / 16) * 0x9e3779b9u) ^
                               (cloud * 0x85ebca6bu) ^ (preset_ * 0x27d4eb2du));
        const int waviness = sine(unsigned(x) * 510u + seed_ + cloud * 6900u) / 14000;
        const int top = std::max(0, horizon_ - 8 - lift + waviness);
        cloud_top_[unsigned(x)] = uint8_t(top);
        cloud_bottom_[unsigned(x)] = uint8_t(horizon_ - 1);
        const unsigned base = preset_ == 0u ? 66u : preset_ == 1u ? 72u : 78u;
        cloud_code_[unsigned(x)] = uint8_t(base + ((n >> 9) & 7u));
      }
    }
    // Keep a broad clear lane above the next water opening.
    for (int x = 144; x <= 176; ++x) {
      cloud_top_[unsigned(x)] = uint8_t(horizon_ + 1);
      cloud_bottom_[unsigned(x)] = uint8_t(horizon_);
    }
  }

  int materialCode(unsigned material, int h, int light, unsigned wx, unsigned wy) const {
    int base = 0;
    switch (material) {
      case Abyss: base = 35 + h * 2; break;
      case Bluewater: base = 55 + h * 2; break;
      case Sapphire: base = 78 + h * 2; break;
      case ReefFoam: base = 192 + int((wx + wy + (frame_ >> 2)) & 7u) * 2; break;
      case Basalt: base = 110 + (h & 31); break;
      case Coralstone: base = 137 + (h & 15); break;
      case Saltstone: base = 153 + (h & 23); break;
      default: base = 171 + h; break;
    }
    if (preset_ == 0u && material <= Sapphire) base -= 4;
    if (preset_ == 1u && material <= Sapphire) base += 7;
    if (preset_ == 2u && material <= Sapphire) base += 3;
    if (preset_ == 1u && material >= Basalt) base += 4;
    if (preset_ == 2u && material == Coralstone) base += 8;
    const unsigned detail = (wx * 13u + wy * 7u + (frame_ >> 3)) & 7u;
    base += light + int(detail >> 2);
    if ((material == ReefFoam || material == Coralstone) &&
        ((frame_ + wx * 3u + wy * 5u) & 31u) < 3u) base += 8;
    return std::max(1, std::min(254, base));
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
#if defined(VISIONS_STORMGLASS_V2C_COUNT_WORK)
      uint8_t sample_count = 0;
#endif
      for (unsigned depth = kDepthStep; depth <= kMaxDepth && ceiling > 0;
           depth += kDepthStep) {
#if defined(VISIONS_STORMGLASS_V2C_COUNT_WORK)
        ++sample_count;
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
          const int slope = std::max(-7, std::min(7, (h - h_x) + (h - h_y) / 2));
          const int light = std::max(-11, std::min(11, slope * 2 + 1));
          int code = materialCode(mat, h, light, wx, wy);
          const int fog = std::max(0, int(depth) - 136) * 2;
          code += (74 - code) * std::min(190, fog) / 256;
          if (std::abs(h - previous_h) >= 7 && mat >= Basalt && mat <= Saltstone)
            code = std::min(245, code + 7);
          const uint8_t body = uint8_t(std::max(1, std::min(255, code)));
          int y = ceiling - 1;
          for (; y >= top; --y) {
            uint8_t row_code = body;
            if (y == top) row_code = uint8_t(std::min(255, int(body) + (mat == ReefFoam ? 13 : 8)));
            else if (mat <= ReefFoam) {
              const unsigned streak = (unsigned(y) * 3u + wx * 5u + wy * 7u + (frame_ >> 2)) & 31u;
              if (streak < (mat == ReefFoam ? 6u : 3u)) row_code = uint8_t(std::min(255, int(body) + 8));
              else if (streak > 27u) row_code = uint8_t(std::max(1, int(body) - 4));
            }
            image_[unsigned(y) * unsigned(kWidth) + column] = row_code;
          }
          ceiling = top;
          previous_h = h;
        }
      }
#if defined(VISIONS_STORMGLASS_V2C_COUNT_WORK)
      sample_counts_[column] = sample_count;
#endif
    }
  }

  void project(ComputeExecutor* compute) {
    std::fill(image_, image_ + kImageBytes, uint8_t(0));
#if defined(VISIONS_STORMGLASS_V2C_COUNT_WORK)
    sample_counts_.fill(0);
    stormglassV2cProjectionSamples = 0;
#endif
    if (!compute) {
      projectColumns(0, kWidth);
    } else {
      struct Job { StormglassV2c* scene; } job{this};
      compute->forRows(unsigned(kWidth), [](void* context, unsigned begin, unsigned end) {
        static_cast<Job*>(context)->scene->projectColumns(begin, end);
      }, &job);
    }
#if defined(VISIONS_STORMGLASS_V2C_COUNT_WORK)
    for (unsigned column = 0; column < unsigned(kWidth); ++column)
      stormglassV2cProjectionSamples += sample_counts_[column];
#endif
  }
};

static_assert(sizeof(StormglassV2c) < 2048u, "Stormglass V2c scene object unexpectedly large");

} // namespace

Scene* makeStormglassV2c() { return new (std::nothrow) StormglassV2c; }
size_t stormglassV2cObjectBytes() { return sizeof(StormglassV2c); }

}} // namespace visions::population
