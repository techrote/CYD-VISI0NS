#include "stormglass_v2l.h"

#include "visions/population/common.h"
#include "visions/population/voxel_projection.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <new>

namespace visions { namespace population {
#if defined(VISIONS_BATCH_INSTRUMENT)
extern uint64_t gBatchProjectionCallsL;
#endif
namespace {

constexpr unsigned kMapSide = 128u;
constexpr unsigned kMapCells = kMapSide * kMapSide;
constexpr unsigned kHeightBytes = kMapCells;
constexpr unsigned kMaterialBytes = kMapCells / 2u;
constexpr unsigned kImageBytes = unsigned(kWidth) * unsigned(kHeight);
constexpr unsigned kArenaBytes = kHeightBytes + kMaterialBytes + kImageBytes;
constexpr int kMaxDepth = 144;
constexpr int kDepthStep = 3;
constexpr int kSamplesPerColumn = kMaxDepth / kDepthStep;
constexpr int kFocal = 36;
constexpr int kHorizontalFocal = 274;
constexpr int kDefaultHorizon = 118;
constexpr uint32_t kDefaultSeed = 0x4c414e54u; // LANT
constexpr unsigned kWorldMaskQ8 = 0x7fffu;

static_assert(kArenaBytes == 101376u, "Stormglass v2l arena budget changed");
static_assert(kSamplesPerColumn == 48, "Stormglass v2l projection sample bound changed");
static_assert(kWidth * kSamplesPerColumn == 15360,
              "Stormglass v2l maximum projection visits changed");
static_assert(kFocal * 255 < 65536,
              "Stormglass v2l reciprocal quotient bound changed");

constexpr std::array<uint16_t, kMaxDepth + 1> makeReciprocals() {
  std::array<uint16_t, kMaxDepth + 1> values{};
  for (int z = 1; z <= kMaxDepth; ++z)
    values[unsigned(z)] = uint16_t(65536u / unsigned(z));
  return values;
}
constexpr auto kReciprocal = makeReciprocals();

enum Material : unsigned {
  Air = 0u, DeepWater = 1u, River = 2u, Foam = 3u, Silt = 4u,
  Basalt = 5u, Strata = 6u, LanternSeep = 7u, GlassVein = 8u
};

inline int wrappedDistance(int a, int b) {
  int delta = (a - b) & 127;
  if (delta > 63) delta -= 128;
  return std::abs(delta);
}

inline int centerlineQ8(uint32_t y_q8) {
  const uint32_t phase = y_q8 * 2u;
  return 64 * 256 + sine(phase + 4300u) * (7 * 256) / 32768 +
         sine(phase * 2u + 17900u) * (2 * 256) / 32768 +
         sine(phase * 3u + 7200u) * (1 * 256) / 32768;
}

inline unsigned noise(uint32_t seed, unsigned x, unsigned y,
                      unsigned scale, uint32_t salt) {
  const unsigned gx = x / scale, gy = y / scale;
  const unsigned period = kMapSide / scale;
  return mix(seed ^ salt ^ ((gx % period) * 0x9e3779b9u) ^
             ((gy % period) * 0x85ebca6bu));
}

constexpr SceneInfo kInfo = {
  "stormglass-v2l", "LANTERN GORGE", "Stratified canyon voxel flight",
  "A low flight through a curved basalt gorge with luminous seep cascades.",
  "FLIGHT PACE", "EYE HEIGHT",
  {"BLUE HOUR", "SEEP LANTERNS", "EMBER STRATA"},
  kArenaBytes, kDefaultSeed
};

class StormglassV2l final : public Scene {
 public:
  StormglassV2l(bool optimized, bool use_depth_bound, V2lProjectionStats* stats)
      : optimized_(optimized), use_depth_bound_(use_depth_bound), stats_(stats) {}

