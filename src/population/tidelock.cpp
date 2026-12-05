#include "visions/population/common.h"
#include "visions/population/signed_quotient_stepper.h"
#include <array>
#include "visions/population/voxel_projection.h"

namespace visions { namespace population {
namespace {
enum Material : uint8_t { Air, Water, Mud, Sand, Strata, Basalt, Crystal };
constexpr unsigned kMapSide = 128;
constexpr int kMapQ8 = int(kMapSide) * 256;
constexpr unsigned kMaxDepth = 124;
constexpr int kFocal = 220;

constexpr std::array<uint16_t, kMaxDepth + 1> makeDepthReciprocals() {
  std::array<uint16_t, kMaxDepth + 1> values{};
  for (unsigned z = 2; z <= kMaxDepth; ++z) values[z] = uint16_t(65536u / z);
  return values;
}
constexpr auto kDepthReciprocal = makeDepthReciprocals();

int divideByDepth(int numerator, unsigned depth) {
  const bool negative = numerator < 0;
  const unsigned magnitude = unsigned(negative ? -numerator : numerator);
  unsigned quotient = (magnitude * kDepthReciprocal[depth]) >> 16;
  while (quotient * depth > magnitude) --quotient;
  while ((quotient + 1u) * depth <= magnitude) ++quotient;
  return negative ? -int(quotient) : int(quotient);
}

unsigned terrainNoise(uint32_t seed, int x, int y, unsigned cell) {
  const unsigned gx = unsigned(x) / cell, gy = unsigned(y) / cell;
  unsigned fx = (unsigned(x) % cell) * 256u / cell;
  unsigned fy = (unsigned(y) % cell) * 256u / cell;
  fx = fx * fx * (768u - 2u * fx) / 65536u;
  fy = fy * fy * (768u - 2u * fy) / 65536u;
  const unsigned period = kMapSide / cell;
  const auto corner = [&](unsigned cx, unsigned cy) {
    return mix(seed ^ ((cx % period) * 73244475u) ^ ((cy % period) * 15267329u)) & 255u;
  };
  const unsigned a = (corner(gx, gy) * (256u - fx) + corner(gx + 1u, gy) * fx) >> 8;
  const unsigned b = (corner(gx, gy + 1u) * (256u - fx) + corner(gx + 1u, gy + 1u) * fx) >> 8;
  return (a * (256u - fy) + b * fy) >> 8;
}

int wrappedDistanceQ8(int position_q8, int center_q8) {
  int distance = std::abs(position_q8 - center_q8);
  if (distance > kMapQ8) distance %= kMapQ8;
  return std::min(distance, kMapQ8 - distance);
}

int centerlineQ8(unsigned preset, int y_q8) {
  // `sine` wraps every 65,536 phase units. One map circuit is 128 * 256
  // Q8 units, so scale by 2 to make exactly one turn over the map. A scale of
  // 512 aliases each integer row to the same phase (two full turns per row).
  const uint32_t phase = uint32_t(y_q8) * 2u;
  int center = 64 * 256;
  if (preset == 0) {
    center += sine(phase) * (4 * 256) / 32768;
    center += sine(phase * 2u + 12300u) * (2 * 256) / 32768;
  } else if (preset == 1) {
    center += sine(phase * 2u + 7200u) * (3 * 256) / 32768;
    center += sine(phase * 3u + 18100u) * (1 * 256) / 32768;
  } else {
    center += sine(phase) * (6 * 256) / 32768;
    center += sine(phase * 2u + 9100u) * (2 * 256) / 32768;
  }
  return center;
}

struct CanyonProfile {
  int water, bank, flood, wall, step;
  int water_height, floor_height, terrace_height, terrace_step, plateau_height;
};

CanyonProfile profile(unsigned preset) {
  if (preset == 1) return {2, 5, 14, 39, 3, 44, 55, 76, 19, 184};
  if (preset == 2) return {4, 8, 24, 52, 5, 48, 56, 63, 15, 162};
  return {3, 6, 20, 48, 4, 45, 54, 64, 17, 174};
}

int materialBase(unsigned material, unsigned preset) {
  switch (material) {
    case Water: return preset == 1 ? 184 : preset == 2 ? 190 : 188;
    case Mud: return preset == 1 ? 35 : preset == 2 ? 55 : 45;
    case Sand: return preset == 1 ? 65 : preset == 2 ? 101 : 83;
    case Strata: return preset == 1 ? 104 : preset == 2 ? 133 : 120;
    case Basalt: return preset == 1 ? 73 : preset == 2 ? 101 : 88;
    case Crystal: return preset == 1 ? 188 : preset == 2 ? 215 : 204;
    default: return 0;
  }
}

class Tidelock final : public Scene {
  // Exactly the established voxel-world Arena shape: 16,384 height bytes,
  // 8,192 packed material bytes and 76,800 indexed output bytes.
  uint8_t *height_ = nullptr, *material_ = nullptr, *image_ = nullptr;
  uint32_t seed_ = 0, frame_ = 0, angle_ = 16384u;
  int camera_x_ = 64 * 256, camera_y_ = 11 * 256;
  unsigned preset_ = 0;
  int horizon_override_ = -1;
#if !defined(ARDUINO)
  const bool grouped_columns_;
#endif

