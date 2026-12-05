#include "visions/population/common.h"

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
constexpr unsigned kImageBytes = unsigned(kWidth) * unsigned(kHeight);
constexpr unsigned kArenaBytes = kHeightBytes + kMaterialBytes + kImageBytes;
constexpr unsigned kMaxDepth = 208u;
constexpr unsigned kDepthStep = 4u;
constexpr unsigned kSamplesPerColumn = kMaxDepth / kDepthStep;
constexpr unsigned kMaxProjectionSamples = unsigned(kWidth) * kSamplesPerColumn;
constexpr unsigned kWorldMaskQ8 = 0x7fffu;
constexpr int kFocal = 188;
constexpr int kDefaultHorizon = 84;
constexpr uint32_t kDefaultSeed = 0x53564745u; // SVGE

static_assert(kArenaBytes == 101376u, "Stormglass v2e arena budget changed");
static_assert(kSamplesPerColumn == 52u, "Stormglass v2e projection bound changed");
static_assert(kMaxProjectionSamples == 16640u, "Stormglass v2e maximum sample count changed");
static_assert((128 - 8) * kFocal < 65536, "Stormglass v2e reciprocal bound changed");

constexpr std::array<uint16_t, kMaxDepth + 1u> makeDepthReciprocals() {
  std::array<uint16_t, kMaxDepth + 1u> values{};
  for (unsigned depth = kDepthStep; depth <= kMaxDepth; depth += kDepthStep)
    values[depth] = uint16_t(65536u / depth);
  return values;
}
constexpr auto kDepthReciprocal = makeDepthReciprocals();

enum Material : unsigned {
  Abyss = 0u, PolarWater = 1u, BlueLead = 2u, Swell = 3u,
  Ice = 4u, LitIce = 5u, Brash = 6u, Crevasse = 7u
};

struct Floe {
  int8_t side;
  uint8_t y;
  uint8_t offset;
  uint8_t rx;
  uint8_t ry;
  uint8_t lift;
};

