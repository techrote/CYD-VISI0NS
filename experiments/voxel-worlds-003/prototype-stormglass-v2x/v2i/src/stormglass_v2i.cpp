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
constexpr unsigned kMaxDepth = 192u;
constexpr unsigned kDepthStep = 4u;
constexpr unsigned kSamplesPerColumn = kMaxDepth / kDepthStep;
constexpr unsigned kMaxProjectionSamples = unsigned(kWidth) * kSamplesPerColumn;
constexpr unsigned kWorldMaskQ8 = 0x7fffu;
constexpr int kFocal = 184;
constexpr int kHorizontalFocal = 141;
constexpr int kDefaultHorizon = 88;
constexpr uint32_t kDefaultSeed = 0x53544749u; // STGI
constexpr int kCleftY = 50;
constexpr int kCleftNotchTop = 26;

static_assert(kArenaBytes == 101376u, "Stormglass v2i arena budget changed");
static_assert(kSamplesPerColumn == 48u, "Stormglass v2i sample count changed");
static_assert(kMaxProjectionSamples == 15360u, "Stormglass v2i maximum projection work changed");
static_assert((128 - 8) * kFocal < 65536, "Stormglass v2i reciprocal bound changed");

constexpr std::array<uint16_t, kMaxDepth + 1u> makeDepthReciprocals() {
  std::array<uint16_t, kMaxDepth + 1u> values{};
  for (unsigned depth = kDepthStep; depth <= kMaxDepth; depth += kDepthStep)
    values[depth] = uint16_t(65536u / depth);
  return values;
}
constexpr auto kDepthReciprocal = makeDepthReciprocals();

enum Material : unsigned {
  DeepWater = 0u, SlateWater = 1u, Current = 2u, Foam = 3u,
  Shore = 4u, Basalt = 5u, BasaltShadow = 6u, LitStrata = 7u,
  Fissure = 8u, GlassSeam = 9u, CleftShadow = 10u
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

// Even harmonics tile the 128-cell map. The wider bend sweeps the coast through
// the flight path without breaking the modest yaw range of the column caster.
inline int centerlineQ8(uint32_t y_q8) {
  return 64 * 256 + sine(y_q8 * 2u + 4200u) * (13 * 256) / 32768 +
         sine(y_q8 * 4u + 18300u) * (5 * 256) / 32768 +
         sine(y_q8 * 6u + 8700u) * (2 * 256) / 32768;
}

constexpr SceneInfo kStormglassV2iInfo = {
  "stormglass-v2i", "THUNDERHEAD CLIFFS", "Voxel coast storm flight",
  "A low flight along stratified basalt cliffs toward a lightning-split cleft.",
  "FLIGHT PACE", "EYE HEIGHT",
  {"BLACK BASALT", "CLEFT FLASH", "EMBER SQUALL"},
  kArenaBytes, kDefaultSeed
};

class StormglassV2i final : public Scene {
 public:
  const SceneInfo& info() const override { return kStormglassV2iInfo; }
  bool supportsParallelUpdate() const override { return true; }

  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    height_ = arena.array<uint8_t>(kHeightBytes);
    material_ = arena.array<uint8_t>(kMaterialBytes);
    image_ = arena.array<uint8_t>(kImageBytes);
    if (!height_ || !material_ || !image_ || arena.used() != kArenaBytes)
      return false;
    seed_ = seed ? seed : kDefaultSeed;
    preset_ = preset % kPresetCount;
    frame_ = 0;
    camera_y_q8_ = 0;
    camera_x_q8_ = uint32_t(centerlineQ8(camera_y_q8_)) & kWorldMaskQ8;
    camera_eye_ = 27;
    horizon_ = kDefaultHorizon;
    horizon_override_ = -1;
    cleft_x_ = (centerlineQ8(unsigned(kCleftY) * 256u) >> 8) & 127;
    buildWorld();
    updateLightning();
    buildSky();
    project(nullptr);
    return !arena.failed();
  }

