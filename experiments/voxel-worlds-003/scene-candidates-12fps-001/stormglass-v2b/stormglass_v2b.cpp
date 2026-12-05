#include "stormglass_v2b.h"

#include "visions/population/common.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <new>

namespace visions { namespace population {

#if defined(VISIONS_STORMGLASS_V2B_COUNT_WORK)
uint32_t stormglassV2bProjectionSamples = 0;
#endif

namespace {

constexpr unsigned kMapSide = 128u;
constexpr unsigned kMapCells = kMapSide * kMapSide;
constexpr unsigned kHeightBytes = kMapCells;
constexpr unsigned kMaterialBytes = kMapCells / 2u;
constexpr unsigned kImageBytes = unsigned(kWidth) * unsigned(kHeight);
constexpr unsigned kStateBytes = kHeightBytes + kMaterialBytes + kImageBytes;
constexpr unsigned kMaxDepth = 320u;
constexpr unsigned kDepthStep = 4u;
constexpr unsigned kSamplesPerColumn = kMaxDepth / kDepthStep;
constexpr unsigned kMaxProjectionSamples = unsigned(kWidth) * kSamplesPerColumn;
constexpr unsigned kWorldMaskQ8 = 0x7fffu;
constexpr int kFocal = 194;
constexpr int kDefaultHorizon = 104;
constexpr uint32_t kDefaultSeed = 0x53515632u; // SQV2

static_assert(kStateBytes == 101376u, "Stormglass V2b arena budget changed");
static_assert(kSamplesPerColumn == 80u, "Stormglass V2b sample count changed");
static_assert(kMaxProjectionSamples == 25600u, "Stormglass V2b projection bound changed");
static_assert((128 - 8) * kFocal < 65536, "Stormglass V2b reciprocal bound changed");

constexpr std::array<uint16_t, kMaxDepth + 1u> makeDepthReciprocals() {
  std::array<uint16_t, kMaxDepth + 1u> values{};
  for (unsigned depth = kDepthStep; depth <= kMaxDepth; depth += kDepthStep)
    values[depth] = uint16_t(65536u / depth);
  return values;
}
constexpr auto kDepthReciprocal = makeDepthReciprocals();

enum Material : unsigned {
  DeepTrough = 0u, DeepSea = 1u, OpenSea = 2u, Swell = 3u,
  Crest = 4u, Foam = 5u, Spray = 6u, Rain = 7u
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

// The route only meanders gently: the sea shoulders do most of the visual work.
inline int centerlineQ8(uint32_t y_q8) {
  return 64 * 256 + sine(y_q8 * 2u + 4096u) * (4 * 256) / 32768;
}

constexpr SceneInfo kStormglassInfo = {
  "stormglass-v2b", "LOW SQUALL RUN", "Low-camera storm ocean",
  "A low flight follows a dark trough between close cross-swells and wind-torn foam.",
  "FLIGHT PACE", "WAVE CLEARANCE",
  {"BLACK SQUALL", "CROSS SWELL", "BLUE HOUR"},
  kStateBytes, kDefaultSeed
};

class StormglassV2b final : public Scene {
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
    camera_eye_ = 28;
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
    camera_y_q8_ = (camera_y_q8_ + 38u + speed * 104u / 255u) & kWorldMaskQ8;
    camera_x_q8_ = uint32_t(centerlineQ8(camera_y_q8_)) & kWorldMaskQ8;
    camera_eye_ = 20 + int(unit(frame.params.y) * 22.0f + 0.5f);
    const int before = centerlineQ8((camera_y_q8_ - 512u) & kWorldMaskQ8);
    const int after = centerlineQ8((camera_y_q8_ + 512u) & kWorldMaskQ8);
    const int slope_q8 = (after - before) / 4;
    yaw_ = uint32_t(std::max(-1500, std::min(1500, slope_q8 * 22)));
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
    camera_eye_ = 20 + int(unit(parameters.y) * 22.0f + 0.5f);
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
#if defined(VISIONS_STORMGLASS_V2B_COUNT_WORK)
  std::array<uint8_t, kWidth> sample_counts_{};
#endif
  uint32_t seed_ = kDefaultSeed;
  uint32_t frame_ = 0;
  uint32_t camera_x_q8_ = 0;
  uint32_t camera_y_q8_ = 0;
  uint32_t yaw_ = 0;
  unsigned preset_ = 0;
  int camera_eye_ = 28;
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