  const SceneInfo& info() const override { return kInfo; }
  // Optional counters are updated per depth visit. Keep the instrumented
  // replay serial so those counters stay race-free; production instances that
  // pass no stats sink may use the engine's disjoint-column executor.
  bool supportsParallelUpdate() const override { return stats_ == nullptr; }

  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    height_ = arena.array<uint8_t>(kHeightBytes);
    material_ = arena.array<uint8_t>(kMaterialBytes);
    image_ = arena.array<uint8_t>(kImageBytes);
    if (!height_ || !material_ || !image_ || arena.used() != kArenaBytes)
      return false;
    seed_ = seed ? seed : kDefaultSeed;
    preset_ = preset % kPresetCount;
    frame_ = 0;
    camera_y_q8_ = 12u * 256u;
    camera_x_q8_ = uint32_t(centerlineQ8(camera_y_q8_)) & kWorldMaskQ8;
    eye_ = 53;
    horizon_ = kDefaultHorizon;
    horizon_override_ = -1;
    max_height_ = 0;
    turn_=0;
    buildWorld();
    updateYaw();
    project(nullptr);
    return !arena.failed() && arena.used() == kArenaBytes;
  }

  void update(const FrameContext& f) override {
    horizon_override_ = f.horizon_row;
    horizon_ = effectiveHorizon(f.horizon_row);
    const unsigned speed = unsigned(unit(f.params.x) * 255.0f + 0.5f);
    camera_y_q8_ = (camera_y_q8_ + 30u + speed * 76u / 255u) & kWorldMaskQ8;
    eye_ = 40 + int(unit(f.params.y) * 42.0f + 0.5f);
    steer(f.steering);
    frame_ = f.frame;
    if (frame_ == 0u) frame_ = 1u;
    resetStats();
    buildSky();
    project(f.compute);
  }

  void updateBatch(const FrameContext* frames,unsigned count) override {
    if(!count)return;
    for(unsigned i=0;i<count;++i) {
      const auto& f=frames[i];
      horizon_override_ = f.horizon_row;
      horizon_ = effectiveHorizon(f.horizon_row);
      const unsigned speed = unsigned(unit(f.params.x) * 255.0f + 0.5f);
      camera_y_q8_ = (camera_y_q8_ + 30u + speed * 76u / 255u) & kWorldMaskQ8;
      eye_ = 40 + int(unit(f.params.y) * 42.0f + 0.5f);
      steer(f.steering);
      frame_ = f.frame;
      if (frame_ == 0u) frame_ = 1u;


    }
    const auto& f=frames[count-1];
    resetStats();
    buildSky();
    project(f.compute);
  }

  void setHorizonRow(int16_t row, const Parameters& p) override {
    horizon_override_ = row;
    horizon_ = effectiveHorizon(row);
    eye_ = 40 + int(unit(p.y) * 42.0f + 0.5f);
    resetStats();
    buildSky();
    project(nullptr);
  }

  void renderSpan(int x, int y, int count, uint16_t* dst,
                  const RenderContext& render) const override {
    for (int i = 0; i < count; ++i) {
      const unsigned px = unsigned(x + i);
      const unsigned code = image_[unsigned(y) * unsigned(kWidth) + px];
      if (code != 0u) {
        dst[i] = render.palette[code];
        continue;
      }
      unsigned sky = unsigned(7 + std::min(y, horizon_) / 3);
      const int cloud_center = horizon_ - 25 + sine(uint32_t(px * 91u + frame_ * 13u)) / 11500;
      const int cloud_band = std::abs(y - cloud_center);
      if (cloud_band < 4 && ((px / 5u + unsigned(y) + frame_ / 3u) & 7u) < 5u)
        sky += preset_ == 2u ? 20u : 8u;
      if (y < horizon_ && ((px * 3u + unsigned(y) * 5u + frame_) & 127u) < 2u)
        sky += preset_ == 1u ? 10u : 4u;
      dst[i] = render.palette[std::min(255u, sky)];
    }
  }

