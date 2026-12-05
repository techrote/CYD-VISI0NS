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
constexpr unsigned kStateBytes = kHeightBytes + kMaterialBytes + kImageBytes;
constexpr unsigned kMaxDepth = 224u;
constexpr unsigned kDepthStep = 4u;
constexpr unsigned kSamplesPerColumn = kMaxDepth / kDepthStep;
constexpr unsigned kWorldMaskQ8 = 0x7fffu;
constexpr int kFocal = 184;
constexpr int kDefaultHorizon = 86;
constexpr uint32_t kDefaultSeed = 0x53544734u; // STG4

static_assert(kStateBytes == 101376u, "Stormglass v2d arena budget changed");
static_assert(kSamplesPerColumn == 56u, "Stormglass v2d projection bound changed");
static_assert((128 - 8) * kFocal < 65536, "Stormglass v2d reciprocal bound changed");

constexpr std::array<uint16_t, kMaxDepth + 1u> makeDepthReciprocals() {
  std::array<uint16_t, kMaxDepth + 1u> values{};
  for (unsigned depth = kDepthStep; depth <= kMaxDepth; depth += kDepthStep)
    values[depth] = uint16_t(65536u / depth);
  return values;
}
constexpr auto kDepthReciprocal = makeDepthReciprocals();

enum Material : unsigned {
  DeepWater = 0u, BlueWater = 1u, CrossSwell = 2u, GlassCrest = 3u,
  FoamLine = 4u, Shoal = 5u, SaltBeach = 6u, Basalt = 7u,
  BasaltShadow = 8u, LitSpire = 9u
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

// A gentle, exactly periodic S-curve threads the island groups without a
// seam snap. Even harmonics repeat at the 128-cell map boundary.
inline int centerlineQ8(uint32_t y_q8) {
  return 64 * 256 + sine(y_q8 * 2u + 4100u) * (8 * 256) / 32768 +
         sine(y_q8 * 4u + 9600u) * (2 * 256) / 32768;
}

constexpr SceneInfo kStormglassV2dInfo = {
  "stormglass-v2d", "TIDAL CATHEDRAL", "Basalt-stack ocean flythrough",
  "A low S-curve flight between offshore basalt stacks, shoals and foam ribbons.",
  "FLIGHT PACE", "EYE HEIGHT",
  {"CATHEDRAL DAWN", "BLUE VAULT", "GREEN TIDE"},
  kStateBytes, kDefaultSeed
};

class StormglassV2d final : public Scene {
 public:
  const SceneInfo& info() const override { return kStormglassV2dInfo; }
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
    camera_eye_ = 27;
    horizon_override_ = -1;
    horizon_ = kDefaultHorizon;
    buildWorld();
    buildSky();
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
    camera_y_q8_ = (camera_y_q8_ + 30u + speed * 92u / 255u) & kWorldMaskQ8;
    camera_x_q8_ = uint32_t(centerlineQ8(camera_y_q8_)) & kWorldMaskQ8;
    camera_eye_ = 18 + int(unit(frame.params.y) * 20.0f + 0.5f);
    const int before = centerlineQ8((camera_y_q8_ - 512u) & kWorldMaskQ8);
    const int after = centerlineQ8((camera_y_q8_ + 512u) & kWorldMaskQ8);
    const int slope_q8 = (after - before) / 4;
    yaw_ = uint32_t(std::max(-1800, std::min(1800, slope_q8 * 25)));
    ++frame_;
    project(frame.compute);
  }

  void setHorizonRow(int16_t row, const Parameters& parameters) override {
    horizon_override_ = row;
    const int next_horizon = effectiveHorizon(row);
    if (next_horizon != horizon_) {
      horizon_ = next_horizon;
      buildSky();
    }
    camera_eye_ = 18 + int(unit(parameters.y) * 20.0f + 0.5f);
    project(nullptr);
  }