  // A static 128x128 sea made from three broad, crossed swell fields. The
  // central trough and its foam shoulders define a flight route without land.
  void buildWorld() {
    std::memset(material_, 0, kMaterialBytes);
    for (unsigned y = 0; y < kMapSide; ++y) {
      const int route_x = (centerlineQ8(y * 256u) >> 8) & 127;
      for (unsigned x = 0; x < kMapSide; ++x) {
        const unsigned index = y * kMapSide + x;
        const uint32_t noise = cellNoise(seed_, x, y);
        const unsigned phase_offset = preset_ * 8192u;
        const int wave_a = sine(x * 1130u + y * 690u + phase_offset + (seed_ & 0xffffu)) / 4050;
        const int wave_b = sine(0u - x * 510u + y * 1680u + (seed_ >> 8)) / 6450;
        const int wave_c = sine(x * 1570u - y * 840u + (seed_ >> 3) + phase_offset * 2u) / 12700;
        const int cross = std::abs(wrappedDelta(int(x), route_x));
        int h = 13 + wave_a + wave_b + wave_c;
        // Keep the flight lane low; roll up two close shoulders so the route
        // reads as a channel in perspective instead of a flat checker sea.
        if (cross <= 3) h -= 5;
        else if (cross <= 6) h -= 2;
        else if (cross <= 10) h += 3 + int((noise >> 27) & 1u);
        else h += int((noise >> 29) & 1u);
        h += int((noise >> 9) & 1u);
        h = std::max(4, std::min(27, h));

        unsigned mat;
        if (h <= 6) mat = DeepTrough;
        else if (h <= 10) mat = DeepSea;
        else if (h <= 14) mat = OpenSea;
        else if (h <= 18) mat = Swell;
        else if (h <= 22) mat = Crest;
        else mat = Spray;
        const bool crest_overlap = wave_a > 2 && wave_b > 0 && ((noise >> 18) & 3u) != 0u;
        const bool route_wash = cross >= 6 && cross <= 11 && wave_a > 2 && ((noise >> 22) & 3u) != 0u;
        if (h >= 17 && (crest_overlap || route_wash)) mat = Foam;
        else if (cross <= 3 && h <= 7) mat = DeepTrough;

        height_[index] = uint8_t(h);
        storeMaterial(index, mat);
      }
    }
  }

  void buildSkyClouds() {
    for (unsigned y = 0; y < kHeight; ++y) {
      const unsigned rise = y * 52u / unsigned(std::max(1, horizon_));
      sky_code_[y] = uint8_t(std::min(70u, 8u + rise));
    }
    cloud_top_.fill(uint8_t(horizon_ + 1));
    cloud_bottom_.fill(uint8_t(horizon_));
    constexpr int cloud_centers[4] = {24, 108, 207, 300};
    constexpr int cloud_widths[4] = {58, 72, 76, 55};
    for (unsigned cloud = 0; cloud < 4u; ++cloud) {
      const int begin = std::max(0, cloud_centers[cloud] - cloud_widths[cloud]);
      const int end = std::min(kWidth - 1, cloud_centers[cloud] + cloud_widths[cloud]);
      for (int x = begin; x <= end; ++x) {
        const int distance = std::abs(x - cloud_centers[cloud]);
        const int lift = (cloud_widths[cloud] - distance) / 9;
        const uint32_t n = mix(seed_ ^ (unsigned(x / 16) * 0x9e3779b9u) ^
                               (cloud * 0x85ebca6bu) ^ (preset_ * 0x27d4eb2du));
        const int waviness = sine(unsigned(x) * 430u + seed_ + cloud * 7900u) / 12000;
        const int top = std::max(0, horizon_ - 9 - lift + waviness);
        cloud_top_[unsigned(x)] = uint8_t(top);
        cloud_bottom_[unsigned(x)] = uint8_t(horizon_ - 1);
        const unsigned base = preset_ == 0u ? 71u : preset_ == 1u ? 64u : 78u;
        cloud_code_[unsigned(x)] = uint8_t(base + ((n >> 9) & 7u));
      }
    }
    // Leave a narrow clear window ahead of the route so the storm shelf reads
    // as distant weather rather than an unbroken horizontal ceiling.
    for (int x = 155; x <= 165; ++x) {
      cloud_top_[unsigned(x)] = uint8_t(horizon_ + 1);
      cloud_bottom_[unsigned(x)] = uint8_t(horizon_);
    }
  }