  void storeMaterial(unsigned index, unsigned material) {
    uint8_t& packed = material_[index >> 1];
    if (index & 1u) packed = uint8_t((packed & 0x0fu) | ((material & 0x0fu) << 4));
    else packed = uint8_t((packed & 0xf0u) | (material & 0x0fu));
  }

  unsigned loadMaterial(unsigned index) const {
    return (material_[index >> 1] >> ((index & 1u) * 4u)) & 0x0fu;
  }

  void buildWorld() {
    const CanyonProfile p = profile(preset_);
    const int water_q8 = p.water * 256, bank_q8 = p.bank * 256;
    const int flood_q8 = p.flood * 256, wall_q8 = p.wall * 256;
    for (int y = 0; y < int(kMapSide); ++y) {
      const int center = centerlineQ8(preset_, y * 256);
      for (int x = 0; x < int(kMapSide); ++x) {
        const unsigned index = unsigned(y * int(kMapSide) + x);
        const int distance = wrappedDistanceQ8(x * 256, center);
        const int coarse = int(terrainNoise(seed_, x, y, 32));
        const int medium = int(terrainNoise(seed_ ^ 0x51ed270bu, x, y, 16));
        const int fine = int(terrainNoise(seed_ ^ 0x9e3779b9u, x, y, 4));
        int height = p.floor_height;
        unsigned material = Sand;

        if (distance <= water_q8) {
          material = Water;
          height = p.water_height + medium / 100;
        } else if (distance <= bank_q8) {
          material = Mud;
          height = p.water_height + 3 + medium / 24;
        } else if (distance <= flood_q8) {
          material = distance < (p.flood - 3) * 256 ? Sand : Mud;
          height = p.floor_height + medium / 22 + fine / 48;
        } else if (distance <= wall_q8) {
          const int tier = std::min(6, (distance - flood_q8) / (p.step * 256));
          height = p.terrace_height + tier * p.terrace_step + coarse / 28 + medium / 42;
          height = (height / 4) * 4;
          material = tier < (preset_ == 1 ? 2 : 4) ? Strata : Basalt;
        } else {
          height = p.plateau_height + coarse / 9 + medium / 24 + fine / 48;
          height = (height / 10) * 10;
          material = Basalt;
        }

        // Sparse crystal needles interrupt the terrace silhouette. Their
        // deterministic locations are encoded in the existing material map.
        const unsigned spacing = preset_ == 1 ? 34u : preset_ == 2 ? 46u : 40u;
        const unsigned row_phase = unsigned(mix(seed_ ^ uint32_t(y / int(spacing))) % spacing);
        const bool shard_row = unsigned(y) % spacing == row_phase;
        if (shard_row && distance > flood_q8 && distance < wall_q8) {
          const int side = (mix(seed_ ^ uint32_t(y / int(spacing)) * 0x9e3779b9u) & 1u) ? 1 : -1;
          const int shard_distance = (p.flood + 2 + int((seed_ >> (y & 15)) & 3u)) * 256;
          const int shard_center = center + side * shard_distance;
          const int shard_dx = std::abs(x * 256 - shard_center);
          if (shard_dx < 512) {
            height = std::max(height, shard_dx < 256 ? 88 + int(preset_ * 5u) : 72);
            material = Crystal;
          }
        }

        height_[index] = uint8_t(clamp8(height));
        storeMaterial(index, material);
      }
    }
  }

  int cameraEye(float altitude) const {
    const unsigned y = unsigned(unit(altitude) * 255.0f + 0.5f);
    return 58 + int(y * 8u / 255u);
  }

