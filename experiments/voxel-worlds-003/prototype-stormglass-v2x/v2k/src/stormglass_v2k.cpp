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
constexpr int kDefaultHorizon = 82;
constexpr uint32_t kDefaultSeed = 0x5354474bu; // STGK

static_assert(kArenaBytes == 101376u, "Stormglass v2k arena budget changed");
static_assert(kSamplesPerColumn == 48u, "Stormglass v2k sample count changed");
static_assert(kMaxProjectionSamples == 15360u, "Stormglass v2k projection bound changed");

constexpr std::array<uint16_t, kMaxDepth + 1u> makeDepthReciprocals() {
  std::array<uint16_t, kMaxDepth + 1u> values{};
  for (unsigned depth = kDepthStep; depth <= kMaxDepth; depth += kDepthStep)
    values[depth] = uint16_t(65536u / depth);
  return values;
}
constexpr auto kDepthReciprocal = makeDepthReciprocals();

enum Material : unsigned {
  DeepChannel = 0u, Blackwater = 1u, Current = 2u, Foam = 3u,
  WetSilt = 4u, SiltShelf = 5u, ClayBand = 6u, ReedBank = 7u,
  ReedSilhouette = 8u, RainPool = 9u, MudShadow = 10u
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

// The main route bends at two scales. Two distributary channels split away
// from it at the far edge, widen through the middle of the loop and merge back
// in the distance. This gives the map a branching delta structure instead of
// a continuous pair of banks around a single trough.
inline int centerlineQ8(uint32_t y_q8) {
  return 64 * 256 + sine(y_q8 * 2u + 4200u) * (11 * 256) / 32768 +
         sine(y_q8 * 4u + 17100u) * (5 * 256) / 32768 +
         sine(y_q8 * 8u + 7200u) * (2 * 256) / 32768;
}

inline int distributarySpan(unsigned y) {
  // Seven cells at the two junctions and up to 29 cells across the broad forks.
  const unsigned phase = y * 512u + 16384u;
  return 2 + ((32768 - sine(phase)) * 26 / 65536);
}

constexpr SceneInfo kStormglassV2kInfo = {
  "stormglass-v2k", "BLACKWATER DELTA", "Braided storm-delta voxel flight",
  "A low forward flight along a winding dark-water route through branching silt islands.",
  "FLIGHT PACE", "EYE HEIGHT",
  {"SLATE DELUGE", "COLD LIGHTNING", "SILT GLOW"},
  kArenaBytes, kDefaultSeed
};

class StormglassV2k final : public Scene {
 public:
  const SceneInfo& info() const override { return kStormglassV2kInfo; }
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
    updateYaw();
    camera_eye_ = 27;
    horizon_ = kDefaultHorizon;
    buildWorld();
    buildSky();
    project(nullptr);
    return !arena.failed();
  }

  void update(const FrameContext& frame) override {
    horizon_override_ = frame.horizon_row;
    horizon_ = effectiveHorizon(frame.horizon_row);
    const unsigned speed = unsigned(unit(frame.params.x) * 255.0f + 0.5f);
    camera_y_q8_ = (camera_y_q8_ + 28u + speed * 96u / 255u) & kWorldMaskQ8;
    camera_x_q8_ = uint32_t(centerlineQ8(camera_y_q8_)) & kWorldMaskQ8;
    updateYaw();
    camera_eye_ = 20 + int(unit(frame.params.y) * 18.0f + 0.5f);
    ++frame_;
    buildSky();
    project(frame.compute);
  }

  void setHorizonRow(int16_t row, const Parameters& parameters) override {
    horizon_override_ = row;
    horizon_ = effectiveHorizon(row);
    camera_eye_ = 20 + int(unit(parameters.y) * 18.0f + 0.5f);
    buildSky();
    project(nullptr);
  }