// Eight separated floes leave a clear serpentine lead. Their shallow relief and
// gaps keep the route from reading as a continuous canyon wall.
constexpr Floe kFloes[] = {
  {-1,  6, 29, 18, 7, 26}, { 1, 22, 24, 15, 7, 23},
  {-1, 38, 34, 19, 8, 28}, { 1, 54, 27, 18, 7, 24},
  {-1, 70, 24, 16, 7, 27}, { 1, 86, 33, 20, 8, 25},
  {-1,102, 31, 17, 7, 29}, { 1,118, 26, 16, 6, 24}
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

// A slow, world-anchored lead bend with a second shallow shoulder that prevents
// a mechanically periodic left-right sway in the long route.
inline int centerlineQ8(uint32_t y_q8) {
  return 64 * 256 + sine(y_q8 * 2u + 8700u) * (7 * 256) / 32768 +
         sine(y_q8 * 3u + 15900u) * (2 * 256) / 32768;
}

constexpr SceneInfo kStormglassV2eInfo = {
  "stormglass-v2e", "POLAR LEAD", "Voxel polar ocean",
  "A low forward flight through a broken ice shelf with luminous aurora bands.",
  "DRIFT SPEED", "EYE HEIGHT",
  {"INK LEAD", "BLUE RIBBON", "ALPENGLOW CHANNEL"},
  kArenaBytes, kDefaultSeed
};

class StormglassV2e final : public Scene {
 public:
  const SceneInfo& info() const override { return kStormglassV2eInfo; }
  bool supportsParallelUpdate() const override { return true; }

  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    height_ = arena.array<uint8_t>(kHeightBytes);
    material_ = arena.array<uint8_t>(kMaterialBytes);
    image_ = arena.array<uint8_t>(kImageBytes);
    if (!height_ || !material_ || !image_ || arena.used() != kArenaBytes) return false;
    seed_ = seed ? seed : kDefaultSeed;
    preset_ = preset % kPresetCount;
    frame_ = 0;
    camera_y_q8_ = 0;
    camera_x_q8_ = uint32_t(centerlineQ8(camera_y_q8_)) & kWorldMaskQ8;
    camera_eye_ = 30;
    horizon_override_ = -1;
    horizon_ = kDefaultHorizon;
    buildWorld();
    buildSky();
    buildAurora();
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
    const unsigned speed = unsigned(unit(frame.params.x) * 255.0f + 0.5f);
    camera_y_q8_ = (camera_y_q8_ + 34u + speed * 94u / 255u) & kWorldMaskQ8;
    camera_x_q8_ = uint32_t(centerlineQ8(camera_y_q8_)) & kWorldMaskQ8;
    camera_eye_ = 23 + int(unit(frame.params.y) * 14.0f + 0.5f);
    const int before = centerlineQ8((camera_y_q8_ - 512u) & kWorldMaskQ8);
    const int after = centerlineQ8((camera_y_q8_ + 512u) & kWorldMaskQ8);
    const int slope_q8 = (after - before) / 4;
    yaw_ = uint32_t(std::max(-1650, std::min(1650, slope_q8 * 23)));
    ++frame_;
    buildAurora();
    project(frame.compute);
  }

  void setHorizonRow(int16_t row, const Parameters& parameters) override {
    horizon_override_ = row;
    const int next_horizon = effectiveHorizon(row);
    if (next_horizon != horizon_) {
      horizon_ = next_horizon;
      buildSky();
    }
    camera_eye_ = 23 + int(unit(parameters.y) * 14.0f + 0.5f);
    buildAurora();
    project(nullptr);
  }

  void renderSpan(int x, int y, int count, uint16_t* dst,
                  const RenderContext& render) const override {
    const uint8_t* source = image_ + unsigned(y) * unsigned(kWidth) + unsigned(x);
    const unsigned row = unsigned(y);
    for (int i = 0; i < count; ++i) {
      const unsigned code = source[i];
      if (code) {
        dst[i] = preset_ == 2u && code >= 137u ? alpenglowColor(code) : render.palette[code];
        continue;
      }
      const unsigned px = unsigned(x + i);
      unsigned sky = sky_code_[row];
      const unsigned top = aurora_top_[px];
      const unsigned bottom = aurora_bottom_[px];
      const unsigned upper_top = aurora_upper_top_[px];
      const unsigned upper_bottom = aurora_upper_bottom_[px];
      bool aurora_pixel = false;
      if (row >= upper_top && row <= upper_bottom) {
        const unsigned edge = std::min(row - upper_top, upper_bottom - row);
        const unsigned center = unsigned(std::abs(int(row) * 2 - int(upper_top + upper_bottom)));
        const unsigned strand = ((px * 13u + (frame_ >> 1)) & 31u);
        sky = unsigned(aurora_upper_code_[px]) + (edge < 2u ? 8u : 0u) +
              (center < 3u ? 25u : 0u) + (strand < 5u ? 18u : 0u);
        aurora_pixel = true;
      } else if (row >= top && row <= bottom) {
        const unsigned edge = std::min(row - top, bottom - row);
        const unsigned pulse = ((px * 5u + row * 3u + (frame_ >> 2)) & 15u);
        const unsigned center = unsigned(std::abs(int(row) * 2 - int(top + bottom)));
        const unsigned strand = ((px * 7u + (frame_ >> 1)) & 31u);
        sky = unsigned(aurora_code_[px]) + (edge < 3u ? 7u : 0u) +
              (center < 5u ? 25u : center < 12u ? 12u : 0u) +
              (strand < 5u ? 18u : 0u) + (pulse < 2u ? 8u : 0u);
        aurora_pixel = true;
      }
      if (aurora_pixel && preset_ == 0u)
        dst[i] = inkAuroraColor(sky);
      else if (aurora_pixel && preset_ == 2u)
        dst[i] = alpenglowColor(sky);
      else
        dst[i] = render.palette[std::min(255u, sky)];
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
  std::array<uint8_t, kWidth> aurora_top_{};
  std::array<uint8_t, kWidth> aurora_bottom_{};
  std::array<uint8_t, kWidth> aurora_code_{};
  std::array<uint8_t, kWidth> aurora_upper_top_{};
  std::array<uint8_t, kWidth> aurora_upper_bottom_{};
  std::array<uint8_t, kWidth> aurora_upper_code_{};
  uint32_t seed_ = kDefaultSeed;
  uint32_t frame_ = 0;
  uint32_t camera_x_q8_ = 0;
  uint32_t camera_y_q8_ = 0;
  uint32_t yaw_ = 0;
  unsigned preset_ = 0;
  int camera_eye_ = 30;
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

  static uint16_t alpenglowColor(unsigned code) {
    const unsigned level = std::min(255u, code);
    return rgb565(100u + level * 155u / 255u,
                   8u + level * 164u / 255u,
                   4u + level * 70u / 255u);
  }

  static uint16_t inkAuroraColor(unsigned code) {
    const unsigned level = std::min(255u, code);
    return rgb565(4u + level * 54u / 255u,
                  20u + level * 90u / 255u,
                  65u + level * 190u / 255u);
  }

  void buildWorld() {
    std::memset(material_, 0, kMaterialBytes);
    for (unsigned y = 0; y < kMapSide; ++y) {
      const int route_x = (centerlineQ8(y * 256u) >> 8) & 127;
      for (unsigned x = 0; x < kMapSide; ++x) {
        const unsigned index = y * kMapSide + x;
        const uint32_t noise = cellNoise(seed_ ^ (preset_ * 0x27d4eb2du), x, y);
        const unsigned phase = preset_ * 7900u;
        const int wave_a = sine(x * 1030u + y * 730u + phase + (seed_ & 0xffffu)) / 4600;
        const int wave_b = sine(0u - x * 680u + y * 1510u + (seed_ >> 8) + phase) / 9200;
        const int wave_c = sine(x * 480u + y * 2180u + (seed_ >> 3)) / 14500;
        const int cross = std::abs(wrappedDelta(int(x), route_x));

        int h = 11 + wave_a + wave_b + wave_c + int((noise >> 12) & 1u);
        if (cross <= 4) h -= 5;
        else if (cross <= 8) h -= 3;
        else if (cross <= 12) h += 2;
        h = std::max(3, std::min(25, h));

        unsigned mat;
        if (h <= 6) mat = Abyss;
        else if (h <= 10) mat = PolarWater;
        else if (h <= 15) mat = BlueLead;
        else mat = Swell;
        const bool glint = wave_a > 3 && wave_b > 0 && ((noise >> 18) & 3u) != 0u;
        if (h >= 16 && glint) mat = Brash;

        // Large thin elliptical plates, offset in a staggered rhythm. Their
        // block-stepped rims catch the projection while this protected channel
        // keeps the camera route collision-free at every altitude preset.
        if (cross >= 9) {
          for (unsigned f = 0; f < sizeof(kFloes) / sizeof(kFloes[0]); ++f) {
            const Floe& floe = kFloes[f];
            const int center_y = int(floe.y);
            const int center_x = ((centerlineQ8(unsigned(center_y) * 256u) >> 8) +
                                  128 + int(floe.side) *
                                  (int(floe.offset) + int(preset_ == 1u ? 3 : 0))) & 127;
            const int dx = wrappedDelta(int(x), center_x);
            const int dy = wrappedDelta(int(y), center_y);
            const int adx = std::abs(dx), ady = std::abs(dy);
            if (ady > floe.ry) continue;
            const int taper = int(floe.rx) * (int(floe.ry) - ady) / int(floe.ry);
            const int ragged = int((cellNoise(seed_, x / 2u, y / 2u) >> 30) & 3u) - 1;
            if (adx > taper + ragged) continue;

            const int rim = std::max(0, taper - adx);
            const int tier = (adx / 4 + ady / 5 + int((noise >> 24) & 3u)) & 3;
            const int floe_height = int(floe.lift) + tier * 2 - (rim < 2 ? 3 : 0);
            if (floe_height > h) h = floe_height;
            if (rim < 2 || ((dx * 3 + dy * 5 + int(noise & 7u)) & 15) < 2)
              mat = (rim < 2) ? Brash : Crevasse;
            else
              mat = (tier == 0 || preset_ == 0u) ? LitIce : Ice;
          }
        }

        height_[index] = uint8_t(std::max(0, std::min(63, h)));
        storeMaterial(index, mat);
      }
    }
  }

  void buildSky() {
    for (unsigned y = 0; y < kHeight; ++y) {
      const unsigned rise = y * 52u / unsigned(std::max(1, horizon_));
      unsigned base = 5u + rise;
      if (preset_ == 2u) base += 5u;
      sky_code_[y] = uint8_t(std::min(74u, base));
    }
  }

  void buildAurora() {
    const int lift = preset_ == 0u ? 27 : preset_ == 1u ? 32 : 29;
    const int thickness = preset_ == 0u ? 24 : preset_ == 1u ? 30 : 28;
    for (unsigned x = 0; x < unsigned(kWidth); ++x) {
      const uint32_t phase = x * 170u + frame_ * 101u + seed_;
      const int broad = sine(phase) / 3500;
      const int fold = sine(phase * 2u + 4000u) / 7000;
      const int center = horizon_ - lift + broad + fold;
      const int taper = std::abs(int(x) - kWidth / 2) / 54;
      aurora_top_[x] = uint8_t(std::max(0, center - thickness / 2 - taper));
      aurora_bottom_[x] = uint8_t(std::max(0, std::min(horizon_ - 2,
          center + thickness / 2 - taper)));
      const unsigned base = preset_ == 0u ? 76u : preset_ == 1u ? 121u : 135u;
      aurora_code_[x] = uint8_t(base + ((cellNoise(seed_, x / 8u, frame_ / 5u) >> 28) & 7u));

      const int upper_center = center - 17 + sine(phase * 3u + 9000u) / 14000;
      const int upper_thickness = preset_ == 2u ? 9 : 7;
      const int upper_taper = std::abs(int(x) - kWidth / 2) / 80;
      aurora_upper_top_[x] = uint8_t(std::max(0, upper_center - upper_thickness / 2 - upper_taper));
      aurora_upper_bottom_[x] = uint8_t(std::max(0, std::min(horizon_ - 3,
          upper_center + upper_thickness / 2 - upper_taper)));
      const unsigned upper_base = preset_ == 0u ? 112u : preset_ == 1u ? 158u : 171u;
      aurora_upper_code_[x] = uint8_t(upper_base +
          ((cellNoise(seed_ ^ 0x7f4a7c15u, x / 5u, frame_ / 3u) >> 27) & 7u));
    }
  }

  int materialCode(unsigned material, int h, int light,
                   unsigned wx, unsigned wy) const {
    int base = 0;
    switch (material) {
      case Abyss: base = 39 + h * 2; break;
      case PolarWater: base = 59 + h * 2; break;
      case BlueLead: base = 76 + h * 2; break;
      case Swell: base = 94 + h * 2; break;
      case Ice: base = 137 + h; break;
      case LitIce: base = 167 + h; break;
      case Brash: base = 188 + int((wx + wy + (frame_ >> 2)) & 7u) * 2; break;
      case Crevasse: base = 82 + (h & 7); break;
      default: base = 70 + h; break;
    }
    if (preset_ == 1u && material <= BlueLead) base += 8;
    if (preset_ == 2u && material >= Ice) base -= 9;
    const unsigned detail = (wx * 11u + wy * 9u + (frame_ >> 3)) & 7u;
    base += light + int(detail >> 2);
    if ((material == Brash || material == LitIce) &&
        ((frame_ + wx * 5u + wy * 3u) & 31u) < 3u) base += 7;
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
          const int slope = std::max(-8, std::min(8, (h - h_x) + (h - h_y) / 2));
          const int light = std::max(-12, std::min(12, slope * 2 + 1));
          int code = materialCode(mat, h, light, wx, wy);
          const int fog = std::max(0, int(depth) - 124) * 2;
          code += (72 - code) * std::min(176, fog) / 256;
          if (std::abs(h - previous_h) >= 8 && mat >= Ice && mat <= Brash)
            code = std::min(246, code + 9);
          const uint8_t body = uint8_t(std::max(1, std::min(255, code)));
          int y = ceiling - 1;
          for (; y >= top; --y) {
            uint8_t row_code = body;
            if (y == top) row_code = uint8_t(std::min(255, int(body) + (mat == Brash ? 13 : 8)));
            else if (mat <= Swell) {
              const unsigned shimmer = (unsigned(y) * 5u + wx * 3u + wy * 7u + (frame_ >> 2)) & 31u;
              if (shimmer < 3u) row_code = uint8_t(std::min(255, int(body) + 9));
              else if (shimmer > 28u) row_code = uint8_t(std::max(1, int(body) - 4));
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
    if (!compute) {
      projectColumns(0, kWidth);
    } else {
      struct Job { StormglassV2e* scene; } job{this};
      compute->forRows(unsigned(kWidth), [](void* context, unsigned begin, unsigned end) {
        static_cast<Job*>(context)->scene->projectColumns(begin, end);
      }, &job);
    }
  }
};

static_assert(sizeof(StormglassV2e) < 4096u, "Stormglass v2e scene object unexpectedly large");

} // namespace

Scene* makeStormglassV2e() { return new (std::nothrow) StormglassV2e; }

}} // namespace visions::population