  void projectColumns(int eye, unsigned work_begin, unsigned work_end, bool interleave) {
    const int dir_x = sine(angle_ + 16384u), dir_y = sine(angle_);
    const int horizon = horizon_override_ >= 0
      ? horizon_override_ : 66 + sine(angle_ * 2u) / 18000;
    for (unsigned work = work_begin; work < work_end; ++work) {
      const int x = int(voxelColumn(work, interleave,
#if !defined(ARDUINO)
                                    grouped_columns_
#else
                                    false
#endif
                                    ));
      const int ray_x = (dir_x - dir_y * (x - kWidth / 2) / kFocal) / 128;
      const int ray_y = (dir_y + dir_x * (x - kWidth / 2) / kFocal) / 128;
      int sample_x = camera_x_ + ray_x * 2;
      int sample_y = camera_y_ + ray_y * 2;
      int ceiling = kHeight;
      for (unsigned z = 2; z <= kMaxDepth && ceiling > 0; ++z) {
        const int wx = (sample_x >> 8) & 127;
        const int wy = (sample_y >> 8) & 127;
        sample_x += ray_x;
        sample_y += ray_y;
        const unsigned map_index = unsigned(wy * int(kMapSide) + wx);
        const int height = height_[map_index];
        const int numerator = (eye - height) * kFocal;
        if (!voxelVisible(numerator, int(z), ceiling - horizon)) continue;
        const unsigned material = loadMaterial(map_index);
        if (material == Air) continue;
        const int top = std::max(0, horizon + divideByDepth(numerator, z));

        const int fog_mix = std::min(224, std::max(0, int(z) - 32) * 2);
        const int fog_target = preset_ == 1 ? 45 : preset_ == 2 ? 69 : 49;
        const int light_dx = height - height_[wy * int(kMapSide) + ((wx + 1) & 127)];
        const int light_dy = height - height_[((wy + 1) & 127) * int(kMapSide) + wx];
        const int light = std::max(0, std::min(42, 14 + light_dx * 2 - light_dy * 2));
        const int ripple = material == Water
          ? sine(uint32_t(wx * 3100 + wy * 870) + (frame_ >> 2) * 29u) / 5100
          : 0;
        const int base = materialBase(material, preset_);

        int body = base + light + ripple;
        if (material == Crystal && ((wx * 7 + wy * 3 + int(frame_ >> 3)) & 7) < 2)
          body += 24;
        const int plain = voxelFog(body, fog_target, fog_mix);
        const auto put = [&](int y, int color) {
          image_[y * kWidth + x] = uint8_t(std::max(1, std::min(255, color + (y == top ? 13 : 0))));
        };
        if (material == Strata || material == Basalt) {
          const int dark = voxelFog(body - (material == Basalt ? 12 : 19), fog_target, fog_mix);
          const int bright = voxelFog(body + 9, fog_target, fog_mix);
          int y = ceiling - 1;
          detail::SignedQuotientStepper elevation(y - horizon, z, kFocal);
          for (; y >= top; --y) {
            const int row_elevation = elevation.atEye(eye);
            const int band = (row_elevation + wx * 3 + wy * 2) & 31;
            put(y, band < 3 ? dark : (band >= 14 && band < 17 ? bright : plain));
            elevation.descend();
          }
        } else if (material == Sand) {
          const int dark = voxelFog(body - 7, fog_target, fog_mix);
          int y = ceiling - 1;
          detail::SignedQuotientStepper elevation(y - horizon, z, kFocal);
          for (; y >= top; --y) {
            const int row_elevation = elevation.atEye(eye);
            put(y, ((row_elevation + wx + wy) & 15) < 2 ? dark : plain);
            elevation.descend();
          }
        } else {
          for (int y = ceiling - 1; y > top; --y) put(y, plain);
          put(top, plain);
        }
        ceiling = top;
      }
    }
  }

  void project(float altitude, ComputeExecutor* compute = nullptr) {
    std::fill(image_, image_ + kWidth * kHeight, uint8_t(0));
    const int eye = cameraEye(altitude);
    if (!compute) {
      projectColumns(eye, 0, kWidth, false);
      return;
    }
    struct ProjectionJob { Tidelock* scene; int eye; } job{this, eye};
    compute->forRows(kWidth, [](void* context, unsigned begin, unsigned end) {
      auto& work = *static_cast<ProjectionJob*>(context);
      work.scene->projectColumns(work.eye, begin, end, true);
    }, &job);
  }

