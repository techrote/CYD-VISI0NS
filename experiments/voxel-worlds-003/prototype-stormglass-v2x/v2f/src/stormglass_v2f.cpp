#include "visions/population/common.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <new>

namespace visions { namespace population {

#if defined(VISIONS_STORMGLASS_V2F_COUNT_WORK)
uint32_t stormglassV2fProjectionSamples = 0;
#endif

namespace {

constexpr unsigned kMapSide = 128u;
constexpr unsigned kMapCells = kMapSide * kMapSide;
constexpr unsigned kHeightBytes = kMapCells;
constexpr unsigned kMaterialBytes = kMapCells / 2u;
constexpr unsigned kImageBytes = unsigned(kWidth) * unsigned(kHeight);
constexpr unsigned kStateBytes = kHeightBytes + kMaterialBytes + kImageBytes;
constexpr unsigned kMaxDepth = 224u;
constexpr unsigned kDepthStep = 4u;
constexpr unsigned kSamplesPerColumn = kMaxDepth / kDepthStep;
constexpr unsigned kMaxProjectionSamples = unsigned(kWidth) * kSamplesPerColumn;
constexpr unsigned kWorldMaskQ8 = 0x7fffu;
constexpr int kFocal = 190;
constexpr int kDefaultHorizon = 88;
constexpr uint32_t kDefaultSeed = 0x53555247u; // SURG

static_assert(kStateBytes == 101376u, "Stormglass V2f arena budget changed");
static_assert(kSamplesPerColumn == 56u, "Stormglass V2f sample count changed");
static_assert(kMaxProjectionSamples == 17920u, "Stormglass V2f projection bound changed");
static_assert((128 - 8) * kFocal < 65536, "Stormglass V2f reciprocal bound changed");

constexpr std::array<uint16_t, kMaxDepth + 1u> makeDepthReciprocals() {
  std::array<uint16_t, kMaxDepth + 1u> values{};
  for (unsigned depth = kDepthStep; depth <= kMaxDepth; depth += kDepthStep)
    values[depth] = uint16_t(65536u / depth);
  return values;
}
constexpr auto kDepthReciprocal = makeDepthReciprocals();

enum Material : unsigned {
  Deep = 0u, Bluewater = 1u, SeaGlass = 2u, Foam = 3u,
  WaveShadow = 4u, Surge = 5u, Salt = 6u, Spray = 7u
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

// A small wrapped steering sway keeps the low flight from feeling rail-straight.

inline int centerlineQ8(uint32_t y_q8) {
  return 64 * 256 + sine(y_q8 * 2u + 16100u) * (4 * 256) / 32768 +
         sine(y_q8 * 6u + 5200u) * (1 * 256) / 32768;
}

constexpr SceneInfo kStormglassV2fInfo = {
  "stormglass-v2f", "GALE RUNNER", "Voxel storm-surge flight",
  "A low fast flight skims the dark trough between two towering, foam-lined storm swells.",
  "SURGE PACE", "FLIGHT HEIGHT",
  {"NIGHT SURGE", "GLASS CURRENT", "WHITEWATER RUN"},
  kStateBytes, kDefaultSeed
};

class StormglassV2f final : public Scene {
 public:
  const SceneInfo& info() const override { return kStormglassV2fInfo; }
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
    camera_eye_ = 22;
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
    camera_y_q8_ = (camera_y_q8_ + 52u + speed * 100u / 255u) & kWorldMaskQ8;
    camera_x_q8_ = uint32_t(centerlineQ8(camera_y_q8_)) & kWorldMaskQ8;
    camera_eye_ = 18 + int(unit(frame.params.y) * 13.0f + 0.5f);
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
    camera_eye_ = 18 + int(unit(parameters.y) * 13.0f + 0.5f);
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
      if (unsigned(y) < unsigned(horizon_) &&
          ((px * 11u + unsigned(y) * 19u + (frame_ >> 1) + (seed_ & 63u)) & 63u) < 3u)
        sky = std::min(255u, sky + 48u);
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
#if defined(VISIONS_STORMGLASS_V2F_COUNT_WORK)
  std::array<uint8_t, kWidth> sample_counts_{};
#endif
  uint32_t seed_ = kDefaultSeed;
  uint32_t frame_ = 0;
  uint32_t camera_x_q8_ = 0;
  uint32_t camera_y_q8_ = 0;
  uint32_t yaw_ = 0;
  unsigned preset_ = 0;
  int camera_eye_ = 22;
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