  uint64_t stateHash() const override {
    uint64_t h = hashBytes(height_, kHeightBytes);
    h = hashBytes(material_, kMaterialBytes, h);
    h = hashBytes(image_, kImageBytes, h);
    h = hashWord(h, seed_); h = hashWord(h, preset_);
    h = hashWord(h, frame_); h = hashWord(h, camera_x_q8_);
    h = hashWord(h, camera_y_q8_); h = hashWord(h, yaw_);
    h = hashWord(h, uint32_t(eye_)); h = hashWord(h, uint32_t(horizon_));
    h = hashWord(h, uint32_t(horizon_override_));
    return h;
  }

 private:
  uint8_t* height_ = nullptr;
  uint8_t* material_ = nullptr;
  uint8_t* image_ = nullptr;
  uint32_t seed_ = kDefaultSeed;
  uint32_t frame_ = 0;
  uint32_t camera_x_q8_ = 0;
  uint32_t camera_y_q8_ = 0;
  uint32_t yaw_ = 0;
  unsigned preset_ = 0;
  int max_height_ = 0;
  int eye_ = 53;
  int horizon_ = kDefaultHorizon;
  int16_t horizon_override_ = -1;
  bool optimized_ = true;
  bool use_depth_bound_ = true;
  V2lProjectionStats* stats_ = nullptr;

  static int effectiveHorizon(int16_t row) {
    return row < 0 ? kDefaultHorizon : std::max(32, std::min(144, int(row)));
  }

  void resetStats() {
    if (stats_) *stats_ = V2lProjectionStats{};
  }

  int turn_=0;
  void steer(int dx) {
    // Screen right points toward decreasing world X. Limit travel to
    // two cells either side of the river and ease back on release.
    const int amount=std::clamp(std::abs(dx)-8,0,96);
    const int target=(dx<0 ? amount : -amount)*48;
    turn_+=std::clamp(target-turn_,-384,384);
    camera_x_q8_=uint32_t(centerlineQ8(camera_y_q8_)+turn_/9)&kWorldMaskQ8;
    updateYaw();
  }
  void updateYaw() {
    const int tangent = centerlineQ8(camera_y_q8_ + 256u) -
                        centerlineQ8(camera_y_q8_ - 256u);
    const int yaw_shift = std::max(-5200, std::min(5200, tangent * 16));
    // projectColumns uses (sin(yaw), cos(yaw)). The route advances
    // along +Y and the centerline derivative supplies the X component.
    yaw_ = uint32_t(yaw_shift+turn_);
  }

  void storeMaterial(unsigned index, unsigned material) {
    uint8_t& b = material_[index >> 1u];
    if (index & 1u) b = uint8_t((b & 0x0fu) | ((material & 0x0fu) << 4u));
    else b = uint8_t((b & 0xf0u) | (material & 0x0fu));
  }

  unsigned loadMaterial(unsigned index) const {
    return (material_[index >> 1u] >> ((index & 1u) * 4u)) & 0x0fu;
  }

