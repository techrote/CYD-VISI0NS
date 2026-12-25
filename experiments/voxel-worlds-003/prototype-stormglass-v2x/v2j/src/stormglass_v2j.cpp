#include "visions/population/common.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <new>

namespace visions { namespace population {
namespace {

constexpr unsigned kSide = 128u;
constexpr unsigned kCells = kSide * kSide;
constexpr unsigned kHeightBytes = kCells;
constexpr unsigned kMaterialBytes = kCells / 2u;
constexpr unsigned kImageBytes = unsigned(kWidth) * unsigned(kHeight);
constexpr unsigned kArenaBytes = kHeightBytes + kMaterialBytes + kImageBytes;
constexpr unsigned kMaxDepth = 192u;
constexpr unsigned kDepthStep = 4u;
constexpr unsigned kSamplesPerColumn = kMaxDepth / kDepthStep;
constexpr unsigned kMaxVisits = unsigned(kWidth) * kSamplesPerColumn;
constexpr int kFocal = 184;
constexpr int kRayProjection = 236; // Wide low-camera field; brings the chasm walls inward.
constexpr int kDefaultHorizon = 91;
constexpr int kDefaultEye = 15;
constexpr uint32_t kDefaultSeed = 0x1cefa11u; // ICEFALL

static_assert(kArenaBytes == 101376u, "v2j arena contract changed");
static_assert(kSamplesPerColumn == 48u && kMaxVisits == 15360u,
              "v2j projection bound changed");
static_assert((kSide - 8u) * unsigned(kFocal) < 65536u,
              "v2j reciprocal table bound changed");

constexpr std::array<uint16_t, kMaxDepth + 1u> makeReciprocal() {
  std::array<uint16_t, kMaxDepth + 1u> values{};
  for (unsigned d = kDepthStep; d <= kMaxDepth; d += kDepthStep)
    values[d] = uint16_t(65536u / d);
  return values;
}
constexpr auto kReciprocal = makeReciprocal();

enum Material : unsigned {
  DeepChannel = 0u, Meltwater = 1u, ShadowIce = 2u, BlueIce = 3u,
  Strata = 4u, Fracture = 5u, Shelf = 6u, IceFloe = 7u,
  Lagoon = 8u, ExitShard = 9u, SnowLip = 10u
};

inline int divideDepth(int numerator, unsigned depth) {
  const bool negative = numerator < 0;
  const unsigned magnitude = unsigned(negative ? -numerator : numerator);
  unsigned q = (magnitude * kReciprocal[depth]) >> 16;
  while ((q + 1u) * depth <= magnitude) ++q;
  while (q * depth > magnitude) --q;
  return negative ? -int(q) : int(q);
}

inline int divideScaledDepth(int numerator, unsigned depth) {
  const int q = divideDepth(numerator, depth);
  return q < 0 ? -((-q) >> 1) : q >> 1;
}

inline int wrapDelta(int a, int b) {
  int d = (a - b) & 127;
  if (d > 63) d -= 128;
  return d;
}

inline uint32_t noise(uint32_t seed, unsigned x, unsigned y) {
  return mix(seed ^ (x * 0x9e3779b9u) ^ (y * 0x85ebca6bu));
}

inline float clampUnit(float value) {
  return unit(value);
}

inline int horizonFor(int16_t row) {
  return row < 0 ? kDefaultHorizon : std::max(32, std::min(144, int(row)));
}

inline int routeCenterQ8(uint32_t yq8) {
  return 64 * 256 + sine(yq8 * 2u + 6100u) * (7 * 256) / 32768 +
         sine(yq8 * 4u + 16000u) * (2 * 256) / 32768;
}

constexpr SceneInfo kInfo = {
  "stormglass-v2j", "ICEFALL CHASM", "Glacier tunnel voxel flight",
  "A low route through blue ice shelves into a fractured, luminous meltwater lagoon.",
  "FLIGHT PACE", "EYE HEIGHT",
  {"DEEP BLUE", "MELTGLASS", "POLAR GLOW"},
  kArenaBytes, kDefaultSeed
};

class StormglassV2j final : public Scene {
 public:
  const SceneInfo& info() const override { return kInfo; }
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
    camera_x_q8_ = uint32_t(routeCenterQ8(camera_y_q8_)) & 0x7fffu;
    eye_ = kDefaultEye;
    horizon_ = kDefaultHorizon;
    horizon_override_ = -1;
    buildWorld();
    buildRoof();
    buildSky();
    project(nullptr);
    return !arena.failed();
  }

