#include "visions/population/ocean.h"
#include "visions/population/common.h"
#include "visions/population/ocean_ray.h"

#include <algorithm>
#include <cmath>
#include <new>

namespace visions { namespace population {
namespace {

constexpr int kMapSide = 128;
constexpr int kMapCells = kMapSide * kMapSide;
constexpr int kFocal = 130;
constexpr int kMaxDepthSamples = 176;
constexpr uint32_t kMaxDistanceQ8 = 226u * 256u;
constexpr uint32_t kRayComponentBoundQ15 = 32768u + (kWidth * 32768u / 260u) + 1u;
constexpr uint32_t kRayComponentBoundQ12 = (kRayComponentBoundQ15 + 7u) / 8u + 1u;
#ifndef VISIONS_OCEAN_Q12_RAY
#define VISIONS_OCEAN_Q12_RAY 0
#endif
#ifndef VISIONS_OCEAN_SPLIT_Q15_RAY
#define VISIONS_OCEAN_SPLIT_Q15_RAY 1
#endif

static_assert(uint64_t(kRayComponentBoundQ12) * kMaxDistanceQ8 < 0x7fffffffu,
              "Q12 ray projection product must fit signed 32-bit");
static_assert(uint64_t(kRayComponentBoundQ15 >> 7) * kMaxDistanceQ8 < 0xffffffffu,
              "Split Q15 high product must fit unsigned 32-bit");
static_assert(255u * 128u + 127u * uint64_t(kMaxDistanceQ8) < 0xffffffffu,
              "Split Q15 correction tail must fit unsigned 32-bit");
static_assert(uint64_t(kRayComponentBoundQ15) * kMaxDistanceQ8 / 32768u < 0x7fffffffu,
              "Split Q15 result must fit signed 32-bit");

constexpr unsigned kStateBytes = 76'800u + kMapCells;

} // namespace

static_assert(kStateBytes == 93'184u, "Ocean scene arena budget changed");

namespace {

class Ocean final : public Scene {
 public:
  const SceneInfo& info() const override { return kOceanInfo; }
  bool supportsParallelUpdate() const override { return true; }

  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    wave_map_ = arena.array<uint8_t>(kMapCells);
    image_ = arena.array<uint8_t>(kWidth * kHeight);
    if (!wave_map_ || !image_) return false;
    seed_ = seed ? seed : kOceanInfo.default_seed;
    preset_ = preset % kPresetCount;
    frame_ = 0;
    horizon_override_ = -1;
    camera_x_q8_ = mix(seed_ ^ 0x4f434541u) & 0xffffu;
    camera_y_q8_ = mix(seed_ ^ 0x6a09e667u) & 0xffffu;
    camera_sway_q8_ = 0;
    buildClouds();
    buildWaveMap(nullptr);
    project(4 * 256 + 205, nullptr);
    return !arena.failed();
  }

  void setHorizonRow(int16_t row, const Parameters& parameters) override {
    horizon_override_ = row;
    const int eye_q8 = 4 * 256 + 51 + int(unit(parameters.y) * 307.0f + 0.5f) +
                       sine(frame_ * 939u) * 26 / 32768;
    project(eye_q8, nullptr);
  }

  void update(const FrameContext& frame) override {
    horizon_override_ = frame.horizon_row;
    const unsigned speed = unsigned(unit(frame.params.x) * 255.0f + 0.5f);
    const uint32_t forward_q8 = 46u + speed * 122u / 255u;
    camera_y_q8_ += forward_q8;
    ++frame_;
    const int sway_q8 = sine(frame_ * 417u) * 205 / 32768;
    camera_x_q8_ += forward_q8 / 4u + uint32_t(sway_q8 - camera_sway_q8_);
    camera_sway_q8_ = sway_q8;
    buildClouds();
    buildWaveMap(frame.compute);
    const int eye_q8 = 4 * 256 + 51 + int(unit(frame.params.y) * 307.0f + 0.5f) +
                       sine(frame_ * 939u) * 26 / 32768;
    project(eye_q8, frame.compute);
  }

  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& render) const override {
    const int horizon = horizonY();
    const int sun_x = 211 + sine(frame_ * 219u) / 14000;
    const int sun_y = horizon - 17;
    for (int i = 0; i < count; ++i) {
      const int px = x + i;
      const uint8_t sea = image_[y * kWidth + px];
      if (sea) {
        dst[i] = render.palette[adjustWaterCode(sea)];
        continue;
      }

      unsigned sky = skyCode(y, horizon);
      for (unsigned band = 0; band < 3; ++band) {
        const uint8_t top = cloud_top_[band][px];
        if (top != 255 && y >= top && y <= cloud_bottom_[band][px])
          sky = 16u + band * 2u;
      }
      const int dx = px - sun_x, dy = y - sun_y;
      const int d2 = dx * dx + dy * dy;
      unsigned code = adjustSkyCode(sky);
      if (d2 < 121) code = 250u;
      else if (dy == 12 && dx >= -8 && dx <= 8) code = 238u;
      dst[i] = render.palette[code];
    }
  }

  uint64_t stateHash() const override {
    uint64_t hash = hashBytes(wave_map_, kMapCells);
    hash = hashBytes(image_, kWidth * kHeight, hash);
    hash = hashWord(hash, seed_);
    hash = hashWord(hash, preset_);
    hash = hashWord(hash, camera_x_q8_);
    hash = hashWord(hash, camera_y_q8_);
    hash = hashWord(hash, uint32_t(horizon_override_));
    return hashWord(hash, frame_);
  }

 private:
  static constexpr unsigned kCloudBands = 3;
  static constexpr int kCloudBaseY[kCloudBands] = {27, 39, 51};
  static constexpr int kCloudBaseWidth[kCloudBands] = {72, 93, 74};

  uint8_t* wave_map_ = nullptr;
  uint8_t* image_ = nullptr;
  uint32_t seed_ = 0;
  uint32_t frame_ = 0;
  int horizon_override_ = -1;
  uint32_t camera_x_q8_ = 0;
  uint32_t camera_y_q8_ = 0;
  int camera_sway_q8_ = 0;
  unsigned preset_ = 0;
  uint8_t cloud_top_[kCloudBands][kWidth]{};
  uint8_t cloud_bottom_[kCloudBands][kWidth]{};

  static int roundDivide(int numerator, int denominator) {
    return numerator >= 0 ? (numerator + denominator / 2) / denominator
                          : (numerator - denominator / 2) / denominator;
  }

  int horizonY() const {
    return horizon_override_ >= 0 ? horizon_override_
      : 66 + roundDivide(sine(frame_ * 323u) * 14, 327680);
  }

  unsigned skyCode(int y, int horizon) const {
    int index;
    if (y < 31) index = roundDivide(y * 12, 31);
    else if (y < horizon - 8)
      index = 12 + roundDivide((y - 31) * 7, std::max(1, horizon - 39));
    else index = 19 + roundDivide((y - (horizon - 8)) * 12, 10);
    return unsigned(std::max(0, std::min(31, index)));
  }

  unsigned adjustSkyCode(unsigned code) const {
    if (preset_ == 1) return std::min(31u, code + 1u);
    if (preset_ == 2) return code > 1u ? code - 2u : 0u;
    return code;
  }

  unsigned adjustWaterCode(unsigned code) const {
    if (code < 32u || code > 143u) return code;
    if (preset_ == 1) return std::min(143u, code + 6u);
    if (preset_ == 2) return std::max(32u, code - 8u);
    return code;
  }

  void buildClouds() {
    for (unsigned band = 0; band < kCloudBands; ++band) {
      std::fill(cloud_top_[band], cloud_top_[band] + kWidth, uint8_t(255));
      std::fill(cloud_bottom_[band], cloud_bottom_[band] + kWidth, uint8_t(0));
      const int width_base = kCloudBaseWidth[band];
      const int direction = band == 1 ? -1 : 1;
      const int drift = int((frame_ * 102u) >> 8);
      const int wrap = kWidth + width_base + 34;
      for (int blob = 0; blob < 6; ++blob) {
        const int width = width_base + (blob % 3) * 17;
        int raw_x = blob * 61 + int(band) * 33 + direction * drift;
        raw_x %= wrap;
        if (raw_x < 0) raw_x += wrap;
        const int left = raw_x - width / 2;
        const int wobble = sine(frame_ * 365u + uint32_t(blob * 8000 + int(band) * 4000)) * 3 / 32768;
        const int center_y = kCloudBaseY[band] + wobble + (blob & 1) * 3;
        const int begin_x = std::max(0, left);
        const int end_x = std::min(kWidth - 1, left + width);
        for (int x = begin_x; x <= end_x; ++x) {
          const int edge = std::min(x - left, left + width - x);
          const int half = 1 + std::min(4, edge / 5);
          const int top = std::max(0, center_y - half - 2);
          const int bottom = std::min(65, center_y + half + 3);
          cloud_top_[band][x] = uint8_t(std::min(int(cloud_top_[band][x]), top));
          cloud_bottom_[band][x] = uint8_t(std::max(int(cloud_bottom_[band][x]), bottom));
        }
      }
    }
  }

  void buildWaveMapRows(unsigned begin, unsigned end) {
    // The map spans a 256×256 world-unit tile with 2-unit cells. Harmonic
    // frequencies close to the host reference's spatial frequencies so the
    // tile is seamless and the fast swells remain above Nyquist.
    const uint32_t time = frame_ * 574u;
    const uint32_t phase_a = time * 34u / 100u;
    const uint32_t phase_b = 0u - time * 61u / 100u;
    const uint32_t phase_c = time * 94u / 100u;
    const uint32_t phase_d = time * 19u / 100u;
    const uint32_t phase_e = time * 137u / 100u;
    int amp_a = 371, amp_b = 256, amp_c = 92, amp_d = 338, amp_e = 113;
    if (preset_ == 1) { amp_a = 430; amp_b = 210; amp_c = 84; amp_d = 285; amp_e = 120; }
    if (preset_ == 2) { amp_a = 395; amp_b = 300; amp_c = 118; amp_d = 365; amp_e = 140; }

    for (unsigned y = begin; y < end; ++y) {
      const uint32_t row_a = uint32_t(y) * 512u + phase_a;
      const uint32_t row_b = uint32_t(y) * 1536u + phase_b;
      const uint32_t row_c = uint32_t(y) * 5120u + phase_c;
      const uint32_t row_d = 0u - uint32_t(y) * 512u + phase_d;
      const uint32_t row_e = 0u - uint32_t(y) * 13312u + phase_e;
      for (unsigned x = 0; x < unsigned(kMapSide); ++x) {
        const int sa = sine(uint32_t(x) * 512u + row_a);
        const int sb = sine(0u - uint32_t(x) * 512u + row_b);
        const int sc = sine(uint32_t(x) * 6144u + row_c);
        const int sd = sine(row_d);
        const int se = sine(uint32_t(x) * 7168u + row_e);
        int height_q8 = (sa * amp_a + sb * amp_b + sc * amp_c +
                         sd * amp_d + se * amp_e) / 32768;
        height_q8 = std::max(-1536, std::min(1535, height_q8));
        const int code = std::max(0, std::min(127, 64 + height_q8 * 12 / 256));
        const uint8_t crest = sc > 26869 ? 0x80u : 0u;
        wave_map_[y * unsigned(kMapSide) + x] = uint8_t(crest | unsigned(code));
      }
    }
  }

  void buildWaveMap(ComputeExecutor* compute) {
    if (!compute) {
      buildWaveMapRows(0, unsigned(kMapSide));
      return;
    }
    struct Job { Ocean* scene; } job{this};
    compute->forRows(unsigned(kMapSide), [](void* context, unsigned begin, unsigned end) {
      static_cast<Job*>(context)->scene->buildWaveMapRows(begin, end);
    }, &job);
  }

  int sampleHeightQ8(uint32_t world_x_q8, uint32_t world_y_q8, bool& crest) const {
    const unsigned x = (world_x_q8 >> 9) & 127u;
    const unsigned y = (world_y_q8 >> 9) & 127u;
    const unsigned fx = (world_x_q8 >> 1) & 255u;
    const unsigned fy = (world_y_q8 >> 1) & 255u;
    const unsigned nx = (x + 1u) & 127u, ny = (y + 1u) & 127u;
    const uint8_t* row0 = wave_map_ + y * kMapSide;
    const uint8_t* row1 = wave_map_ + ny * kMapSide;
    const uint8_t p00 = row0[x], p10 = row0[nx], p01 = row1[x], p11 = row1[nx];
    const unsigned top_q8 = unsigned(p00 & 0x7fu) * (256u - fx) + unsigned(p10 & 0x7fu) * fx;
    const unsigned bottom_q8 = unsigned(p01 & 0x7fu) * (256u - fx) + unsigned(p11 & 0x7fu) * fx;
    const unsigned code_q8 = (top_q8 * (256u - fy) + bottom_q8 * fy + 128u) >> 8;
    const unsigned nearest_x = fx >= 128u ? nx : x;
    const unsigned nearest_y = fy >= 128u ? ny : y;
    crest = (wave_map_[nearest_y * kMapSide + nearest_x] & 0x80u) != 0;
    return (int(code_q8) - 64 * 256) / 12;
  }

  unsigned waterCode(int column, uint32_t distance_q8, uint32_t wx_q8, uint32_t wy_q8,
                     int height_q8, int slope_q8, bool crest, uint8_t& overlay) const {
    const uint32_t gx = ((wx_q8 >> 8) * 9u / 10u) & 0xffffu;
    const uint32_t gy = ((wy_q8 >> 8) * 4u / 5u) & 0xffffu;
    const unsigned speck = ((gx * 73856093u) ^ (gy * 19349663u) ^ (gx * gy * 83492791u)) & 31u;
    int base = 39 + ((height_q8 + 1229) * 74 + 1280) / 2560 +
               int(speck % 7u) - 3 + std::min(8, std::abs(slope_q8) * 21 / 2560);
    base = std::max(32, std::min(143, base));

    overlay = 0;
    const int foam_threshold_q8 = preset_ == 2 ? 340 : preset_ == 1 ? 500 : 435;
    if (height_q8 > foam_threshold_q8 &&
        (speck < (preset_ == 2 ? 12u : 8u) || (crest && std::abs(slope_q8) > 102))) {
      const int foam = 144 + std::min(46, std::max(0,
        ((height_q8 - 363) * 17 + 128) / 256 + (std::abs(slope_q8) * 8 + 128) / 256));
      overlay = uint8_t(std::max(144, std::min(191, foam)));
    }

    const int bearing = std::abs(column - 211);
    const int reflection_width = 8 + std::max(0, int(95u * 256u - std::min(distance_q8, 95u * 256u)) * 12 / (100 * 256));
    const bool glint = height_q8 > 38 && crest;
    if (!overlay && bearing < reflection_width && glint && speck < 19u) {
      const int glint_code = 192 + std::min(31, std::max(0,
        ((height_q8 + 256) * 4 + 128) / 256 + (reflection_width - bearing) * 3 / 10));
      overlay = uint8_t(std::min(223, glint_code));
    }

    if (distance_q8 > 122u * 256u) {
      const int fog_q8 = std::min(256, int(distance_q8 - 122u * 256u) * 256 / (100 * 256));
      const int haze = 105 + base * 42 / 100;
      base += (haze - base) * fog_q8 / 256;
    }
    return unsigned(std::max(32, std::min(143, base)));
  }

  void projectColumns(unsigned begin, unsigned end, int camera_z_q8) {
    const int yaw_phase = sine(frame_ * 428u) * 396 / 32768 +
                          sine(frame_ * 866u) * 104 / 32768;
    const int yaw_s = sine(uint32_t(yaw_phase));
    const int yaw_c = sine(uint32_t(yaw_phase) + 16384u);
    const int horizon = horizonY();
    for (unsigned column = begin; column < end; ++column) {
      const int screen_q15 = ((int(column) * 2 - (kWidth - 1)) * 32768) / 260;
      const int ray_x_q15 = yaw_s + screen_q15 * yaw_c / 32768;
      const int ray_y_q15 = yaw_c - screen_q15 * yaw_s / 32768;
#if VISIONS_OCEAN_Q12_RAY
      const int ray_x_q12 = detail::oceanRayQ12(ray_x_q15);
      const int ray_y_q12 = detail::oceanRayQ12(ray_y_q15);
#endif
      int limit = kHeight - 1;
      int previous_height_q8 = 0;
      uint32_t distance_q8 = 819u;
      for (int sample = 0; sample < kMaxDepthSamples &&
           distance_q8 <= kMaxDistanceQ8 && limit > horizon - 2; ++sample) {
#if VISIONS_OCEAN_Q12_RAY
        const int32_t dx_q8 = detail::oceanOffsetQ8Q12(ray_x_q12, distance_q8);
        const int32_t dy_q8 = detail::oceanOffsetQ8Q12(ray_y_q12, distance_q8);
#elif VISIONS_OCEAN_SPLIT_Q15_RAY
        const int32_t dx_q8 = detail::oceanOffsetQ8Split32(ray_x_q15, distance_q8);
        const int32_t dy_q8 = detail::oceanOffsetQ8Split32(ray_y_q15, distance_q8);
#else
        const int32_t dx_q8 = detail::oceanOffsetQ8Reference(ray_x_q15, distance_q8);
        const int32_t dy_q8 = detail::oceanOffsetQ8Reference(ray_y_q15, distance_q8);
#endif
        const uint32_t wx_q8 = camera_x_q8_ + uint32_t(dx_q8);
        const uint32_t wy_q8 = camera_y_q8_ + uint32_t(dy_q8);
        bool crest = false;
        const int height_q8 = sampleHeightQ8(wx_q8, wy_q8, crest);
        const int slope_q8 = height_q8 - previous_height_q8;
        const int projected = horizon + (camera_z_q8 - height_q8) * kFocal / int(distance_q8);
        const int top = std::max(0, std::min(kHeight - 1, projected));
        if (top < limit) {
          uint8_t overlay = 0;
          const unsigned code = waterCode(int(column), distance_q8, wx_q8, wy_q8,
                                          height_q8, slope_q8, crest, overlay);
          int overlay_rows = 0;
          if (overlay >= 144u && overlay <= 191u)
            overlay_rows = std::min(limit - top + 1,
              std::max(1, int((18u * 256u + distance_q8 / 2u) / distance_q8)));
          else if (overlay >= 192u && overlay <= 223u)
            overlay_rows = std::min(limit - top + 1,
              std::max(1, int((8u * 256u + distance_q8 / 2u) / distance_q8)));
          for (int row = top; row < top + overlay_rows; ++row)
            image_[row * kWidth + int(column)] = overlay;
          for (int row = top + overlay_rows; row <= limit; ++row)
            image_[row * kWidth + int(column)] = uint8_t(code);
          limit = top;
        }
        previous_height_q8 = height_q8;
        distance_q8 += 72u + distance_q8 * 14u / 1000u;
      }
    }
  }

  void project(int camera_z_q8, ComputeExecutor* compute) {
    std::fill(image_, image_ + kWidth * kHeight, uint8_t(0));
    if (!compute) {
      projectColumns(0, kWidth, camera_z_q8);
      return;
    }
    struct Job { Ocean* scene; int camera_z_q8; } job{this, camera_z_q8};
    compute->forRows(kWidth, [](void* context, unsigned begin, unsigned end) {
      auto& work = *static_cast<Job*>(context);
      work.scene->projectColumns(begin, end, work.camera_z_q8);
    }, &job);
  }
};

} // namespace

Scene* makeOcean() { return new (std::nothrow) Ocean; }

}} // namespace visions::population