  void followRoute() {
    camera_x_ = centerlineQ8(preset_, camera_y_) & 32767;
    const int tangent_delta = centerlineQ8(preset_, camera_y_ + 256) -
                              centerlineQ8(preset_, camera_y_ - 256);
    const int yaw_shift = std::max(-5200, std::min(5200, tangent_delta * 20));
    angle_ = uint32_t(16384 - yaw_shift);
  }

 public:
  explicit Tidelock(bool grouped_columns = false)
#if !defined(ARDUINO)
      : grouped_columns_(grouped_columns)
#endif
  { (void)grouped_columns; }
  const SceneInfo& info() const override { return kInfo[TidelockIndex]; }
  bool supportsParallelUpdate() const override { return true; }

  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    height_ = arena.array<uint8_t>(kMapSide * kMapSide);
    material_ = arena.array<uint8_t>(kMapSide * kMapSide / 2);
    image_ = arena.array<uint8_t>(kWidth * kHeight);
    if (!height_ || !material_ || !image_) return false;
    preset_ = preset % kPresetCount;
    horizon_override_ = -1;
    seed_ = seed ? seed : kInfo[TidelockIndex].default_seed;
    frame_ = 0;
    camera_y_ = 11 * 256;
    buildWorld();
    followRoute();
    project(0.5f);
    return !arena.failed();
  }

  void setHorizonRow(int16_t row, const Parameters& parameters) override {
    horizon_override_ = row;
    project(parameters.y);
  }

  void update(const FrameContext& frame) override {
    horizon_override_ = frame.horizon_row;
    const unsigned speed_parameter = unsigned(unit(frame.params.x) * 255.0f + 0.5f);
    const int speed_q8 = 76 + int(speed_parameter * 88u / 255u);
    camera_y_ = (camera_y_ + speed_q8) & 32767;
    followRoute();
    ++frame_;
    project(frame.params.y, frame.compute);
  }

  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& render) const override {
    const int sun_x = (preset_ == 1 ? 92 : preset_ == 2 ? 250 : 222) + sine(angle_ / 3u) / 2400;
    const int sun_y = 31 + sine(angle_) / 5000;
    for (int k = 0; k < count; ++k) {
      const int px = x + k;
      const unsigned terrain = image_[y * kWidth + px];
      if (terrain) {
        dst[k] = render.palette[terrain];
        continue;
      }
      const unsigned sky_index = preset_ == 1
        ? unsigned(7 + std::min(y, 120) / 4)
        : preset_ == 2 ? unsigned(18 + std::min(y, 126) / 3)
                       : unsigned(12 + std::min(y, 120) / 3);
      uint16_t color = render.palette[sky_index];
      const int dx = px - sun_x, dy = y - sun_y;
      const int d2 = dx * dx + dy * dy;
      const unsigned glow_index = preset_ == 1 ? 186u : preset_ == 2 ? 221u : 205u;
      const unsigned core_index = preset_ == 1 ? 218u : preset_ == 2 ? 247u : 235u;
      if (d2 < 900) color = mix565(color, render.palette[glow_index], unsigned(900 - d2) * 170u / 900u);
      if (d2 < 90) color = render.palette[core_index];
      if (y < 48 && (mix(uint32_t(px * 271 + y * 353 + preset_ * 97)) & 2047u) == 5u)
        color = mix565(color, render.palette[156], 96);
      dst[k] = color;
    }
  }

  uint64_t stateHash() const override {
    uint64_t hash = hashBytes(height_, kMapSide * kMapSide);
    hash = hashBytes(material_, kMapSide * kMapSide / 2, hash);
    hash = hashBytes(image_, kWidth * kHeight, hash);
    hash = hashWord(hash, seed_);
    hash = hashWord(hash, preset_);
    hash = hashWord(hash, camera_x_);
    hash = hashWord(hash, camera_y_);
    hash = hashWord(hash, angle_);
    hash = hashWord(hash, uint32_t(horizon_override_));
    return hashWord(hash, frame_);
  }
};
} // namespace

Scene* makeTidelock() { return new(std::nothrow) Tidelock; }
#if !defined(ARDUINO)
Scene* makeTidelockGrouped() { return new(std::nothrow) Tidelock(true); }
#endif
}} // namespace visions::population