  void buildWorld() {
    for (unsigned y = 0; y < kMapSide; ++y) {
      const int center = (centerlineQ8(y * 256u) >> 8) & 127;
      for (unsigned x = 0; x < kMapSide; ++x) {
        const unsigned index = y * kMapSide + x;
        const int d = wrappedDistance(int(x), center);
        const uint32_t broad = noise(seed_, x, y, 16u, 0x6d2b79f5u);
        const uint32_t grain = noise(seed_, x, y, 4u, 0x51ed270bu);
        const int coarse = int((broad >> 24) & 31u);
        const int fine = int((grain >> 27) & 15u);
        int h = 200;
        unsigned mat = Basalt;

        if (d <= 2) {
          h = 27 + coarse / 9 + fine / 9;
          mat = d == 2 && ((x + y) & 3u) == 0u ? Foam : River;
        } else if (d <= 4) {
          h = 32 + coarse / 7;
          mat = Foam;
        } else if (d <= 7) {
          h = 42 + coarse / 4 + fine / 5;
          mat = Silt;
        } else if (d <= 26) {
          const int tier = (d - 7) / 3;
          h = 55 + tier * 7 + coarse / 5 + fine / 6;
          h = (h / 4) * 4;
          mat = ((tier + int((broad >> 12) & 1u)) & 1) == 0 ? Strata : Basalt;

          // Two sinuous, broken, water-bright seams run from high cliff
          // terraces toward the gorge floor, like seep-fed lantern falls.
          const int seep_a = 11 + sine(y * 383u + seed_ * 3u) / 10600;
          const int seep_b = 19 + sine(y * 271u + seed_ * 7u + 14400u) / 12900;
          const bool first = d == seep_a || d == seep_a + 1;
          const bool second = d == seep_b && ((y + unsigned((grain >> 20) & 7u)) % 11u) < 8u;
          if ((first || second) && ((y + (x >> 3u) * 3u) % 37u) > 2u) {
            mat = LanternSeep;
          } else if (((broad >> 18) & 127u) == 0u && d > 9) {
            mat = GlassVein;
          }
        } else {
          h = 122 + coarse / 4 + fine / 7;
          if (((x * 5u + y * 3u + (grain >> 20)) & 31u) == 0u)
            mat = GlassVein;
        }
        h = std::max(8, std::min(247, h));
        height_[index] = uint8_t(h);
        max_height_ = std::max(max_height_, h);
        storeMaterial(index, mat);
      }
    }
  }

  int materialCode(unsigned material, int h, int light, unsigned wx,
                   unsigned wy) const {
    int code = 0;
    switch (material) {
      case DeepWater: code = 30 + h; break;
      case River: code = 54 + h; break;
      case Foam: code = 132 + int((wx * 5u + wy * 3u + (frame_ >> 2u)) & 31u); break;
      case Silt: code = 72 + (h & 15); break;
      case Strata: code = 91 + (h & 31); break;
      case Basalt: code = 73 + (h & 27); break;
      case LanternSeep:
        code = (preset_ == 2u ? 188 : 166) + int((wy * 3u + (frame_ >> 2u)) & 31u);
        break;
      case GlassVein: code = 203 + int((wx + wy + frame_ / 8u) & 31u); break;
      default: code = 20; break;
    }
    // Make the dedicated seep preset visibly brighter than Blue Hour at
    // thumbnail scale without adding any ray samples or projection work.
    if (preset_ == 1u && material == LanternSeep) code += 36;
    if (preset_ == 2u && material == Strata) code += 14;
    if (material == River || material == Foam) {
      const unsigned rip = (wx * 7u + wy * 5u + frame_ * 3u) & 31u;
      if (rip < (preset_ == 1u ? 9u : 5u)) code += 16;
    }
    return std::max(1, std::min(248, code + light));
  }

  void buildSky() {
    // Sky itself is resolved per span; this method keeps the cache contract
    // explicit and reserves no extra frame-sized storage.
  }

