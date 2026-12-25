#include "stormglass_voxel.h"

#include "visions/population/common.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <new>

namespace visions { namespace population {

#if defined(VISIONS_STORMGLASS_COUNT_WORK)
uint32_t stormglassProjectionSamples = 0;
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
constexpr int kFocal = 176;
constexpr int kDefaultHorizon = 90;
constexpr uint32_t kDefaultSeed = 0x53544752u; // STGR

static_assert(kStateBytes == 101376u, "Stormglass arena budget changed");
static_assert(kSamplesPerColumn == 80u, "Stormglass sample count changed");
static_assert(kMaxProjectionSamples == 25600u, "Stormglass projection bound changed");
static_assert((128 - 8) * kFocal < 65536, "Stormglass reciprocal bound changed");

constexpr std::array<uint16_t, kMaxDepth + 1u> makeDepthReciprocals() {
  std::array<uint16_t, kMaxDepth + 1u> values{};
  for (unsigned depth = kDepthStep; depth <= kMaxDepth; depth += kDepthStep)
    values[depth] = uint16_t(65536u / depth);
  return values;
}
constexpr auto kDepthReciprocal = makeDepthReciprocals();

enum Material : unsigned {
  DeepSea = 0u, OpenSea = 1u, Shallow = 2u, Foam = 3u,
  Beach = 4u, Basalt = 5u, Cliff = 6u, Grass = 7u,
  Forest = 8u, Crystal = 9u
};

struct Island {
  int8_t side;
  uint8_t y;
  uint8_t rx;
  uint8_t ry;
  uint8_t lift;
  uint8_t shape;
};

// Alternating banks keep a clean central route while placing large silhouettes
// inside the field of view. Coordinates wrap with the 128-cell world tile.
constexpr Island kIslands[] = {
  {-1,  8, 20, 12, 61, 0}, { 1, 24, 22, 14, 72, 1},
  {-1, 42, 23, 15, 78, 2}, { 1, 61, 20, 13, 68, 3},
  {-1, 79, 22, 14, 79, 0}, { 1, 99, 21, 12, 70, 2},
  {-1,116, 19, 12, 64, 1}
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

// Gently weaving route, with a shallow tangent so islands pass on either side.
inline int centerlineQ8(uint32_t y_q8) {
  return 64 * 256 + sine(y_q8 * 2u) * (5 * 256) / 32768;
}

constexpr SceneInfo kStormglassInfo = {
  "stormglass", "STORMGLASS REACH", "Voxel ocean archipelago",
  "Low forward flight through terraced islands above a rough, world-anchored sea.",
  "FLIGHT PACE", "EYE HEIGHT",
  {"EMBER TIDELANDS", "GLACIAL PASSAGE", "VERDANT REACH"},
  kStateBytes, kDefaultSeed
};

class StormglassVoxel final : public Scene {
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
    camera_eye_ = 39;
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
    camera_y_q8_ = (camera_y_q8_ + 36u + speed * 88u / 255u) & kWorldMaskQ8;
    camera_x_q8_ = uint32_t(centerlineQ8(camera_y_q8_)) & kWorldMaskQ8;
    camera_eye_ = 31 + int(unit(frame.params.y) * 22.0f + 0.5f);
    const int before = centerlineQ8((camera_y_q8_ - 512u) & kWorldMaskQ8);
    const int after = centerlineQ8((camera_y_q8_ + 512u) & kWorldMaskQ8);
    const int slope_q8 = (after - before) / 4;
    yaw_ = uint32_t(std::max(-1900, std::min(1900, slope_q8 * 26)));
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
    camera_eye_ = 31 + int(unit(parameters.y) * 22.0f + 0.5f);
    project(nullptr);
  }

  void renderSpan(int x, int y, int count, uint16_t* dst,
                  const RenderContext& render) const override {
    const uint8_t* source = image_ + unsigned(y) * unsigned(kWidth) + unsigned(x);
    const int dy = y - sun_y_;
    const bool sun_row = std::abs(dy) <= 29;
    for (int i = 0; i < count; ++i) {
      const unsigned code = source[i];
      if (code) {
        dst[i] = render.palette[code];
        continue;
      }
      const int px = x + i;
      unsigned sky = sky_code_[unsigned(y)];
      if (sun_row) {
        const int dx = px - sun_x_;
        const int d2 = dx * dx + dy * dy;
        if (d2 < 25) sky = sun_core_;
        else if (d2 < 100) sky = sun_rim_;
        else if (d2 < 841) sky = sun_glow_ + unsigned(841 - d2) / 54u;
      }
      if (y >= cloud_top_[unsigned(px)] && y <= cloud_bottom_[unsigned(px)])
        sky = cloud_code_[unsigned(px)];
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
  uint32_t seed_ = kDefaultSeed;
  uint32_t frame_ = 0;
  uint32_t camera_x_q8_ = 0;
  uint32_t camera_y_q8_ = 0;
  uint32_t yaw_ = 0;
  unsigned preset_ = 0;
  int camera_eye_ = 39;
  int horizon_ = kDefaultHorizon;
  int horizon_override_ = -1;
  int sun_x_ = 249;
  int sun_y_ = kDefaultHorizon - 10;
  unsigned sun_core_ = 225u;
  unsigned sun_rim_ = 205u;
  unsigned sun_glow_ = 180u;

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
        // Two crossed low-frequency wave components make a jagged but readable
        // voxel sea. Camera travel reveals their motion without per-frame field
        // recomputation or floating-point math.
        const uint32_t phase_a = x * 1700u + y * 610u + (seed_ & 0xffffu);
        const uint32_t phase_b = 0u - x * 730u + y * 2090u + (seed_ >> 8);
        const int wave_a = sine(phase_a) / 3900;
        const int wave_b = sine(phase_b) / 7900;
        int h = std::max(1, std::min(22, 9 + wave_a + wave_b));
        unsigned mat = (h <= 7) ? DeepSea : OpenSea;
        if (h >= 14) mat = Shallow;
        if (wave_a >= 6 && wave_b >= 1 && ((noise >> 19) & 7u) < 6u) mat = Foam;

        const int route_x = (centerlineQ8(y * 256u) >> 8) & 127;
        for (unsigned n = 0; n < sizeof(kIslands) / sizeof(kIslands[0]); ++n) {
          const Island& island = kIslands[n];
          const int cx = (route_x + int(island.side) * (31 + int(island.shape & 3u) * 2)) & 127;
          const int dx = std::abs(wrappedDelta(int(x), cx));
          const int dy = std::abs(wrappedDelta(int(y), int(island.y)));
          // A clipped superellipse keeps broad terraces while the keyed edge
          // perturbation breaks the outline into small coves and headlands.
          const int nx = dx * 256 / int(island.rx);
          const int ny = dy * 256 / int(island.ry);
          const int q = std::max(nx, ny) + std::min(nx, ny) / 3;
          const uint32_t edge_noise = cellNoise(seed_ ^ uint32_t(n * 0x45d9f3bu), x >> 1, y >> 1);
          const int edge = 256 - q + int((edge_noise >> 26) & 31u) - 15;
          if (edge <= 0) continue;
          const int norm = std::min(255, edge);
          const int ridge = int((noise >> 10) & 7u) - 3;
          int island_height = 16 + int(island.lift) * norm / 255 + ridge;
          if (norm > 180) island_height += int((noise >> 5) & 7u) - 3;
          island_height = std::max(16, std::min(112, (island_height / 3) * 3));
          h = island_height;
          if (norm < 36) mat = Beach;
          else if (norm < 84) mat = Basalt;
          else if (norm < 164) mat = Cliff;
          else if (norm < 224) mat = (preset_ == 1u) ? Crystal : Grass;
          else mat = (preset_ == 0u) ? Grass : Forest;
          if (norm > 224 && ((noise >> 14) & 63u) == 0u) mat = Crystal;
        }
        height_[index] = uint8_t(std::max(0, std::min(127, h)));
        storeMaterial(index, mat);
      }
    }
  }

