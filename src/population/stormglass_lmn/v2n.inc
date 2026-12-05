#include "visions/population/common.h"
#include "visions/population/voxel_projection.h"
#include <array>
#include <algorithm>
#include <cstdint>
#include <new>

namespace visions { namespace population {
#if defined(VISIONS_BATCH_INSTRUMENT)
extern uint64_t gBatchProjectionCallsN;
#endif
namespace {

constexpr unsigned kSide = 128u;
constexpr unsigned kCells = kSide * kSide;
constexpr unsigned kHeightBytes = kCells;
constexpr unsigned kMaterialBytes = kCells / 2u;
constexpr unsigned kImageBytes = unsigned(kWidth) * unsigned(kHeight);
constexpr unsigned kArenaBytes = kHeightBytes + kMaterialBytes + kImageBytes;
// PR #27's exact one-correction reciprocal helper is tested/documented through
// depth 168; keep every call inside that contract.
constexpr unsigned kMaxDepth = 168u;
constexpr unsigned kDepthStep = 4u;
constexpr unsigned kColumnSamples = kMaxDepth / kDepthStep;
constexpr unsigned kProjectionBound = unsigned(kWidth) * kColumnSamples;
constexpr unsigned kMapMaskQ8 = 0x7fffu;
constexpr int kFocal = 182;
constexpr int kDefaultHorizon = 84;
constexpr uint32_t kDefaultSeed = 0x5354474eu; // STGN

static_assert(kArenaBytes == 101376u, "Stormglass v2n arena changed");
static_assert(kMaxDepth <= 168u, "v2n reciprocal depth exceeds PR27 helper contract");
static_assert(kMaxDepth % kDepthStep == 0u, "v2n depth must align to projection step");
static_assert(kColumnSamples == 42u, "Stormglass v2n sample count changed");
static_assert(kProjectionBound == 13440u, "Stormglass v2n projection bound changed");

constexpr std::array<uint16_t, kMaxDepth + 1u> makeDepthReciprocal() {
  std::array<uint16_t, kMaxDepth + 1u> table{};
  for (unsigned z = kDepthStep; z <= kMaxDepth; z += kDepthStep)
    table[z] = uint16_t(65536u / z);
  return table;
}
constexpr auto kReciprocal = makeDepthReciprocal();

enum Material : unsigned {
  OpenWater = 1u,
  Shoal = 2u,
  SaltFlat = 3u,
  ReefShelf = 4u,
  Basalt = 5u,
  KnifeStack = 6u,
  Glass = 7u,
  Foam = 8u
};

enum WorkOrder : unsigned { SerialOrder = 0u, InterleavedOrder = 1u, GroupedFourOrder = 2u };

const SceneInfo kV2nInfo = {
  "stormglass-v2n", "Breakwater Switchback", "native-voxel",
  "A low flight through fractured islands and braided breakwater channels.",
  "flight pace", "camera height",
  {"Blue Current", "Low Sun", "Viridian Squall"},
  kArenaBytes, kDefaultSeed
};

inline int divideDepth(int numerator, unsigned z) {
  return voxelDivideByDepth(numerator, z, kReciprocal[z]);
}

inline int wrapDelta(int a, int b) {
  int d = (a - b) & 127;
  return d > 63 ? d - 128 : d;
}

inline unsigned noise(uint32_t seed, unsigned x, unsigned y, unsigned cell) {
  const unsigned gx = x / cell, gy = y / cell;
  const unsigned fx = (x % cell) * 256u / cell;
  const unsigned fy = (y % cell) * 256u / cell;
  const unsigned period = kSide / cell;
  const auto corner = [&](unsigned cx, unsigned cy) {
    return mix(seed ^ ((cx % period) * 0x9e3779b9u) ^ ((cy % period) * 0x85ebca6bu)) & 255u;
  };
  const unsigned a = (corner(gx, gy) * (256u - fx) + corner(gx + 1u, gy) * fx) >> 8;
  const unsigned b = (corner(gx, gy + 1u) * (256u - fx) + corner(gx + 1u, gy + 1u) * fx) >> 8;
  return (a * (256u - fy) + b * fy) >> 8;
}

inline unsigned branchDistance(unsigned x, unsigned y, unsigned start, unsigned end,
                               int side, int main_center) {
  if (y < start || y > end) return 127u;
  const unsigned from_start = y - start;
  const unsigned to_end = end - y;
  const unsigned envelope = std::min(from_start, to_end);
  const int offset = 2 + int(envelope * 3u / 4u);
  const int center = (main_center + side * offset) & 127;
  return unsigned(std::abs(wrapDelta(int(x), center)));
}

inline int mainChannelQ8(uint32_t y_q8) {
  return 64 * 256 + sine(y_q8 * 2u + 2600u) * (11 * 256) / 32768 +
         sine(y_q8 * 4u + 13900u) * (4 * 256) / 32768;
}

inline int effectiveHorizon(int16_t row) {
  return row < 0 ? kDefaultHorizon : std::max(32, std::min(144, int(row)));
}

class StormglassV2n final : public Scene {
  uint8_t* height_ = nullptr;
  uint8_t* material_ = nullptr;
  uint8_t* image_ = nullptr;
  uint32_t seed_ = 0;
  uint32_t frame_ = 0;
  uint32_t angle_ = 16384u;
  int camera_x_q8_ = 64 * 256;
  int camera_y_q8_ = 12 * 256;
  int horizon_ = kDefaultHorizon;
  int16_t horizon_override_ = -1;
  unsigned preset_ = 0;
  unsigned schedule_ = SerialOrder;
  int max_height_ = 0;