  void update(const FrameContext& frame) override {
    horizon_override_ = frame.horizon_row;
    const int next_horizon = effectiveHorizon(frame.horizon_row);
    if (next_horizon != horizon_) horizon_ = next_horizon;
    const unsigned speed = unsigned(unit(frame.params.x) * 255.0f + 0.5f);
    camera_y_q8_ = (camera_y_q8_ + 32u + speed * 88u / 255u) & kWorldMaskQ8;
    camera_x_q8_ = uint32_t(centerlineQ8(camera_y_q8_)) & kWorldMaskQ8;
    camera_eye_ = 22 + int(unit(frame.params.y) * 16.0f + 0.5f);
    const int before = centerlineQ8((camera_y_q8_ - 512u) & kWorldMaskQ8);
    const int after = centerlineQ8((camera_y_q8_ + 512u) & kWorldMaskQ8);
    const int slope_q8 = (after - before) / 4;
    yaw_ = uint32_t(std::max(-2200, std::min(2200, slope_q8 * 25)));
    ++frame_;
    updateLightning();
    buildSky();
    project(frame.compute);
  }

  void setHorizonRow(int16_t row, const Parameters& parameters) override {
    horizon_override_ = row;
    horizon_ = effectiveHorizon(row);
    camera_eye_ = 22 + int(unit(parameters.y) * 16.0f + 0.5f);
    updateLightning();
    buildSky();
    project(nullptr);
  }

  void renderSpan(int x, int y, int count, uint16_t* dst,
                  const RenderContext& render) const override {
    const uint8_t* source = image_ + unsigned(y) * unsigned(kWidth) + unsigned(x);
    const unsigned row = unsigned(y);
    for (int i = 0; i < count; ++i) {
      const unsigned code = source[i];
      if (code) {
        dst[i] = render.palette[code];
        continue;
      }
      const unsigned px = unsigned(x + i);
      unsigned sky = sky_code_[row];
      if (row >= storm_top_[px] && row <= storm_bottom_[px])
        sky = storm_code_[px];
      if (row >= shelf_top_[px] && row <= shelf_bottom_[px])
        sky = shelf_code_[px];
      if (row >= lightning_top_[px] && row <= lightning_bottom_[px])
        sky = lightning_code_[px];
      dst[i] = render.palette[std::min(255u, sky)];
    }
  }

  uint64_t stateHash() const override {
    uint64_t hash = hashBytes(height_, kHeightBytes);
    hash = hashBytes(material_, kMaterialBytes, hash);
    hash = hashBytes(image_, kImageBytes, hash);
    hash = hashBytes(sky_code_.data(), sky_code_.size(), hash);
    hash = hashBytes(storm_top_.data(), storm_top_.size(), hash);
    hash = hashBytes(storm_bottom_.data(), storm_bottom_.size(), hash);
    hash = hashBytes(storm_code_.data(), storm_code_.size(), hash);
    hash = hashBytes(shelf_top_.data(), shelf_top_.size(), hash);
    hash = hashBytes(shelf_bottom_.data(), shelf_bottom_.size(), hash);
    hash = hashBytes(shelf_code_.data(), shelf_code_.size(), hash);
    hash = hashBytes(lightning_top_.data(), lightning_top_.size(), hash);
    hash = hashBytes(lightning_bottom_.data(), lightning_bottom_.size(), hash);
    hash = hashBytes(lightning_code_.data(), lightning_code_.size(), hash);
    hash = hashWord(hash, seed_);
    hash = hashWord(hash, preset_);
    hash = hashWord(hash, frame_);
    hash = hashWord(hash, camera_x_q8_);
    hash = hashWord(hash, camera_y_q8_);
    hash = hashWord(hash, yaw_);
    hash = hashWord(hash, lightning_phase_);
    hash = hashWord(hash, uint32_t(camera_eye_));
    hash = hashWord(hash, uint32_t(horizon_));
    hash = hashWord(hash, uint32_t(cleft_screen_x_));
    hash = hashWord(hash, uint32_t(cleft_screen_y_));
    return hashWord(hash, uint32_t(horizon_override_));
  }