  void buildSkyClouds() {
    for (unsigned y = 0; y < kHeight; ++y) {
      unsigned code;
      if (int(y) < horizon_) code = 9u + y * 53u / unsigned(std::max(1, horizon_));
      else code = 65u + std::min(32u, unsigned(int(y) - horizon_) / 4u);
      sky_code_[y] = uint8_t(std::min(112u, code));
    }
    sun_x_ = preset_ == 1u ? 237 : preset_ == 2u ? 258 : 249;
    sun_y_ = std::max(6, horizon_ - 10);
    sun_core_ = preset_ == 1u ? 228u : preset_ == 2u ? 223u : 235u;
    sun_rim_ = preset_ == 1u ? 208u : preset_ == 2u ? 205u : 215u;
    sun_glow_ = preset_ == 1u ? 174u : preset_ == 2u ? 164u : 188u;
    cloud_top_.fill(uint8_t(horizon_ + 1));
    cloud_bottom_.fill(uint8_t(horizon_));
    constexpr int cloud_centers[3] = {46, 159, 275};
    constexpr int cloud_widths[3] = {59, 72, 52};
    for (unsigned cloud = 0; cloud < 3u; ++cloud) {
      const int begin = std::max(0, cloud_centers[cloud] - cloud_widths[cloud]);
      const int end = std::min(kWidth - 1, cloud_centers[cloud] + cloud_widths[cloud]);
      for (int x = begin; x <= end; ++x) {
        const int distance = std::abs(x - cloud_centers[cloud]);
        const int broad_lift = (cloud_widths[cloud] - distance) / 8;
        const uint32_t n = mix(seed_ ^ (unsigned(x / 8) * 0x9e3779b9u) ^
                               (cloud * 0x85ebca6bu) ^ (preset_ * 0x27d4eb2du));
        const int irregularity = int((n >> 30) & 3u) - 1;
        const int top = std::max(0, horizon_ - 3 - broad_lift + irregularity);
        cloud_top_[unsigned(x)] = uint8_t(top);
        cloud_bottom_[unsigned(x)] = uint8_t(horizon_ - 1);
        cloud_code_[unsigned(x)] = uint8_t(preset_ == 1u ? 101u + ((n >> 7) & 11u)
                                                          : 94u + ((n >> 7) & 13u));
      }
    }
  }