  void storeMaterial(unsigned index, unsigned value) {
    uint8_t& packed = material_[index >> 1];
    if (index & 1u) packed = uint8_t((packed & 0x0fu) | ((value & 0x0fu) << 4));
    else packed = uint8_t((packed & 0xf0u) | (value & 0x0fu));
  }

  unsigned loadMaterial(unsigned index) const {
    return (material_[index >> 1] >> ((index & 1u) * 4u)) & 0x0fu;
  }

  int channelDistance(unsigned x, unsigned y, int main_center) const {
    unsigned d = unsigned(std::abs(wrapDelta(int(x), main_center)));
    d = std::min(d, branchDistance(x, y, 16u, 78u, -1, main_center));
    d = std::min(d, branchDistance(x, y, 48u, 112u, 1, main_center));
    return int(d);
  }

  void buildWorld() {
    const int water_depth = preset_ == 1u ? 5 : (preset_ == 2u ? 4 : 4);
    const int shelf_width = preset_ == 1u ? 14 : (preset_ == 2u ? 12 : 13);
    max_height_ = 0;
    for (unsigned y = 0; y < kSide; ++y) {
      const int center = mainChannelQ8(y * 256u) / 256;
      for (unsigned x = 0; x < kSide; ++x) {
        const unsigned idx = y * kSide + x;
        const int dist = channelDistance(x, y, center);
        const int coarse = int(noise(seed_, x, y, 32u));
        const int medium = int(noise(seed_ ^ 0x51ed270bu, x, y, 16u));
        const int fine = int(noise(seed_ ^ 0xa5a5f00du, x, y, 4u));
        const int branch_d = std::min(branchDistance(x, y, 16u, 78u, -1, center),
                                      branchDistance(x, y, 48u, 112u, 1, center));
        int h = 36;
        unsigned mat = SaltFlat;

        if (dist <= water_depth) {
          h = 34 + medium / 160;
          mat = OpenWater;
        } else if (dist <= water_depth + 3) {
          h = 40 + medium / 34;
          mat = Foam;
        } else if (dist <= shelf_width) {
          h = 43 + medium / 26 + fine / 54;
          mat = (dist < water_depth + 7) ? Shoal : SaltFlat;
        } else if (dist <= shelf_width + 10) {
          const int tier = (dist - shelf_width) / 3;
          h = 55 + tier * 12 + coarse / 24 + fine / 46;
          h = (h / 4) * 4;
          mat = (tier & 1) ? Basalt : ReefShelf;
        } else {
          h = 132 + coarse / 4 + medium / 12;
          h = (h / 8) * 8;
          mat = Basalt;
        }

        // Broad levees divide the side passages and create the switchback silhouette.
        if (branch_d < 127 && branch_d > 4 && dist > water_depth + 4 && dist < shelf_width + 8) {
          const unsigned levee_noise = noise(seed_ ^ 0x7f4a7c15u, x, y, 8u);
          if (levee_noise > 78u) {
            h = std::max(h, 68 + int(levee_noise / 5u));
            mat = ReefShelf;
          }
        }

        // Sparse, high basalt needles sit on distant bars, never across the route centre.
        const uint32_t cell = mix(seed_ ^ (x * 0x45d9f3bu) ^ (y * 0x119de1f3u));
        if (dist >= water_depth + 7 && dist <= shelf_width + 7 &&
            (cell & 63u) == 7u) {
          h = 116 + int((cell >> 8) & 63u);
          mat = KnifeStack;
        }
        if (dist >= water_depth + 4 && dist <= shelf_width + 3 &&
            ((cell >> 17) & 127u) == 13u) {
          h = std::max(h, 96 + int((cell >> 24) & 31u));
          mat = Glass;
        }
        h = clamp8(h);
        height_[idx] = uint8_t(h);
        storeMaterial(idx, mat);
        max_height_ = std::max(max_height_, h);
      }
    }
  }