  void projectColumns(unsigned begin, unsigned end) {
    const int yaw_s = sine(yaw_);
    const int yaw_c = sine(yaw_ + 16384u);
    const int height_budget = (max_height_ - eye_) * kFocal;
    for (unsigned x = begin; x < end; ++x) {
      const int screen_q15 = (int(x) * 2 - (kWidth - 1)) * 32768 / kHorizontalFocal;
      const int ray_x = (yaw_s - yaw_c * screen_q15 / 32768) / 128;
      const int ray_y = (yaw_c + yaw_s * screen_q15 / 32768) / 128;
      int sample_x = int(camera_x_q8_);
      int sample_y = int(camera_y_q8_);
      int ceiling = kHeight;
      int last_depth = kMaxDepth;
      for (int z = kDepthStep; z <= last_depth && ceiling > 0; z += kDepthStep) {
        sample_x += ray_x * kDepthStep;
        sample_y += ray_y * kDepthStep;
        const unsigned wx = unsigned(sample_x >> 8) & 127u;
        const unsigned wy = unsigned(sample_y >> 8) & 127u;
        const unsigned index = wy * kMapSide + wx;
        const int h = height_[index];
        const int numerator = (eye_ - h) * kFocal;
        if (stats_) ++stats_->sample_visits;

        if (optimized_) {
          if (!voxelVisible(numerator, z, ceiling - horizon_)) {
            if (stats_) ++stats_->visibility_rejects;
            continue;
          }
        }

        if (stats_) ++stats_->material_reads;
        const unsigned material = loadMaterial(index);
        const int quotient = optimized_
          ? voxelDivideByDepth(numerator, unsigned(z), kReciprocal[unsigned(z)])
          : numerator / z;
        if (stats_) ++stats_->quotient_divides;
        // Keep the true projected top here. Clamping to kHeight-1 before the
        // ceiling comparison would turn a sample beyond the display into a
        // false visible span and break the PR #27 inequality at the bottom row.
        const int top = std::max(0, horizon_ + quotient);
        if (top >= ceiling || material == Air) continue;

        const int light_x = h - height_[wy * kMapSide + ((wx + 1u) & 127u)];
        const int light_y = h - height_[((wy + 1u) & 127u) * kMapSide + wx];
        const int light = std::max(-8, std::min(14, light_x * 2 - light_y + 3));
        const int fog_mix = std::min(216, std::max(0, z - 63) * 2);
        const int fog_target = preset_ == 2u ? 68 : 51;
        int base = materialCode(material, h, light, wx, wy);
        base = voxelFog(base, fog_target, fog_mix);

        int row = ceiling - 1;
        const int y_start = top;
        for (; row > y_start; --row) {
          int code = base;
          if (material == Strata || material == Basalt) {
            const int elevation = eye_ - ((row - horizon_) * z) / kFocal;
            const int bands = (elevation + int(wx * 3u + wy * 2u)) & 31;
            if (bands < 3) code -= (material == Basalt ? 13 : 20);
            else if (bands >= 14 && bands < 17) code += 10;
          } else if (material == LanternSeep) {
            if (((row + int(wx * 7u + wy * 3u) + int(frame_ >> 1u)) & 15) < 3) code += 20;
          } else if (material == River || material == Foam) {
            const unsigned glint = (unsigned(row) * 5u + wx * 7u + wy * 3u + frame_) & 31u;
            if (glint < 3u) code += 15;
          }
          image_[unsigned(row) * unsigned(kWidth) + x] =
              uint8_t(std::max(1, std::min(255, code)));
        }
        image_[unsigned(top) * unsigned(kWidth) + x] =
            uint8_t(std::max(1, std::min(255, base + 14)));
        ceiling = top;

        if (use_depth_bound_) {
          if (stats_) ++stats_->depth_bound_evaluations;
          const int next = voxelLastDepth(last_depth, ceiling - horizon_, height_budget);
          last_depth = next;
        }
      }
    }
  }

  void project(ComputeExecutor* compute) {
#if defined(VISIONS_BATCH_INSTRUMENT)
    ++gBatchProjectionCallsL;
#endif
    std::fill(image_, image_ + kImageBytes, uint8_t(0));
    if (!compute) {
      projectColumns(0, unsigned(kWidth));
    } else {
      struct Job { StormglassV2l* scene; } job{this};
      compute->forRows(unsigned(kWidth), [](void* context, unsigned start, unsigned end) {
        static_cast<Job*>(context)->scene->projectColumns(start, end);
      }, &job);
    }
  }
};

static_assert(sizeof(StormglassV2l) < 4096u,
              "Stormglass v2l scene object unexpectedly large");

} // namespace

Scene* makeStormglassV2l(bool optimized, bool use_depth_bound,
                         V2lProjectionStats* stats) {
  return new (std::nothrow) StormglassV2l(optimized, use_depth_bound, stats);
}

}} // namespace visions::population