  void update(const FrameContext& frame) override {
    horizon_override_ = frame.horizon_row;
    horizon_ = horizonFor(frame.horizon_row);
    // Pace is a bounded world-speed control; defaults remain a slow glide.
    const unsigned speed = unsigned(clampUnit(frame.params.x) * 150.0f + 0.5f);
    camera_y_q8_ = (camera_y_q8_ + 72u + speed) & 0x7fffu;
    camera_x_q8_ = uint32_t(routeCenterQ8(camera_y_q8_)) & 0x7fffu;
    eye_ = 12 + int(clampUnit(frame.params.y) * 9.0f + 0.5f);
    const int before = routeCenterQ8((camera_y_q8_ - 512u) & 0x7fffu);
    const int after = routeCenterQ8((camera_y_q8_ + 512u) & 0x7fffu);
    yaw_ = uint32_t(std::max(-1700, std::min(1700, (after - before) * 23)));
    ++frame_;
    buildRoof();
    buildSky();
    project(frame.compute);
  }

  void setHorizonRow(int16_t row, const Parameters& parameters) override {
    horizon_override_ = row;
    horizon_ = horizonFor(row);
    eye_ = 12 + int(clampUnit(parameters.y) * 9.0f + 0.5f);
    buildRoof();
    buildSky();
    project(nullptr);
  }

  void renderSpan(int x, int y, int count, uint16_t* dst,
                  const RenderContext& render) const override {
    const unsigned row = unsigned(y);
    const uint8_t* source = image_ + row * unsigned(kWidth) + unsigned(x);
    for (int i = 0; i < count; ++i) {
      const unsigned px = unsigned(x + i);
      // The roof is in front of the distance field: its silhouette must
      // occlude the world behind it to read as an actual ice tunnel.
      if (row <= roof_edge_[px]) {
        const unsigned band = (row * 5u + px * 3u + (frame_ >> 3)) & 31u;
        unsigned roof = roof_base_[px];
        if (row + 3u >= roof_edge_[px]) roof += 34u;
        else if (band < 3u) roof += 12u;
        else if ((row + px / 3u) % 19u == 0u) roof += 8u;
        if (icicle_[px] && row + icicle_[px] >= roof_edge_[px] &&
            row <= roof_edge_[px]) roof = std::max(roof, 95u + ((px + frame_ / 5u) & 7u));
        dst[i] = render.palette[std::min(248u, roof)];
        continue;
      }
      const unsigned code = source[i];
      if (code) {
        dst[i] = render.palette[code];
        continue;
      }
      unsigned sky = sky_code_[row];
      const int dx = std::abs(int(px) - exit_center_[row]);
      if (row >= exit_top_[px] && row < unsigned(horizon_) && dx < exit_half_[row]) {
        const unsigned edge = unsigned(dx) * 28u / unsigned(std::max(1, int(exit_half_[row])));
        sky = std::max(sky, 126u + unsigned(horizon_ - int(row)) / 2u - std::min(28u, edge));
      }
      dst[i] = render.palette[std::min(248u, sky)];
    }
  }

  uint64_t stateHash() const override {
    uint64_t hash = hashBytes(height_, kHeightBytes);
    hash = hashBytes(material_, kMaterialBytes, hash);
    hash = hashBytes(image_, kImageBytes, hash);
    hash = hashBytes(roof_edge_.data(), roof_edge_.size(), hash);
    hash = hashBytes(roof_base_.data(), roof_base_.size(), hash);
    hash = hashBytes(icicle_.data(), icicle_.size(), hash);
    hash = hashBytes(sky_code_.data(), sky_code_.size(), hash);
    hash = hashBytes(exit_top_.data(), exit_top_.size(), hash);
    hash = hashBytes(exit_center_.data(), exit_center_.size(), hash);
    hash = hashBytes(exit_half_.data(), exit_half_.size(), hash);
    hash = hashWord(hash, seed_); hash = hashWord(hash, preset_);
    hash = hashWord(hash, frame_); hash = hashWord(hash, camera_x_q8_);
    hash = hashWord(hash, camera_y_q8_); hash = hashWord(hash, yaw_);
    hash = hashWord(hash, uint32_t(eye_)); hash = hashWord(hash, uint32_t(horizon_));
    return hashWord(hash, uint32_t(horizon_override_));
  }