 private:
  uint8_t* height_ = nullptr;
  uint8_t* material_ = nullptr;
  uint8_t* image_ = nullptr;
  std::array<uint8_t, kHeight> sky_code_{};
  std::array<uint8_t, kWidth> storm_top_{};
  std::array<uint8_t, kWidth> storm_bottom_{};
  std::array<uint8_t, kWidth> storm_code_{};
  std::array<uint8_t, kWidth> shelf_top_{};
  std::array<uint8_t, kWidth> shelf_bottom_{};
  std::array<uint8_t, kWidth> shelf_code_{};
  std::array<uint8_t, kWidth> lightning_top_{};
  std::array<uint8_t, kWidth> lightning_bottom_{};
  std::array<uint8_t, kWidth> lightning_code_{};
  uint32_t seed_ = kDefaultSeed;
  uint32_t frame_ = 0;
  uint32_t camera_x_q8_ = 0;
  uint32_t camera_y_q8_ = 0;
  uint32_t yaw_ = 0;
  uint32_t lightning_phase_ = 0;
  unsigned preset_ = 0;
  int camera_eye_ = 27;
  int horizon_ = kDefaultHorizon;
  int horizon_override_ = -1;
  int cleft_x_ = 0;
  int cleft_screen_x_ = -1000;
  int cleft_screen_y_ = -1000;
  int cleft_forward_ = 0;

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
      const int route_x = (centerlineQ8(y * 256u) >> 8) & 127;
      const int route_bend = sine(y * 1379u + 4300u) / 8200;
      const unsigned phase = preset_ * 3970u;
      for (unsigned x = 0; x < kMapSide; ++x) {
        const unsigned index = y * kMapSide + x;
        const uint32_t noise = cellNoise(seed_ ^ (preset_ * 0x27d4eb2du), x, y);
        const int delta = wrappedDelta(int(x), route_x);
        const int cross = std::abs(delta);
        const int wave_a = sine(x * 1193u + y * 613u + phase + (seed_ & 0xffffu)) / 8700;
        const int wave_b = sine(0u - x * 457u + y * 991u + (seed_ >> 7) + phase) / 11200;
        const int wave_c = sine(x * 1871u - y * 1421u + (seed_ >> 3)) / 16800;
        const int shoreline = 17 + route_bend + sine(y * 251u + (delta < 0 ? 0u : 7500u)) / 5700;
        int h = 8 + wave_a / 2 + wave_b / 2 + wave_c + int((noise >> 13) & 1u);
        unsigned mat = h < 7 ? DeepWater : SlateWater;

        if (cross <= shoreline - 3) {
          // The trough is dark, with a narrow broken foam seam against the cliffs.
          h = std::max(4, std::min(15, h - (cross < 7 ? 2 : 0)));
          if (cross >= shoreline - 5 && ((y * 5u + x * 3u + (frame_ >> 2)) & 15u) < 4u)
            mat = Foam;
          else if ((wave_a + wave_b > 2) && ((noise >> 22) & 7u) < 2u)
            mat = Current;
        } else {
          // A moving fault line makes the wall trace diagonal, but the face is
          // quantised into broad basalt strata instead of noisy per-cell relief.
          int rise = cross - (shoreline - 3);
          int terrace = 16 + rise * 8 + ((delta < 0) ? route_bend : -route_bend) * 3;
          terrace += int((noise >> 28) & 3u) - 1;
          terrace = (terrace / 4) * 4;
          h = std::max(h, std::min(82, terrace));
          const int fracture = (cross * 3 + int(y) * 5 + int((noise >> 17) & 15u) + int(seed_ >> 9)) & 31;
          if (rise <= 2) mat = Shore;
          else if (fracture < 2 && rise > 4) {
            mat = Fissure;
            h = std::max(20, h - 8);
          } else if (((h / 4 + int(y / 5u) + int((noise >> 24) & 1u)) & 3) == 0)
            mat = LitStrata;
          else if (((delta < 0 ? 1 : 0) ^ int((y / 13u) & 1u)) != 0)
            mat = BasaltShadow;
          else mat = Basalt;

          // Beyond the sharp face, the cliff top steps back into a dark plateau.
          if (rise > 13) {
            h = std::max(62, std::min(80, h - (rise - 13) / 3));
            if (((x + y * 3u + (noise >> 26)) & 15u) == 0u) mat = Fissure;
          }
        }

        // A single transverse headland ahead has a deep notch through its crest.
        // It gives the lightning a grounded endpoint and frames the route's scale.
        const int cleft_depth = std::abs(wrappedDelta(int(y), kCleftY));
        if (cleft_depth <= 5) {
          const int cleft_center = (route_x + sine(unsigned(cleft_depth) * 2300u) / 4600) & 127;
          const int notch = std::abs(wrappedDelta(int(x), cleft_center)) + int((noise >> 20) & 1u);
          if (notch <= 12) {
            h = std::max(h, 14 + (12 - notch));
            mat = CleftShadow;
          } else {
            const int crest_wave = sine(x * 1031u + y * 1997u + seed_) / 3900;
            const int crest = 94 - cleft_depth * 3 - std::min(22, (notch - 5) / 2) + crest_wave;
            h = std::max(h, crest);
            if (notch <= 9 && cleft_depth < 4 && ((x + y) & 3u) != 0u) mat = GlassSeam;
            else if (((notch + cleft_depth + int((noise >> 26) & 3u)) & 3) == 0)
              mat = LitStrata;
            else mat = Basalt;
          }
        }

        height_[index] = uint8_t(std::max(0, std::min(99, h)));
        storeMaterial(index, mat);
      }
    }
  }

  void buildSky() {
    for (unsigned y = 0; y < kHeight; ++y) {
      const unsigned rise = y * 34u / unsigned(std::max(1, horizon_));
      sky_code_[y] = uint8_t(std::min(54u, 5u + rise));
    }
    for (unsigned x = 0; x < unsigned(kWidth); ++x) {
      const uint32_t phase = x * 109u + frame_ * 17u + seed_;
      const int broad = sine(phase) / 2300;
      const int grain = int((cellNoise(seed_ ^ (frame_ >> 3), x / 7u, 0u) >> 28) & 3u) - 1;
      const int storm_top = std::max(0, horizon_ - 43 + broad + grain * 2);
      storm_top_[x] = uint8_t(storm_top);
      storm_bottom_[x] = uint8_t(std::max(0, horizon_ - 2));
      const unsigned storm_base = preset_ == 0u ? 46u : preset_ == 1u ? 53u : 43u;
      storm_code_[x] = uint8_t(storm_base + ((cellNoise(seed_, x / 9u, frame_ / 4u) >> 25) & 7u));

      const int shelf_center = horizon_ - 27 + sine(phase * 2u + 13000u) / 5900;
      const int shelf_half = preset_ == 1u ? 5 : 6;
      shelf_top_[x] = uint8_t(std::max(0, shelf_center - shelf_half));
      shelf_bottom_[x] = uint8_t(std::max(0, std::min(horizon_ - 3, shelf_center + shelf_half)));
      const unsigned shelf_base = preset_ == 0u ? 66u : preset_ == 1u ? 76u : 58u;
      shelf_code_[x] = uint8_t(shelf_base + ((cellNoise(seed_ ^ 0xa511e9b3u, x / 5u, frame_ / 7u) >> 27) & 7u));
    }
  }

  void projectCleft() {
    const int camera_x = int((camera_x_q8_ >> 8) & 127u);
    const int camera_y = int((camera_y_q8_ >> 8) & 127u);
    const int delta_x = wrappedDelta(cleft_x_, camera_x);
    const int delta_y = wrappedDelta(kCleftY, camera_y);
    const int yaw_s = sine(yaw_);
    const int yaw_c = sine(yaw_ + 16384u);
    const int forward = (delta_x * yaw_s + delta_y * yaw_c) / 32768;
    const int lateral = (-delta_x * yaw_c + delta_y * yaw_s) / 32768;
    cleft_forward_ = forward;
    cleft_screen_x_ = -1000;
    cleft_screen_y_ = -1000;
    if (forward < 6 || forward > 110) return;
    cleft_screen_x_ = kWidth / 2 + lateral * kHorizontalFocal / forward;
    // Projection depth advances four units per world cell; vertical scale must
    // use the same depth convention as projectColumns (4 * 2 in the divisor).
    cleft_screen_y_ = horizon_ + (camera_eye_ - kCleftNotchTop) * kFocal / (forward * 8);
  }

  void markLightningPixel(int x, int y, unsigned brightness) {
    if (unsigned(x) >= unsigned(kWidth) || y < 0 || y >= horizon_ + 2) return;
    const unsigned ux = unsigned(x);
    const uint8_t top = uint8_t(std::max(0, y - 1));
    const uint8_t bottom = uint8_t(std::min(kHeight - 1, y + 1));
    lightning_top_[ux] = std::min(lightning_top_[ux], top);
    lightning_bottom_[ux] = std::max(lightning_bottom_[ux], bottom);
    lightning_code_[ux] = uint8_t(std::min(250u, brightness));
  }

  void buildLightningOverlay() {
    lightning_top_.fill(255u);
    lightning_bottom_.fill(0u);
    lightning_code_.fill(0u);
    projectCleft();
    const unsigned pulse = (frame_ + preset_ * 20u) % 60u;
    if (cleft_screen_x_ < 0 || cleft_screen_x_ >= kWidth ||
        cleft_screen_y_ < 0 || cleft_screen_y_ >= horizon_ + 2 || pulse >= 20u) return;

    // Forked lightning strikes the low central throat rather than the high
    // shoulders or drifting independently over the image. The four-segment
    // trunk is deterministic and capped at
    // 240 raster steps; two short branches share a further 88-step budget.
    const int target_x = cleft_screen_x_;
    const int target_y = cleft_screen_y_;
    const int shelf_y = std::max(3, horizon_ - 51 + sine(lightning_phase_ + 9300u) / 4800);
    const int source_x = std::max(10, std::min(kWidth - 11,
      kWidth / 2 + sine(lightning_phase_ + 7100u) / 1250));
    const int x1 = source_x + (target_x - source_x) / 3 + sine(lightning_phase_ + 5000u) / 3300;
    const int y1 = shelf_y + (target_y - shelf_y) / 3;
    const int x2 = source_x + (target_x - source_x) * 2 / 3 + sine(lightning_phase_ + 19000u) / 3400;
    const int y2 = shelf_y + (target_y - shelf_y) * 2 / 3;
    unsigned budget = 328u;
    const unsigned glow = pulse < 12u ? 250u : 208u;
    drawBoltSegment(source_x, shelf_y, x1, y1, glow, budget);
    drawBoltSegment(x1, y1, x2, y2, glow, budget);
    drawBoltSegment(x2, y2, target_x, target_y, glow, budget);
    if (budget > 0u) {
      const int branch1_x = x1 + (x1 < target_x ? -1 : 1) * 21;
      const int branch1_y = y1 - 13;
      drawBoltSegment(x1, y1, branch1_x, branch1_y, glow - 20u, budget);
    }
    if (budget > 0u) {
      const int branch2_x = x2 + (x2 < target_x ? 1 : -1) * 17;
      const int branch2_y = y2 - 11;
      drawBoltSegment(x2, y2, branch2_x, branch2_y, glow - 16u, budget);
    }
    for (int offset = -2; offset <= 2; ++offset)
      markLightningPixel(target_x + offset, target_y, glow);
  }

  void drawBoltSegment(int x0, int y0, int x1, int y1,
                       unsigned brightness, unsigned& budget) {
    int dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int error = dx + dy;
    while (budget && (x0 != x1 || y0 != y1)) {
      markLightningPixel(x0, y0, brightness);
      --budget;
      const int twice = 2 * error;
      if (twice >= dy) { error += dy; x0 += sx; }
      if (twice <= dx) { error += dx; y0 += sy; }
    }
    if (budget) {
      markLightningPixel(x1, y1, brightness);
      --budget;
    }
  }

  void updateLightning() {
    const unsigned drift = preset_ == 0u ? 113u : preset_ == 1u ? 151u : 89u;
    lightning_phase_ = frame_ * drift + seed_ + preset_ * 4096u;
    buildLightningOverlay();
  }

  int materialCode(unsigned material, int h, int light,
                   unsigned wx, unsigned wy) const {
    int base = 0;
    switch (material) {
      case DeepWater: base = 28 + h * 2; break;
      case SlateWater: base = 48 + h * 2; break;
      case Current: base = 72 + h * 2; break;
      case Foam: base = 188 + int((wx + wy + (frame_ >> 2)) & 7u) * 2; break;
      case Shore: base = 77 + (h & 15); break;
      case Basalt: base = 93 + (h & 23); break;
      case BasaltShadow: base = 69 + (h & 15); break;
      case LitStrata: base = 131 + (h & 23); break;
      case Fissure: base = 54 + (h & 7); break;
      case GlassSeam: base = 188 + int((frame_ >> 2) & 7u) * 2; break;
      case CleftShadow: base = 45 + (h & 11); break;
      default: base = 78 + h; break;
    }
    if (preset_ == 1u && material >= Shore) base += 9;
    if (preset_ == 2u && material >= Shore && material <= Fissure) base -= 10;
    if (preset_ == 2u && material <= Current) base += 6;
    const unsigned grain = (wx * 13u + wy * 5u + (frame_ >> 3)) & 7u;
    base += light + int(grain >> 2);
    if ((material == Foam || material == LitStrata) &&
        ((frame_ + wx * 3u + wy * 5u) & 31u) < 3u) base += 9;
    return std::max(1, std::min(248, base));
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
        const int h = height_[index] & 0x7fu;
        const unsigned mat = loadMaterial(index);
        const int top = std::max(0, std::min(kHeight - 1,
          horizon_ + divideByScaledDepth((camera_eye_ - h) * kFocal, depth)));
        if (top < ceiling) {
          const int h_x = height_[wy * kMapSide + ((wx + 1u) & 127u)] & 0x7f;
          const int h_y = height_[((wy + 1u) & 127u) * kMapSide + wx] & 0x7f;
          const int slope = std::max(-8, std::min(8, (h - h_x) + (h - h_y) / 2));
          const int light = std::max(-12, std::min(12, slope * 2 + 1));
          int code = materialCode(mat, h, light, wx, wy);
          const int fog = std::max(0, int(depth) - 112) * 2;
          code += (72 - code) * std::min(178, fog) / 256;
          if (std::abs(h - previous_h) >= 8 && mat >= Basalt && mat <= LitStrata)
            code = std::min(247, code + 11);
          const uint8_t body = uint8_t(std::max(1, std::min(255, code)));
          int y = ceiling - 1;
          for (; y >= top; --y) {
            uint8_t row_code = body;
            if (y == top) row_code = uint8_t(std::min(255, int(body) + (mat == Foam ? 13 : 8)));
            else if (mat <= Current) {
              const unsigned glint = (unsigned(y) * 5u + wx * 7u + wy * 3u + (frame_ >> 2)) & 31u;
              if (glint < 3u) row_code = uint8_t(std::min(255, int(body) + 9));
              else if (glint > 28u) row_code = uint8_t(std::max(1, int(body) - 4));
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
      struct Job { StormglassV2i* scene; } job{this};
      compute->forRows(unsigned(kWidth), [](void* context, unsigned begin, unsigned end) {
        static_cast<Job*>(context)->scene->projectColumns(begin, end);
      }, &job);
    }
  }
};

static_assert(sizeof(StormglassV2i) < 4096u, "Stormglass v2i scene object unexpectedly large");

} // namespace

Scene* makeStormglassV2i() { return new (std::nothrow) StormglassV2i; }

}} // namespace visions::population