  int cameraEye(float altitude) const {
    return 47 + int(unit(altitude) * 26.0f + 0.5f);
  }

  int horizonForFrame(int16_t override_row) const {
    if (override_row >= 0) return effectiveHorizon(override_row);
    return kDefaultHorizon + sine(angle_ * 2u + uint32_t(preset_ * 5000u)) / 15000;
  }

  void writeColumn(int x, int eye, int horizon, unsigned max_depth) {
    const int dir_x = sine(angle_ + 16384u);
    const int dir_y = sine(angle_);
    const int ray_x = (dir_x - dir_y * (x - kWidth / 2) / kFocal) / 128;
    const int ray_y = (dir_y + dir_x * (x - kWidth / 2) / kFocal) / 128;
    int sx = camera_x_q8_ + ray_x * 2;
    int sy = camera_y_q8_ + ray_y * 2;
    int ceiling = kHeight;
    int last_depth = int(max_depth);
    const int height_budget = (max_height_ - eye) * kFocal;
    for (unsigned z = kDepthStep; z <= unsigned(last_depth) && ceiling > 0; z += kDepthStep) {
      const int wx = (sx >> 8) & 127;
      const int wy = (sy >> 8) & 127;
      sx += ray_x;
      sy += ray_y;
      const unsigned index = unsigned(wy * int(kSide) + wx);
      const int h = height_[index];
      const int numerator = (eye - h) * kFocal;
      if (!voxelVisible(numerator, int(z), ceiling - horizon)) continue;
      const unsigned mat = loadMaterial(index);
      const int top = std::max(0, horizon + divideDepth(numerator, z));
      if (top >= ceiling) continue;

      const int dhx = h - height_[wy * int(kSide) + ((wx + 1) & 127)];
      const int dhy = h - height_[((wy + 1) & 127) * int(kSide) + wx];
      const int light = std::max(0, std::min(38, 13 + dhx * 2 - dhy * 2));
      const int fog = std::min(220, std::max(0, int(z) - 52) * 2);
      const int fog_target = preset_ == 1u ? 68 : (preset_ == 2u ? 92 : 54);
      int base = 48;
      switch (mat) {
        case OpenWater: base = preset_ == 1u ? 142 : (preset_ == 2u ? 86 : 122); break;
        case Shoal: base = preset_ == 1u ? 168 : (preset_ == 2u ? 136 : 154); break;
        case SaltFlat: base = preset_ == 1u ? 112 : (preset_ == 2u ? 82 : 97); break;
        case ReefShelf: base = preset_ == 1u ? 144 : (preset_ == 2u ? 119 : 130); break;
        case Basalt: base = preset_ == 1u ? 98 : (preset_ == 2u ? 72 : 85); break;
        case KnifeStack: base = preset_ == 1u ? 179 : (preset_ == 2u ? 154 : 165); break;
        case Glass: base = preset_ == 1u ? 208 : (preset_ == 2u ? 197 : 203); break;
        case Foam: base = preset_ == 1u ? 196 : (preset_ == 2u ? 164 : 180); break;
        default: base = 49; break;
      }
      const int ripple = mat == OpenWater || mat == Foam
        ? sine(uint32_t(wx * 1739 + wy * 3217) + (frame_ >> 1) * 37u) / 5100 : 0;
      const int body = base + light + ripple;
      const int plain = voxelFog(body, fog_target, fog);
      const int dark = voxelFog(body - (mat == Basalt ? 19 : 11), fog_target, fog);
      const int glint = voxelFog(body + (mat == Glass || mat == Foam ? 24 : 8), fog_target, fog);
      const int band_phase = wx * 3 + wy * 5 + int(frame_ >> 3);
      for (int y = ceiling - 1; y >= top; --y) {
        const int level = eye - (y - horizon) * int(z) / kFocal;
        int shade = plain;
        if (mat == Basalt || mat == ReefShelf || mat == KnifeStack) {
          const int pattern = (level + band_phase) & 31;
          if (pattern < 3) shade = dark;
          else if (pattern >= 13 && pattern < 16) shade = glint;
        } else if (mat == OpenWater || mat == Foam) {
          if (((wx + 2 * wy + y + int(frame_ >> 2)) & 15) < (mat == Foam ? 5 : 2)) shade = glint;
          else if (((wx + wy + y) & 31) == 0) shade = dark;
        } else if (mat == Glass && ((y + int(frame_)) & 7) < 2) {
          shade = glint;
        }
        if (y == top) shade += 12;
        image_[y * kWidth + x] = uint8_t(std::max(1, std::min(255, shade)));
      }
      ceiling = top;
      last_depth = voxelLastDepth(last_depth, ceiling - horizon, height_budget);
    }
  }