 private:
  uint8_t* height_ = nullptr;
  uint8_t* material_ = nullptr;
  uint8_t* image_ = nullptr;
  std::array<uint8_t, kWidth> roof_edge_{};
  std::array<uint8_t, kWidth> roof_base_{};
  std::array<uint8_t, kWidth> icicle_{};
  std::array<uint8_t, kHeight> sky_code_{};
  std::array<uint8_t, kWidth> exit_top_{};
  std::array<uint8_t, kHeight> exit_center_{};
  std::array<uint8_t, kHeight> exit_half_{};
  uint32_t seed_ = kDefaultSeed;
  uint32_t frame_ = 0;
  uint32_t camera_x_q8_ = 0;
  uint32_t camera_y_q8_ = 0;
  uint32_t yaw_ = 0;
  unsigned preset_ = 0;
  int eye_ = kDefaultEye;
  int horizon_ = kDefaultHorizon;
  int horizon_override_ = -1;

  void storeMaterial(unsigned index, unsigned code) {
    uint8_t& packed = material_[index >> 1];
    if (index & 1u) packed = uint8_t((packed & 0x0fu) | ((code & 15u) << 4));
    else packed = uint8_t((packed & 0xf0u) | (code & 15u));
  }
  unsigned loadMaterial(unsigned index) const {
    return (material_[index >> 1] >> ((index & 1u) * 4u)) & 15u;
  }

  void buildWorld() {
    std::memset(material_, 0, kMaterialBytes);
    const uint32_t world_seed = seed_ ^ (preset_ * 0x27d4eb2du);
    for (unsigned y = 0; y < kSide; ++y) {
      const int route = (routeCenterQ8(y * 256u) >> 8) & 127;
      const bool lagoon_band = y >= 38u && y <= 96u;
      for (unsigned x = 0; x < kSide; ++x) {
        const unsigned index = y * kSide + x;
        const uint32_t n = noise(world_seed, x, y);
        const int dx = wrapDelta(int(x), route);
        const int cross = std::abs(dx);
        const int wav = sine(x * 896u + y * 640u + seed_) / 10000 +
                        sine(0u - x * 512u + y * 768u + preset_ * 5300u) / 16000;
        const int debris = int((n >> 27) & 3u);
        int h = 10 + wav + int((n >> 13) & 1u);
        unsigned mat = DeepChannel;

        const int half_width = 6 + sine(y * 740u + preset_ * 8000u) / 15000;
        if (cross <= half_width) {
          h = 9 + wav + int((n >> 11) & 3u);
          mat = cross <= 2 ? Meltwater : DeepChannel;
          if (lagoon_band && cross <= 2) mat = Lagoon;
        } else if (cross <= half_width + 5) {
          h = 16 + debris + std::max(0, wav);
          mat = ((x + y * 3u + (n >> 18)) & 7u) < 2u ? SnowLip : Shelf;
        } else {
          // Tall, fractured walls frame the route. Recess bands vary by side
          // and distance so the chasm reads as folded glacier, not rails.
          const int wall_rise = std::min(52, (cross - half_width - 5) * 3);
          const unsigned fold = unsigned((y + (dx < 0 ? 11 : 0) + preset_ * 5u) % 29u);
          const bool recess = fold < 5u && ((n >> 21) & 3u) != 0u;
          const int side_bias = dx < 0 ? 6 : -2;
          const int rib = sine(y * 1180u + (dx < 0 ? 0u : 15200u) + preset_ * 3800u) / 11000;
          h = 23 + wall_rise + int((n >> 22) & 7u) + wav * 2 + side_bias + rib;
          if (recess) h -= int((n >> 8) & 7u);
          h = (h / 2) * 2;
          if (cross >= 29 && ((n >> 24) & 7u) < 2u) h += 6;
          const int seam = (dx * 5 + int(y) * 3 + int((n >> 17) & 15u) + int(preset_ * 7u)) & 31;
          if (seam < 2 && cross > half_width + 8) mat = Fracture;
          else if (seam < 8 || (h > 47 && ((x + y) & 15u) < 3u)) mat = Strata;
          else if ((dx < 0 && ((n >> 19) & 7u) < 3u) || recess) mat = ShadowIce;
          else mat = BlueIce;
          if (lagoon_band && cross > 23 && cross < 34) mat = IceFloe;
        }

        // The lagoon clears the walls away from the central channel over a
        // broad distance, leaving two distant ice teeth as exit markers.
        if (lagoon_band && cross > half_width + 5) {
          h = 16 + int((n >> 15) & 5u);
          mat = ((n >> 22) & 15u) < 5u ? IceFloe : Lagoon;
        }

        // Distinct broken pans line the lagoon's shoulders, leaving the
        // bright central meltwater lane open. Diamond-ish arithmetic gives
        // each floe a stepped but non-rectangular planform.
        if (lagoon_band && cross >= 11 && cross <= 34) {
          const int cell_x = int(x % 16u) - 8;
          const int cell_y = int((y + (x / 16u) * 3u) % 12u) - 6;
          const int outline = std::abs(cell_x) + std::abs(cell_y) / 2;
          if (outline < 7 && ((n >> 22) & 7u) < 6u) {
            h = 13 + int((n >> 12) & 7u);
            mat = IceFloe;
          }
        }

        // Two tall split spires flank the exit. Their staggered blocks and
        // bright fracture faces survive the coarse map without a sprite.
        const int landmark_y = wrapDelta(int(y), 44);
        const int side_x = wrapDelta(int(x), (route + (dx < 0 ? -18 : 18)) & 127);
        if (std::abs(landmark_y) <= 6 && std::abs(side_x) <= 5) {
          const int peak = 31 + (5 - std::abs(side_x)) * 2 - std::abs(landmark_y);
          h = std::max(h, peak);
          mat = ((side_x + landmark_y) & 3) == 0 ? Fracture : ExitShard;
        }

        height_[index] = uint8_t(std::max(4, std::min(94, h)));
        storeMaterial(index, mat);
      }
    }
  }