  int materialCode(unsigned material, int h, int light, unsigned wx, unsigned wy) const {
    int base = 0;
    switch (material) {
      case DeepTrough: base = 43 + h * 2; break;
      case DeepSea: base = 57 + h * 2; break;
      case OpenSea: base = 73 + h * 2; break;
      case Swell: base = 89 + h * 2; break;
      case Crest: base = 109 + h * 2; break;
      case Foam: base = 204 + int((wx + wy + (frame_ >> 2)) & 7u) * 2; break;
      case Spray: base = 171 + h; break;
      case Rain: base = 94; break;
      default: base = 76 + h; break;
    }
    if (preset_ == 0u) base -= material <= OpenSea ? 5 : 0;
    if (preset_ == 1u) base += material >= Crest ? 5 : 2;
    if (preset_ == 2u) base += material >= Crest ? 12 : 5;
    const unsigned detail = (wx * 13u + wy * 7u + (frame_ >> 3)) & 7u;
    base += light + int(detail >> 2);
    if ((material == Foam || material == Crest) && ((frame_ + wx * 3u + wy * 5u) & 31u) < 3u)
      base += 7;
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
#if defined(VISIONS_STORMGLASS_V2B_COUNT_WORK)
      uint8_t sample_count = 0;
#endif
      for (unsigned depth = kDepthStep; depth <= kMaxDepth && ceiling > 0;
           depth += kDepthStep) {
#if defined(VISIONS_STORMGLASS_V2B_COUNT_WORK)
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
          if (std::abs(h - previous_h) >= 7 && mat >= Crest && mat <= Spray)
            code = std::min(245, code + 7);
          const uint8_t body = uint8_t(std::max(1, std::min(255, code)));
          int y = ceiling - 1;
          for (; y >= top; --y) {
            uint8_t row_code = body;
            if (y == top) row_code = uint8_t(std::min(255, int(body) + (mat == Foam ? 12 : 8)));
            else if (mat >= Swell && mat <= Foam) {
              const unsigned streak = (unsigned(y) * 3u + wx * 5u + wy * 7u + (frame_ >> 2)) & 31u;
              if (streak < (mat == Foam ? 6u : 3u)) row_code = uint8_t(std::min(255, int(body) + 8));
              else if (streak > 27u) row_code = uint8_t(std::max(1, int(body) - 4));
            }
            image_[unsigned(y) * unsigned(kWidth) + column] = row_code;
          }
          ceiling = top;
          previous_h = h;
        }
      }
#if defined(VISIONS_STORMGLASS_V2B_COUNT_WORK)
      sample_counts_[column] = sample_count;
#endif
    }
  }

  void project(ComputeExecutor* compute) {
    std::fill(image_, image_ + kImageBytes, uint8_t(0));
#if defined(VISIONS_STORMGLASS_V2B_COUNT_WORK)
    sample_counts_.fill(0);
    stormglassV2bProjectionSamples = 0;
#endif
    if (!compute) {
      projectColumns(0, kWidth);
    } else {
      struct Job { StormglassV2b* scene; } job{this};
      compute->forRows(unsigned(kWidth), [](void* context, unsigned begin, unsigned end) {
        static_cast<Job*>(context)->scene->projectColumns(begin, end);
      }, &job);
    }
#if defined(VISIONS_STORMGLASS_V2B_COUNT_WORK)
    for (unsigned column = 0; column < unsigned(kWidth); ++column)
      stormglassV2bProjectionSamples += sample_counts_[column];
#endif
  }
};

static_assert(sizeof(StormglassV2b) < 2048u, "Stormglass V2b scene object unexpectedly large");

} // namespace

Scene* makeStormglassV2b() { return new (std::nothrow) StormglassV2b; }
size_t stormglassV2bObjectBytes() { return sizeof(StormglassV2b); }

}} // namespace visions::population