  struct ProjectionJob { StormglassV2n* scene; int eye; int horizon; unsigned depth; };
  static void projectWork(void* context, unsigned begin, unsigned end) {
    auto& job = *static_cast<ProjectionJob*>(context);
    job.scene->projectColumns(begin, end, job.eye, job.horizon, job.depth, true);
  }

  void projectColumns(unsigned begin, unsigned end, int eye, int horizon,
                      unsigned depth, bool scheduled) {
    const bool grouped = schedule_ == GroupedFourOrder;
    const bool interleaved = scheduled && schedule_ != SerialOrder;
    for (unsigned work = begin; work < end; ++work) {
      const int x = int(voxelColumn(work, interleaved, grouped));
      writeColumn(x, eye, horizon, depth);
    }
  }

  void project(float altitude, int16_t horizon_row, ComputeExecutor* compute) {
#if defined(VISIONS_BATCH_INSTRUMENT)
    ++gBatchProjectionCallsN;
#endif
    std::fill(image_, image_ + kImageBytes, uint8_t(0));
    horizon_ = horizonForFrame(horizon_row);
    const int eye = cameraEye(altitude);
    if (schedule_ == SerialOrder || !compute) {
      projectColumns(0u, kWidth, eye, horizon_, kMaxDepth, false);
      return;
    }
    ProjectionJob job{this, eye, horizon_, kMaxDepth};
    compute->forRows(kWidth, &StormglassV2n::projectWork, &job);
  }

 public:
  explicit StormglassV2n(unsigned schedule) :
      schedule_(schedule <= GroupedFourOrder ? schedule : SerialOrder) {}

  const SceneInfo& info() const override { return kV2nInfo; }
  bool supportsParallelUpdate() const override { return schedule_ != SerialOrder; }

  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    height_ = arena.array<uint8_t>(kHeightBytes);
    material_ = arena.array<uint8_t>(kMaterialBytes);
    image_ = arena.array<uint8_t>(kImageBytes);
    if (!height_ || !material_ || !image_) return false;
    if (arena.used() != kArenaBytes) return false;
    seed_ = seed ? seed : kDefaultSeed;
    preset_ = preset % kPresetCount;
    frame_ = 0;
    camera_y_q8_ = 12 * 256;
    camera_x_q8_ = mainChannelQ8(uint32_t(camera_y_q8_)) & int(kMapMaskQ8);
    angle_ = 16384u;
    horizon_override_ = -1;
    buildWorld();
    project(0.48f, -1, nullptr);
    return !arena.failed();
  }