  void buildRoof() {
    // Cached cave mouth and hanging shelves. A ragged center slot stays open
    // toward the luminous exit; the two blue shelves project inward overhead.
    for (unsigned x = 0; x < unsigned(kWidth); ++x) {
      const int ax = std::abs(int(x) - kWidth / 2);
      const uint32_t p = x * 173u + frame_ * 9u + seed_;
      const int ripple = sine(p) / 5200 + sine(p * 3u + 7000u) / 10000;
      int edge = 19 + (ax * 46 / (kWidth / 2)) + ripple;
      edge = std::max(3, std::min(horizon_ - 5, edge));
      roof_edge_[x] = uint8_t(edge);
      const uint32_t n = noise(seed_ ^ 0x51ed270bu, x / 4u, frame_ / 5u);
      roof_base_[x] = uint8_t((preset_ == 0 ? 53u : preset_ == 1 ? 66u : 73u) + ((n >> 25) & 7u));
      const unsigned icicle_hash = noise(seed_ ^ 0xa341316cu, x / 4u, preset_ + 9u);
      icicle_[x] = (ax > 34 && ((icicle_hash >> 26) & 7u) < 4u)
                       ? uint8_t(5u + ((icicle_hash >> 18) & 15u)) : uint8_t(0);
      const int top = horizon_ - 49 + ripple / 2;
      exit_top_[x] = uint8_t(std::max(0, top));
    }
    for (unsigned y = 0; y < unsigned(kHeight); ++y) {
      const int offset = sine(y * 83u + frame_ * 13u) / 20000;
      exit_center_[y] = uint8_t(std::max(0, std::min(kWidth - 1, kWidth / 2 + offset)));
      const int dist = std::max(0, 42 - std::abs(horizon_ - 10 - int(y)));
      exit_half_[y] = uint8_t(std::min(104, 38 + dist * 2));
    }
  }

  void buildSky() {
    for (unsigned y = 0; y < unsigned(kHeight); ++y) {
      const unsigned rise = y * 22u / unsigned(std::max(1, horizon_));
      unsigned code = 12u + rise;
      if (y + 4u >= unsigned(horizon_)) code += 16u;
      sky_code_[y] = uint8_t(std::min(72u, code));
    }
  }