  void renderSpan(int x, int y, int count, uint16_t* dst,
                  const RenderContext& render) const override {
    const uint8_t* source = image_ + unsigned(y) * unsigned(kWidth) + unsigned(x);
    const int sun_dy = y - sun_y_;
    const bool sun_row = std::abs(sun_dy) <= 30;
    for (int i = 0; i < count; ++i) {
      const unsigned code = source[i];
      if (code) {
        dst[i] = render.palette[code];
        continue;
      }
      const int px = x + i;
      unsigned sky = sky_code_[unsigned(y)];
      if (unsigned(y) >= cloud_top_[unsigned(px)] &&
          unsigned(y) <= cloud_bottom_[unsigned(px)])
        sky = cloud_code_[unsigned(px)];
      if (sun_row) {
        const int dx = px - sun_x_;
        const int d2 = dx * dx + sun_dy * sun_dy;
        if (d2 < 36) {
          dst[i] = rgb565(255, 239, 196);
          continue;
        }
        if (d2 < 121) {
          dst[i] = rgb565(255, 166, 76);
          continue;
        }
        if (d2 < 900) {
          const uint16_t base = render.palette[sky];
          const unsigned glow = unsigned(900 - d2) * 72u / 779u;
          const unsigned r = ((base >> 11) & 31u) * 255u / 31u;
          const unsigned g = ((base >> 5) & 63u) * 255u / 63u;
          const unsigned b = (base & 31u) * 255u / 31u;
          dst[i] = rgb565((r * (255u - glow) + 255u * glow) / 255u,
                          (g * (255u - glow) + 154u * glow) / 255u,
                          (b * (255u - glow) + 64u * glow) / 255u);
          continue;
        }
      }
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
  int camera_eye_ = 27;
  int horizon_ = kDefaultHorizon;
  int horizon_override_ = -1;
  int sun_x_ = 160;
  int sun_y_ = kDefaultHorizon - 7;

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
    // Seven staggered stacks form long lateral sightlines and repeating
    // cathedral-like gaps. They alternate around, but never cross, the S-lane.
    static constexpr int stack_y[7] = {8, 26, 44, 63, 82, 101, 120};
    static constexpr int lateral[7] = {-26, 29, -35, 24, -31, 36, -25};
    static constexpr int radius_x[7] = {8, 7, 10, 8, 9, 7, 9};
    static constexpr int radius_y[7] = {6, 8, 7, 9, 6, 8, 7};
    static constexpr int peak[7] = {61, 72, 66, 78, 64, 74, 69};
    std::array<int, 7> stack_jitter{};
    for (unsigned n = 0; n < stack_jitter.size(); ++n)
      stack_jitter[n] = int((cellNoise(seed_, unsigned(stack_y[n]), n) >> 8) & 1u);
    std::memset(material_, 0, kMaterialBytes);
    for (unsigned y = 0; y < kMapSide; ++y) {
      const int route_x = (centerlineQ8(y * 256u) >> 8) & 127;
      for (unsigned x = 0; x < kMapSide; ++x) {
        const unsigned index = y * kMapSide + x;
        const uint32_t noise = cellNoise(seed_, x, y);
        const unsigned palette_phase = preset_ * 12289u;
        const int wave_a = sine(x * 1320u + y * 830u + palette_phase + (seed_ & 0xffffu)) / 5600;
        const int wave_b = sine(0u - x * 760u + y * 1770u + (seed_ >> 7)) / 7800;
        const int wave_c = sine(x * 2140u + y * 1010u + (seed_ >> 3) + palette_phase * 2u) / 13200;
        int h = std::max(5, std::min(27, 13 + wave_a + wave_b + wave_c));
        unsigned mat = h <= 8 ? DeepWater : h <= 14 ? BlueWater :
                       h <= 19 ? CrossSwell : GlassCrest;
        const bool crossing_crest = wave_a > 2 && wave_b > 1 && ((noise >> 18) & 3u) != 0u;
        const int route_delta = std::abs(wrappedDelta(int(x), route_x));
        if (crossing_crest && h >= 17) mat = FoamLine;

        // World-anchored pale shoals skirt the route. Alternating gaps keep
        // the center of the flight lane open while adding low-angle scale.
        if (route_delta >= 10 && route_delta <= 13 &&
            ((unsigned(y) / 9u + unsigned(x) / 7u + preset_) % 5u) < 2u) {
          h = std::max(h, 19 + int((noise >> 9) & 3u));
          mat = h >= 21 ? SaltBeach : Shoal;
        }
        if (route_delta >= 6 && route_delta <= 9 && wave_a > 1 &&
            ((unsigned(y) + unsigned(x) * 3u + preset_ * 5u) % 17u) < 3u)
          mat = FoamLine;

        // Place isolated elliptical islands relative to the route. Each has
        // an eroded pale ring, four-unit terrace bands and a narrow lit crown.
        for (unsigned n = 0; n < 7u; ++n) {
          const int cx = (route_x + lateral[n] + stack_jitter[n]) & 127;
          const int dx = wrappedDelta(int(x), cx);
          const int dy = wrappedDelta(int(y), stack_y[n]);
          const int rx = radius_x[n] + int((preset_ + n) & 1u);
          const int ry = radius_y[n];
          const int rx2 = rx * rx;
          const int ry2 = ry * ry;
          const int d2 = dx * dx * ry2 + dy * dy * rx2;
          const int edge = rx2 * ry2;
          if (d2 > edge) continue;
          const int erosion = (std::abs(dx) * 2 + std::abs(dy)) / 2;
          int cap = peak[n] - erosion * 2 + int((noise >> 27) & 3u);
          cap = std::max(36, (cap / 4) * 4);
          h = std::max(h, cap);
          if (d2 > edge * 3 / 4) mat = SaltBeach;
          else if (cap >= peak[n] - 12 && std::abs(dx) <= 1 && dy < 0) mat = LitSpire;
          else if (dx * ((n & 1u) ? -1 : 1) < 0 && d2 < edge / 3) mat = BasaltShadow;
          else mat = Basalt;
        }

        // Foam curls around island feet, but the ribbon is sparse and tied to
        // the baked map rather than spawning per-frame particles.
        if (mat >= SaltBeach && mat <= LitSpire &&
            ((unsigned(x) * 3u + unsigned(y) * 5u + preset_) & 7u) == 0u)
          mat = FoamLine;

        height_[index] = uint8_t(std::max(0, std::min(127, h)));
        storeMaterial(index, mat);
      }
    }
  }

  void buildSky() {
    for (unsigned y = 0; y < kHeight; ++y) {
      const unsigned rise = y * 57u / unsigned(std::max(1, horizon_));
      sky_code_[y] = uint8_t(std::min(84u, 7u + rise));
    }
    cloud_top_.fill(uint8_t(horizon_ + 1));
    cloud_bottom_.fill(uint8_t(horizon_));
    constexpr int centers[3] = {30, 268, 152};
    constexpr int widths[3] = {74, 79, 42};
    for (unsigned cloud = 0; cloud < 3u; ++cloud) {
      const int begin = std::max(0, centers[cloud] - widths[cloud]);
      const int end = std::min(kWidth - 1, centers[cloud] + widths[cloud]);
      for (int x = begin; x <= end; ++x) {
        const int distance = std::abs(x - centers[cloud]);
        const int lift = (widths[cloud] - distance) / (cloud == 2u ? 11 : 8);
        const uint32_t noise = mix(seed_ ^ (unsigned(x / 12) * 0x9e3779b9u) ^
                                   (cloud * 0x85ebca6bu) ^ (preset_ * 0x27d4eb2du));
        const int edge = int((noise >> 28) & 3u) - 1;
        const int top = std::max(0, horizon_ - (cloud == 2u ? 3 : 8) - lift + edge);
        cloud_top_[unsigned(x)] = uint8_t(top);
        cloud_bottom_[unsigned(x)] = uint8_t(horizon_ - 1);
        const unsigned base = preset_ == 0u ? 89u : preset_ == 1u ? 62u : 96u;
        cloud_code_[unsigned(x)] = uint8_t(base + ((noise >> 9) & 7u));
      }
    }
    // Keep the central sunset window open above the S-lane.
    for (int x = 150; x <= 170; ++x) {
      cloud_top_[unsigned(x)] = uint8_t(horizon_ + 1);
      cloud_bottom_[unsigned(x)] = uint8_t(horizon_);
    }
    sun_x_ = preset_ == 1u ? 145 : preset_ == 2u ? 174 : 160;
    sun_y_ = std::max(6, horizon_ - 8);
  }

  int materialCode(unsigned material, int h, int light, unsigned wx, unsigned wy) const {
    int base = 0;
    switch (material) {
      case DeepWater: base = 42 + h * 2; break;
      case BlueWater: base = 63 + h * 2; break;
      case CrossSwell: base = 86 + h * 2; break;
      case GlassCrest: base = 112 + h * 2; break;
      case FoamLine: base = 187 + int((wx + wy + (frame_ >> 2)) & 7u) * 3; break;
      case Shoal: base = 121 + (h & 7); break;
      case SaltBeach: base = 139 + (h & 15); break;
      case Basalt: base = 155 + (h & 15); break;
      case BasaltShadow: base = 131 + (h & 7); break;
      default: base = 207 + (h & 15); break;
    }
    if (preset_ == 0u && material <= CrossSwell) base -= 4;
    if (preset_ == 1u && material <= CrossSwell) base -= 9;
    if (preset_ == 2u && material <= GlassCrest) base += 7;
    const unsigned grain = (wx * 11u + wy * 17u + (frame_ >> 3)) & 7u;
    base += light + int(grain >> 2);
    if ((material == FoamLine || material == GlassCrest) &&
        ((frame_ + wx * 5u + wy * 3u) & 31u) < 4u)
      base += 6;
    return std::max(1, std::min(254, base));
  }

  void projectColumns(unsigned begin, unsigned end) {
    const int yaw_s = sine(yaw_);
    const int yaw_c = sine(yaw_ + 16384u);
    for (unsigned column = begin; column < end; ++column) {
      const int screen_q15 = (int(column) * 2 - (kWidth - 1)) * 32768 / 286;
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
          const int light = std::max(-12, std::min(13, slope * 2 + 1));
          int code = materialCode(mat, h, light, wx, wy);
          if (mat <= GlassCrest) {
            const int glint = sine(wx * 1541u + wy * 2719u + frame_ * 1133u) / 11000;
            code += glint;
          }
          const int fog = std::max(0, int(depth) - 144) * (preset_ == 1u ? 3 : 2);
          code += (77 - code) * std::min(190, fog) / 256;
          if (std::abs(h - previous_h) >= 8 && mat >= Basalt && mat <= LitSpire)
            code = std::min(247, code + 10);
          const uint8_t body = uint8_t(std::max(1, std::min(255, code)));
          int y = ceiling - 1;
          for (; y >= top; --y) {
            uint8_t row_code = body;
            if (y == top) row_code = uint8_t(std::min(255, int(body) + 10));
            else if (mat <= GlassCrest) {
              const unsigned streak = (unsigned(y) * 5u + wx * 3u + wy * 11u + (frame_ >> 2)) & 31u;
              if (streak < 3u) row_code = uint8_t(std::min(255, int(body) + 10));
              else if (streak > 28u) row_code = uint8_t(std::max(1, int(body) - 5));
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
      struct Job { StormglassV2d* scene; } job{this};
      compute->forRows(unsigned(kWidth), [](void* context, unsigned begin, unsigned end) {
        static_cast<Job*>(context)->scene->projectColumns(begin, end);
      }, &job);
    }
  }
};

static_assert(sizeof(StormglassV2d) < 2048u, "Stormglass v2d scene object unexpectedly large");

} // namespace

Scene* makeStormglassV2d() { return new (std::nothrow) StormglassV2d; }

}} // namespace visions::population