  void renderSpan(int x, int y, int count, uint16_t* dst,
                  const RenderContext& render) const override {
    const uint8_t* source = image_ + unsigned(y) * unsigned(kWidth) + unsigned(x);
    for (int i = 0; i < count; ++i) {
      const unsigned px = unsigned(x + i);
      unsigned code = source[i];
      if (!code) {
        code = sky_code_[unsigned(y)];
        if (unsigned(y) >= cloud_top_[px] && unsigned(y) <= cloud_bottom_[px])
          code = cloud_code_[px];
        if (lightning_ && unsigned(y) < unsigned(horizon_))
          code = std::min(250u, code + lightning_ / 3u);
        // Two-pixel diagonal rain dashes are generated only in unoccupied sky.
        const unsigned rain_phase = (px * 13u + unsigned(y) * 3u + frame_ * 5u) & 63u;
        if (rain_phase < 2u && ((unsigned(y) + frame_) & 7u) < 6u)
          code = std::min(255u, code + (preset_ == 2u ? 16u : 25u));
      } else if (lightning_) {
        // A short ambient flash reaches wet banks without washing out land.
        code = std::min(255u, code + lightning_ / 20u);
      }
      dst[i] = render.palette[std::min(255u, code)];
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
    hash = hashWord(hash, camera_x_q8_);
    hash = hashWord(hash, camera_y_q8_);
    hash = hashWord(hash, yaw_);
    hash = hashWord(hash, uint32_t(camera_eye_));
    hash = hashWord(hash, uint32_t(horizon_));
    hash = hashWord(hash, lightning_);
    return hashWord(hash, uint32_t(horizon_override_));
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
  unsigned lightning_ = 0;
  int camera_eye_ = 27;
  int horizon_ = kDefaultHorizon;
  int horizon_override_ = -1;

  void updateYaw() {
    const int before = centerlineQ8((camera_y_q8_ - 512u) & kWorldMaskQ8);
    const int after = centerlineQ8((camera_y_q8_ + 512u) & kWorldMaskQ8);
    const int slope_q8 = (after - before) / 4;
    yaw_ = uint32_t(std::max(-1900, std::min(1900, slope_q8 * 23)));
  }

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
    const unsigned preset_phase = preset_ * 4369u;
    for (unsigned y = 0; y < kMapSide; ++y) {
      const int main_x = (centerlineQ8(y * 256u) >> 8) & 127;
      const int span = distributarySpan(y);
      const int left_x = (main_x - span + 128) & 127;
      const int right_x = (main_x + span) & 127;
      for (unsigned x = 0; x < kMapSide; ++x) {
        const unsigned index = y * kMapSide + x;
        const uint32_t noise = cellNoise(seed_ ^ preset_phase, x, y);
        const int d_main = std::abs(wrappedDelta(int(x), main_x));
        const int d_left = std::abs(wrappedDelta(int(x), left_x));
        const int d_right = std::abs(wrappedDelta(int(x), right_x));
        const int distance = std::min(d_main, std::min(d_left, d_right));
        const int bank_wave = sine(x * 503u + y * 1231u + preset_phase) / 7200;
        const int silt_wave = sine(x * 1741u - y * 639u + (seed_ >> 4)) / 11000;
        int h = 15 + bank_wave + silt_wave + int((noise >> 17) & 3u);
        unsigned mat = MudShadow;

        if (distance <= 2) {
          h = 4 + int((noise >> 11) & 2u);
          const unsigned ripple = (x * 3u + y * 5u + (frame_ >> 2)) & 31u;
          mat = ripple < 4u ? Current : (distance == 2 ? Blackwater : DeepChannel);
          if (((x + y + preset_ * 7u) % 37u) < 2u && distance < 2) mat = Foam;
        } else if (distance <= 5) {
          h = 8 + int((noise >> 7) & 3u);
          mat = WetSilt;
        } else if (distance <= 9) {
          h = 12 + int((noise >> 8) & 7u);
          mat = (distance == 6 && ((y + x * 2u) & 7u) < 3u) ? SiltShelf : WetSilt;
        } else {
          // Low sediment islands have broad steps, a slightly raised outer rim,
          // and irregular clay seams. Their height remains well below the rare reeds.
          const unsigned terrace = (noise >> 21) & 7u;
          h += int(terrace / 2u) + (distance < 15 ? 3 : 0);
          h = (h / 4) * 4;
          mat = ((x * 3u + y * 5u + (noise >> 12)) & 15u) < 3u ? ClayBand : SiltShelf;
          if (((noise >> 28) & 31u) == 0u) mat = WetSilt;
        }

        // Reeds are baked as sparse narrow voxel clumps on inner banks. These
        // small silhouettes make the water route legible without a sprite layer.
        if (distance >= 5 && distance <= 10 &&
            ((noise >> 27) & 31u) < 1u &&
            ((x + y * 3u) & 3u) == 0u) {
          h = std::max(h, 27 + int((noise >> 8) & 9u));
          mat = ReedSilhouette;
        } else if (distance >= 5 && distance <= 8) {
          mat = ReedBank;
        }

        height_[index] = uint8_t(std::max(2, std::min(70, h)));
        storeMaterial(index, mat);
      }
    }
  }

  void buildSky() {
    // Lightning is a repeatable short pulse every 240 frames. The cool preset
    // has a brighter, slightly longer flash; the other two remain subdued.
    const unsigned cycle = frame_ % 240u;
    const unsigned pulse_length = preset_ == 1u ? 13u : 9u;
    if (cycle < pulse_length) {
      const unsigned half = pulse_length / 2u;
      lightning_ = cycle <= half ? 100u + cycle * 7u :
                   100u + (pulse_length - cycle) * 7u;
    } else {
      lightning_ = 0u;
    }
    for (unsigned y = 0; y < kHeight; ++y) {
      const unsigned rise = y * 29u / unsigned(std::max(1, horizon_));
      sky_code_[y] = uint8_t(std::min(48u, 4u + rise));
    }
    for (unsigned x = 0; x < unsigned(kWidth); ++x) {
      const uint32_t phase = x * 97u + frame_ * 11u + seed_;
      const int broad = sine(phase) / 7000;
      const int grain = int((cellNoise(seed_ ^ (frame_ >> 3), x / 9u, 0u) >> 29) & 3u) - 1;
      const int top = std::max(0, horizon_ - 23 + broad + grain);
      cloud_top_[x] = uint8_t(top);
      cloud_bottom_[x] = uint8_t(std::max(0, horizon_ - 2));
      const unsigned base = preset_ == 0u ? 42u : preset_ == 1u ? 49u : 38u;
      cloud_code_[x] = uint8_t(base + ((cellNoise(seed_, x / 7u, frame_ / 5u) >> 27) & 7u));
    }
  }

  int materialCode(unsigned material, int h, int light,
                   unsigned wx, unsigned wy) const {
    int base = 0;
    switch (material) {
      case DeepChannel: base = 24 + h * 2; break;
      case Blackwater: base = 35 + h * 2; break;
      case Current: base = 63 + h * 2; break;
      case Foam: base = 137 + int((wx + wy + (frame_ >> 2)) & 15u); break;
      case WetSilt: base = 79 + (h & 15); break;
      case SiltShelf: base = 95 + (h & 23); break;
      case ClayBand: base = 126 + (h & 15); break;
      case ReedBank: base = 63 + (h & 15); break;
      case ReedSilhouette: base = 55 + (h & 7); break;
      case RainPool: base = 51 + h; break;
      case MudShadow: base = 57 + (h & 15); break;
      default: base = 66 + h; break;
    }
    if (preset_ == 1u) {
      if (material <= Current) base += 18;
      else if (material >= WetSilt && material <= ClayBand) base += 4;
    } else if (preset_ == 2u) {
      if (material >= WetSilt && material <= ClayBand) base += 18;
      if (material <= Current) base -= 4;
    }
    const unsigned grain = (wx * 11u + wy * 7u + (frame_ >> 2)) & 7u;
    base += light + int(grain >> 2);
    if (material == Foam && ((frame_ + wx * 3u + wy * 5u) & 31u) < 4u) base += 13;
    if (lightning_ && material <= Current) {
      const unsigned broken_reflection = (wx * 5u + wy * 3u + (frame_ >> 1)) & 15u;
      if (broken_reflection < 11u) base += int(lightning_ * (11u - broken_reflection) / 18u);
    }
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
        const int h = height_[index];
        const unsigned mat = loadMaterial(index);
        const int numerator = (camera_eye_ - h) * kFocal;
        const int top = std::max(0, std::min(kHeight - 1,
          horizon_ + divideByScaledDepth(numerator, depth)));
        if (top < ceiling) {
          const int h_x = height_[wy * kMapSide + ((wx + 1u) & 127u)];
          const int h_y = height_[((wy + 1u) & 127u) * kMapSide + wx];
          const int slope = std::max(-7, std::min(7, (h - h_x) + (h - h_y) / 2));
          const int light = std::max(-10, std::min(10, slope * 2 + 1));
          int code = materialCode(mat, h, light, wx, wy);
          const int fog = std::max(0, int(depth) - 120) * 2;
          code += (52 - code) * std::min(176, fog) / 256;
          if (std::abs(h - previous_h) >= 8 && mat >= WetSilt && mat <= ClayBand)
            code = std::min(247, code + 9);
          const uint8_t body = uint8_t(std::max(1, std::min(255, code)));
          int y = ceiling - 1;
          for (; y >= top; --y) {
            uint8_t row_code = body;
            if (y == top) row_code = uint8_t(std::min(255, int(body) + (mat == Foam ? 11 : 7)));
            else if (mat <= Current) {
              const unsigned glint = (unsigned(y) * 5u + wx * 7u + wy * 3u + (frame_ >> 2)) & 31u;
              if (glint < 3u) row_code = uint8_t(std::min(255, int(body) + 11));
              else if (glint > 28u) row_code = uint8_t(std::max(1, int(body) - 3));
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
      struct Job { StormglassV2k* scene; } job{this};
      compute->forRows(unsigned(kWidth), [](void* context, unsigned begin, unsigned end) {
        static_cast<Job*>(context)->scene->projectColumns(begin, end);
      }, &job);
    }
  }
};

static_assert(sizeof(StormglassV2k) < 4096u, "Stormglass v2k scene object unexpectedly large");

} // namespace

Scene* makeStormglassV2k() { return new (std::nothrow) StormglassV2k; }

}} // namespace visions::population