  // Gale Runner keeps a low trough through broad storm-water banks. The banks
  // rise in long, diagonal surge shelves with bright broken crests rather than
  // stone walls or isolated rock gates.
  void buildWorld() {
    std::memset(material_, 0, kMaterialBytes);
    const unsigned phase = preset_ * 5210u;
    for (unsigned y = 0; y < kMapSide; ++y) {
      const int route_x = (centerlineQ8(y * 256u) >> 8) & 127;
      for (unsigned x = 0; x < kMapSide; ++x) {
        const unsigned index = y * kMapSide + x;
        const uint32_t noise = cellNoise(seed_ ^ (preset_ * 0x27d4eb2du), x, y);
        const int wave_a = sine(x * 640u + y * 870u + phase + (seed_ & 0xffffu)) / 5200;
        const int wave_b = sine(0u - x * 420u + y * 1320u + (seed_ >> 8) + phase) / 8500;
        const int wave_c = sine(x * 1710u + y * 360u + (seed_ >> 3)) / 16000;
        const int side = wrappedDelta(int(x), route_x);
        const int cross = std::abs(side);
        int h = 13 + wave_a + wave_b + wave_c + int((noise >> 16) & 1u);
        unsigned mat = Bluewater;
        if (cross <= 3) {
          h -= 7;
          mat = Deep;
        } else if (cross <= 7) {
          h -= 3;
          mat = Bluewater;
        } else if (cross <= 12) {
          h += 5 + int((noise >> 29) & 1u);
          mat = SeaGlass;
        } else if (cross <= 29) {
          h += 22 + std::min(56, (cross - 12) * 3) + int((noise >> 26) & 7u) - 3;
          h += preset_ == 2u ? 8 : preset_ == 0u ? -3 : 0;
          mat = WaveShadow;
        } else {
          h += std::max(0, wave_a / 2);
          mat = SeaGlass;
        }

        // Oblique storm bores sweep across the banks. The route center remains
        // low so camera height changes never scrape the crest geometry.
        const int tilt = int(y) - (int(x) / 3) -
                        (sine(x * 360u + phase + (seed_ >> 4)) / 9500);
        const int bore = ((tilt + 128) & 63);
        const int bore_dist = std::min(bore, 64 - bore);
        if (cross >= 5 && bore_dist <= 3) {
          const int crest = 16 - bore_dist * 3;
          h += crest + std::max(0, wave_a / 2);
          mat = bore_dist <= 1 ? Foam : Surge;
          if (((noise >> 20) & 7u) == 0u) mat = Foam;
        }

        const int swell_line = (int(y) + int(x) / 5 +
                                int((seed_ >> 12) & 31u)) & 31;
        if (cross >= 8 && swell_line < 2 && h > 22) {
          h += swell_line == 0 ? 5 : 2;
          if (((noise >> 8) & 3u) != 0u) mat = Foam;
        }

        h = std::max(3, std::min(84, h));
        height_[index] = uint8_t(h);
        storeMaterial(index, mat);
      }
    }
  }
  void buildSkyClouds() {
    for (unsigned y = 0; y < kHeight; ++y) {
      const unsigned rise = y * 42u / unsigned(std::max(1, horizon_));
      const unsigned darkness = preset_ == 0u ? 4u : preset_ == 1u ? 8u : 2u;
      sky_code_[y] = uint8_t(std::min(76u, 7u + darkness + rise));
    }
    cloud_top_.fill(uint8_t(horizon_ + 1));
    cloud_bottom_.fill(uint8_t(horizon_));
    for (unsigned x = 0; x < unsigned(kWidth); ++x) {
      const int sweep = sine(x * 91u + seed_ + preset_ * 4000u) / 2800;
      const int fold = sine(x * 379u + seed_ / 7u + preset_ * 7000u) / 6200;
      const int top = std::max(8, std::min(horizon_ - 5,
                                           horizon_ - 31 + sweep + fold));
      cloud_top_[x] = uint8_t(top);
      cloud_bottom_[x] = uint8_t(horizon_ - 1);
      const uint32_t n = mix(seed_ ^ (x / 4u * 0x9e3779b9u) ^
                             (preset_ * 0x85ebca6bu));
      const unsigned base = preset_ == 0u ? 142u : preset_ == 1u ? 158u : 152u;
      cloud_code_[x] = uint8_t(base + ((n >> 11) & 11u));
    }

  }
  int materialCode(unsigned material, int h, int light, unsigned wx, unsigned wy) const {
    int base = 0;
    switch (material) {
      case Deep: base = 34 + h; break;
      case Bluewater: base = 52 + h * 2; break;
      case SeaGlass: base = 77 + h * 2; break;
      case Foam: base = 184 + int((wx + wy + (frame_ >> 2)) & 7u) * 2; break;
      case WaveShadow: base = 96 + (h & 31); break;
      case Surge: base = 117 + (h & 31); break;
      case Salt: base = 141 + (h & 23); break;
      default: base = 178 + (h & 31); break;
    }
    if (preset_ == 1u && material <= SeaGlass) base += 8;
    if (preset_ == 0u && material >= WaveShadow) base -= 10;
    if (preset_ == 2u && material >= WaveShadow) base += 12;
    const unsigned grain = (wx * 13u + wy * 7u + (frame_ >> 3)) & 7u;
    base += light + int(grain >> 2);
    if (material <= SeaGlass &&
        ((wx * 3u + wy * 5u + (frame_ >> 2)) & 63u) < 5u)
      base += material == Deep ? 18 : 42;
    if ((material == Foam || material == Spray) &&
        ((frame_ + wx * 3u + wy * 5u) & 31u) < 4u) base += 9;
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
#if defined(VISIONS_STORMGLASS_V2F_COUNT_WORK)
      uint8_t sample_count = 0;
#endif
      for (unsigned depth = kDepthStep; depth <= kMaxDepth && ceiling > 0;
           depth += kDepthStep) {
#if defined(VISIONS_STORMGLASS_V2F_COUNT_WORK)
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
          if (std::abs(h - previous_h) >= 7 && mat >= WaveShadow && mat <= Salt)
            code = std::min(245, code + 7);
          const uint8_t body = uint8_t(std::max(1, std::min(255, code)));
          int y = ceiling - 1;
          for (; y >= top; --y) {
            uint8_t row_code = body;
            if (y == top) row_code = uint8_t(std::min(255, int(body) + (mat == Foam ? 25 : 8)));
            else if (mat <= Foam) {
              const unsigned streak = (unsigned(y) * 3u + wx * 5u + wy * 7u + (frame_ >> 2)) & 31u;
              if (streak < (mat == Foam ? 6u : 3u)) row_code = uint8_t(std::min(255, int(body) + 16));
              else if (streak > 27u) row_code = uint8_t(std::max(1, int(body) - 6));
            }
            image_[unsigned(y) * unsigned(kWidth) + column] = row_code;
          }
          ceiling = top;
          previous_h = h;
        }
      }
#if defined(VISIONS_STORMGLASS_V2F_COUNT_WORK)
      sample_counts_[column] = sample_count;
#endif
    }
  }

  void project(ComputeExecutor* compute) {
    std::fill(image_, image_ + kImageBytes, uint8_t(0));
#if defined(VISIONS_STORMGLASS_V2F_COUNT_WORK)
    sample_counts_.fill(0);
    stormglassV2fProjectionSamples = 0;
#endif
    if (!compute) {
      projectColumns(0, kWidth);
    } else {
      struct Job { StormglassV2f* scene; } job{this};
      compute->forRows(unsigned(kWidth), [](void* context, unsigned begin, unsigned end) {
        static_cast<Job*>(context)->scene->projectColumns(begin, end);
      }, &job);
    }
#if defined(VISIONS_STORMGLASS_V2F_COUNT_WORK)
    for (unsigned column = 0; column < unsigned(kWidth); ++column)
      stormglassV2fProjectionSamples += sample_counts_[column];
#endif
  }
};

static_assert(sizeof(StormglassV2f) < 2048u, "Stormglass V2f scene object unexpectedly large");

} // namespace

Scene* makeStormglassV2f() { return new (std::nothrow) StormglassV2f; }
size_t stormglassV2fObjectBytes() { return sizeof(StormglassV2f); }

}} // namespace visions::population