  void setHorizonRow(int16_t row, const Parameters& parameters) override {
    horizon_override_ = row;
    project(parameters.y, row, nullptr);
  }

  void update(const FrameContext& frame) override {
    horizon_override_ = frame.horizon_row;
    const float pace = unit(frame.params.x);
    const int speed = 96 + int(pace * 144.0f + 0.5f);
    camera_y_q8_ = (camera_y_q8_ + speed) & int(kMapMaskQ8);
    const int center = mainChannelQ8(uint32_t(camera_y_q8_));
    camera_x_q8_ = center & int(kMapMaskQ8);
    const int slope = mainChannelQ8(uint32_t(camera_y_q8_ + 256)) -
                      mainChannelQ8(uint32_t(camera_y_q8_ - 256));
    angle_ = uint32_t(16384 - slope * 3);
    ++frame_;
    project(frame.params.y, frame.horizon_row, frame.compute);
  }

  void updateBatch(const FrameContext* frames,unsigned count) override {
    if(!count)return;
    for(unsigned i=0;i<count;++i) {
      const auto& frame=frames[i];
      horizon_override_ = frame.horizon_row;
      const float pace = unit(frame.params.x);
      const int speed = 96 + int(pace * 144.0f + 0.5f);
      camera_y_q8_ = (camera_y_q8_ + speed) & int(kMapMaskQ8);
      const int center = mainChannelQ8(uint32_t(camera_y_q8_));
      camera_x_q8_ = center & int(kMapMaskQ8);
      const int slope = mainChannelQ8(uint32_t(camera_y_q8_ + 256)) -
                        mainChannelQ8(uint32_t(camera_y_q8_ - 256));
      angle_ = uint32_t(16384 - slope * 3);
      ++frame_;


    }
    const auto& frame=frames[count-1];
    project(frame.params.y, frame.horizon_row, frame.compute);
  }

  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& context) const override {
    for (int i = 0; i < count; ++i) {
      const int px = x + i;
      const unsigned index = image_[y * kWidth + px];
      if (index != 0u) {
        dst[i] = context.palette[index];
      } else {
        const int horizon = effectiveHorizon(context.horizon_row >= 0 ? context.horizon_row : int16_t(horizon_));
        const unsigned sky = preset_ == 1u
          ? unsigned(14 + std::min(y, 120) / 3)
          : preset_ == 2u ? unsigned(6 + std::min(y, 120) / 4)
                          : unsigned(9 + std::min(y, 120) / 4);
        int sky_index = int(sky);
        const int wind = (px + int(frame_ * 3u) + sine(uint32_t(y * 700 + preset_ * 5000u)) / 900) & 63;
        if (y < horizon && y > horizon - 24 && wind < 4) sky_index += (preset_ == 1u ? 13 : 8);
        if (y < horizon - 24 && ((px + int(frame_)) & 63) == 9 && preset_ == 2u) sky_index += 4;
        dst[i] = context.palette[unsigned(std::max(1, std::min(255, sky_index)))];
      }
    }
  }

  uint64_t stateHash() const override {
    uint64_t h = hashBytes(height_, kHeightBytes);
    h = hashBytes(material_, kMaterialBytes, h);
    h = hashBytes(image_, kImageBytes, h);
    h = hashWord(h, frame_);
    h = hashWord(h, angle_);
    h = hashWord(h, uint32_t(camera_x_q8_));
    h = hashWord(h, uint32_t(camera_y_q8_));
    h = hashWord(h, uint32_t(horizon_));
    return hashWord(h, uint32_t(horizon_override_));
  }
};

static_assert(sizeof(StormglassV2n) < 4096u, "v2n scene object should remain small");

} // namespace

Scene* makeStormglassV2n() { return new (std::nothrow) StormglassV2n(SerialOrder); }

// Host audition factory: schedule is 0=serial, 1=interleaved two-lane,
// 2=grouped-four two-lane. No registry points at this experimental entry.
Scene* makeStormglassV2nSchedule(unsigned schedule) {
  return new (std::nothrow) StormglassV2n(schedule);
}

}} // namespace visions::population