  int materialCode(unsigned material, int h, int light, unsigned wx, unsigned wy) const {
    int base = 0;
    switch (material) {
      case DeepSea: base = 47 + (h + 1) * 2; break;
      case OpenSea: base = 66 + (h + 3) * 2; break;
      case Shallow: base = 88 + (h - 10) * 2; break;
      case Foam: base = 158 + int((wx + wy + (frame_ >> 2)) & 3u) * 3; break;
      case Beach: base = 116 + (h & 7); break;
      case Basalt: base = 127 + (h & 15); break;
      case Cliff: base = 144 + (h & 15); break;
      case Grass: base = 165 + (h & 15); break;
      case Forest: base = 177 + (h & 15); break;
      default: base = 195 + (h & 15); break;
    }
    if (preset_ == 1u && material <= Shallow) base += 6;
    if (preset_ == 1u && material >= Grass) base += 8;
    if (preset_ == 2u && material == OpenSea) base -= 4;
    if (preset_ == 2u && (material == Grass || material == Forest)) base += 10;
    const unsigned detail = (wx * 13u + wy * 7u + (frame_ >> 3)) & 7u;
    base += light + int(detail >> 2);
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
      for (unsigned depth = kDepthStep; depth <= kMaxDepth && ceiling > 0;
           depth += kDepthStep) {
#if defined(VISIONS_STORMGLASS_COUNT_WORK)
        ++stormglassProjectionSamples;
#endif
        sample_x += uint32_t(ray_x);
        sample_y += uint32_t(ray_y);
        const unsigned wx = (sample_x >> 8) & 127u;
        const unsigned wy = (sample_y >> 8) & 127u;
        const unsigned index = wy * kMapSide + wx;
        const int h = height_[index];
        const unsigned mat = loadMaterial(index);
        // The projection depth advances two view units per one-cell world
        // step; this opens the distant horizon without increasing sample count.
        const int top = std::max(0, std::min(kHeight - 1,
          horizon_ + divideByScaledDepth((camera_eye_ - h) * kFocal, depth)));
        if (top < ceiling) {
          const int h_x = height_[wy * kMapSide + ((wx + 1u) & 127u)];
          const int h_y = height_[((wy + 1u) & 127u) * kMapSide + wx];
          const int slope = std::max(-8, std::min(8, (h - h_x) + (h - h_y) / 2));
          const int light = std::max(-10, std::min(13, slope * 2 + 2));
          int code = materialCode(mat, h, light, wx, wy);
          if (mat <= Shallow) {
            const int traveling_wave = sine(wx * 1703u + wy * 2819u + frame_ * 907u) / 4500;
            code += traveling_wave;
          }
          const int fog = std::max(0, int(depth) - 164) * 2;
          code += (82 - code) * std::min(180, fog) / 256;
          if (std::abs(h - previous_h) > 9 && mat >= Basalt && mat <= Cliff)
            code = std::min(245, code + 13); // a crisp sunlit terrace lip.
          const uint8_t body = uint8_t(std::max(1, std::min(255, code)));
          int y = ceiling - 1;
          for (; y >= top; --y) {
            uint8_t row_code = body;
            if (y == top) row_code = uint8_t(std::min(255, int(body) + 11));
            else if (mat <= Shallow) {
              const unsigned streak = (unsigned(y) * 3u + wx * 5u + wy * 7u + (frame_ >> 2)) & 31u;
              if (streak < 3u) row_code = uint8_t(std::min(255, int(body) + 13));
              else if (streak > 25u) row_code = uint8_t(std::max(1, int(body) - 5));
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
#if defined(VISIONS_STORMGLASS_COUNT_WORK)
    stormglassProjectionSamples = 0;
#endif
    if (!compute) {
      projectColumns(0, kWidth);
      return;
    }
    struct Job { StormglassVoxel* scene; } job{this};
    compute->forRows(unsigned(kWidth), [](void* context, unsigned begin, unsigned end) {
      static_cast<Job*>(context)->scene->projectColumns(begin, end);
    }, &job);
  }
};
static_assert(sizeof(StormglassVoxel) < 2048u, "Stormglass scene object unexpectedly large");

} // namespace

Scene* makeStormglassVoxel() { return new (std::nothrow) StormglassVoxel; }
size_t stormglassObjectBytes() { return sizeof(StormglassVoxel); }

}} // namespace visions::population