  int materialIndex(unsigned material, int h, int light, unsigned wx, unsigned wy) const {
    int base = 0;
    switch (material) {
      case DeepChannel: base = 54 + h * 2; break;
      case Meltwater: base = 128 + int((wx * 7u + wy * 3u + (frame_ >> 2)) & 23u); break;
      case ShadowIce: base = 76 + (h & 23); break;
      case BlueIce: base = 104 + (h & 31); break;
      case Strata: base = 139 + (h & 19); break;
      case Fracture: base = 164 + int((wx * 3u + wy + (frame_ >> 2)) & 19u); break;
      case Shelf: base = 130 + (h & 25); break;
      case IceFloe: base = 108 + int((wx + wy * 3u) & 23u); break;
      case Lagoon: base = 150 + int((wx * 5u + wy * 7u + frame_ / 3u) & 25u); break;
      case ExitShard: base = 183 + ((wx + wy + frame_ / 5u) & 23u); break;
      case SnowLip: base = 165 + (h & 19); break;
      default: base = 70 + h; break;
    }
    if (preset_ == 1u) {
      if (material <= Meltwater || material == Lagoon) base += 19;
      else if (material >= BlueIce) base += 9;
    }
    if (preset_ == 2u) {
      if (material >= ShadowIce) base += 22;
      else if (material <= Meltwater) base += 7;
    }
    base += light;
    if ((material == Fracture || material == SnowLip || material == ExitShard) &&
        ((wx * 3u + wy * 5u + (frame_ >> 2)) & 15u) < 3u) base += 14;
    return std::max(1, std::min(244, base));
  }

  void projectColumns(unsigned begin, unsigned end) {
    const int yaw_s = sine(yaw_);
    const int yaw_c = sine(yaw_ + 16384u);
    for (unsigned column = begin; column < end; ++column) {
      const int screen_q15 = (int(column) * 2 - (kWidth - 1)) * 32768 / kRayProjection;
      const int ray_x = (yaw_s - yaw_c * screen_q15 / 32768) / 128;
      const int ray_y = (yaw_c + yaw_s * screen_q15 / 32768) / 128;
      uint32_t sx = camera_x_q8_ + uint32_t(ray_x);
      uint32_t sy = camera_y_q8_ + uint32_t(ray_y);
      int ceiling = kHeight;
      int previous_h = 0;
      for (unsigned depth = kDepthStep; depth <= kMaxDepth && ceiling > 0; depth += kDepthStep) {
        sx += uint32_t(ray_x); sy += uint32_t(ray_y);
        const unsigned wx = (sx >> 8) & 127u;
        const unsigned wy = (sy >> 8) & 127u;
        const unsigned index = wy * kSide + wx;
        const int h = height_[index];
        const unsigned mat = loadMaterial(index);
        const int top = std::max(0, std::min(kHeight - 1,
          horizon_ + divideScaledDepth((eye_ - h) * kFocal, depth)));
        if (top < ceiling) {
          const int hx = height_[wy * kSide + ((wx + 1u) & 127u)];
          const int hy = height_[((wy + 1u) & 127u) * kSide + wx];
          const int slope = std::max(-10, std::min(10, (h - hx) + (h - hy) / 2));
          const int light = std::max(-14, std::min(15, slope * 2 + 1));
          int code = materialIndex(mat, h, light, wx, wy);
          const int fog = std::max(0, int(depth) - 124) * 2;
          code += (61 - code) * std::min(168, fog) / 256;
          if (std::abs(h - previous_h) > 10 && mat >= ShadowIce && mat <= SnowLip)
            code = std::min(244, code + 12);
          const uint8_t body = uint8_t(std::max(1, std::min(255, code)));
          for (int y = ceiling - 1; y >= top; --y) {
            uint8_t pixel = body;
            if (y == top) pixel = uint8_t(std::min(255, int(body) + ((mat == Fracture || mat == SnowLip) ? 20 : 9)));
            else if (mat <= Meltwater || mat == Lagoon) {
              const unsigned ripple = (unsigned(y) * 7u + wx * 11u + wy * 3u + frame_ * 2u) & 31u;
              if (ripple < 4u) pixel = uint8_t(std::min(255, int(body) + 17));
              else if (ripple > 27u) pixel = uint8_t(std::max(1, int(body) - 6));
            } else if (mat == BlueIce && ((unsigned(y) + wx * 5u + wy * 3u) & 63u) < 3u) {
              pixel = uint8_t(std::min(255, int(body) + 22));
            }
            image_[unsigned(y) * unsigned(kWidth) + column] = pixel;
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
      struct Job { StormglassV2j* scene; } job{this};
      compute->forRows(unsigned(kWidth), [](void* context, unsigned begin, unsigned end) {
        static_cast<Job*>(context)->scene->projectColumns(begin, end);
      }, &job);
    }
  }
};

static_assert(sizeof(StormglassV2j) < 4096u, "v2j scene object unexpectedly large");

} // namespace

size_t stormglassV2jObjectBytes() { return sizeof(StormglassV2j); }
Scene* makeStormglassV2j() { return new (std::nothrow) StormglassV2j; }

}} // namespace visions::population
