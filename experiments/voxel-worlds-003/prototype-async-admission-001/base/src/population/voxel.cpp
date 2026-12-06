#include "visions/population/common.h"

namespace visions { namespace population {
namespace {
unsigned noise(uint32_t seed, int x, int y, unsigned cell) {
  const unsigned gx = unsigned(x) / cell, gy = unsigned(y) / cell;
  unsigned fx = (unsigned(x) % cell) * 256u / cell, fy = (unsigned(y) % cell) * 256u / cell;
  fx = fx * fx * (768u - 2u * fx) / 65536u; fy = fy * fy * (768u - 2u * fy) / 65536u;
  const unsigned period = 128u / cell;
  auto corner = [&](unsigned cx, unsigned cy) { return mix(seed ^ ((cx % period) * 73244475u) ^ ((cy % period) * 15267329u)) & 255u; };
  const unsigned a = (corner(gx, gy) * (256u - fx) + corner(gx + 1u, gy) * fx) >> 8;
  const unsigned b = (corner(gx, gy + 1u) * (256u - fx) + corner(gx + 1u, gy + 1u) * fx) >> 8;
  return (a * (256u - fy) + b * fy) >> 8;
}
class Voxel final : public Scene {
  uint8_t *height_ = nullptr, *image_ = nullptr;
  uint32_t angle_ = 0, frame_ = 0;
  int camera_x_ = 0, camera_y_ = 0;
  unsigned preset_ = 0;
  int horizon_override_ = -1;
  int highest_ = 0;
  void project(float altitude) {
    const int dir_x = sine(angle_ + 16384u), dir_y = sine(angle_);
    const int eye = std::max(highest_ + 12, 230 + int(altitude * 70.0f));
    const int horizon = horizon_override_ >= 0
      ? horizon_override_ / 2 : 40 + sine(angle_ * 2u) / 5000;
    std::fill(image_, image_ + 19200, uint8_t(0));
    for (int x = 0; x < 160; ++x) {
      const int ray_x = (dir_x - dir_y * (x - 80) / 95) / 128;
      const int ray_y = (dir_y + dir_x * (x - 80) / 95) / 128;
      int ceiling = 120;
      for (int z = 2; z <= 144 && ceiling > 0; ++z) {
        const int wx = ((camera_x_ + ray_x * z) >> 8) & 127;
        const int wy = ((camera_y_ + ray_y * z) >> 8) & 127;
        const int h = height_[wy * 128 + wx];
        const int top = std::max(0, horizon + (eye - h) * 35 / z);
        if (top >= ceiling) continue;
        const int slope = h - height_[wy * 128 + ((wx + 1) & 127)];
        int color;
        if (preset_ == 0 && h <= 104) color = 57 + ((wx + wy + int(frame_ / 3u)) & 3);
        else color = 55 + h / 2 + std::max(-26, std::min(34, slope * 3));
        color = (color * (140 - z / 2) + 48 * (z / 2)) / 140;
        for (int y = ceiling - 1; y >= top; --y) {
          const int elevation = eye - (y - horizon) * z / 35;
          const int strata = preset_ == 2 ? ((elevation & 15) < 2 ? -23 : 0) : ((elevation + h / 4) % 11 < 2 ? -14 : 0);
          const int grain = int(mix(uint32_t(wx * 153 + wy * 457 + elevation)) & 3u) - 1;
          const int edge_light = y == top ? 14 : 0;
          image_[y * 160 + x] = uint8_t(std::max(40, std::min(250, color + strata + grain + edge_light)));
        }
        ceiling = top;
      }
    }
  }
 public:
  const SceneInfo& info() const override { return kInfo[VoxelIndex]; }
  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    height_ = arena.array<uint8_t>(16384); image_ = arena.array<uint8_t>(19200);
    if (!height_ || !image_) return false;
    preset_ = preset % 3; frame_ = 0; highest_ = 0; angle_ = mix(seed) & 65535u;
    horizon_override_ = -1;
    camera_x_ = 43 * 256; camera_y_ = 37 * 256;
    for (int y = 0; y < 128; ++y) for (int x = 0; x < 128; ++x) {
      const int coarse = int(noise(seed, x, y, 32)), medium = int(noise(seed ^ 331u, x, y, 16));
      const int fine = int(noise(seed ^ 739u, x, y, 4));
      int h;
      if (preset_ == 0) h = std::max(104, 38 + (coarse * 5 + medium * 3 + fine) / 11);
      else if (preset_ == 1) h = 70 + wave(uint32_t(x * 1800 + y * 240 + medium * 35)) / 3 + coarse / 4;
      else {
        const bool wall = (x & 7) > 1 && (y & 7) > 1;
        h = wall ? 80 + int(mix(seed ^ uint32_t((x >> 3) + (y >> 3) * 17)) & 127u) : 53;
      }
      height_[y * 128 + x] = uint8_t(clamp8(h));
      highest_ = std::max(highest_, clamp8(h));
    }
    project(0.5f); return true;
  }
  void setHorizonRow(int16_t row, const Parameters& parameters) override {
    horizon_override_ = row;
    project(unit(parameters.y));
  }
  void update(const FrameContext& f) override {
    horizon_override_ = f.horizon_row;
    angle_ += uint32_t(int((unit(f.params.x) - 0.5f) * 450.0f) + 17);
    camera_x_ = (camera_x_ + sine(angle_ + 16384u) / 500) & 32767;
    camera_y_ = (camera_y_ + sine(angle_) / 500) & 32767;
    ++frame_; project(unit(f.params.y));
  }
  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& r) const override {
    const int sun_x = 228 + sine(angle_ / 2u) / 1400, sun_y = 37 + sine(angle_) / 4000;
    for (int k = 0; k < count; ++k) {
      const int px = x + k;
      const unsigned terrain = sample2(image_, px, y);
      if (terrain) { dst[k] = r.palette[terrain]; continue; }
      const unsigned sky = unsigned(12 + std::min(y, 120) / 3);
      uint16_t c = r.palette[sky];
      const int dx = px - sun_x, dy = y - sun_y, d2 = dx * dx + dy * dy;
      if (d2 < 1156) c = mix565(c, r.palette[205], unsigned(1156 - d2) * 185u / 1156u);
      if (d2 < 110) c = r.palette[234];
      if (y < 55 && (mix(uint32_t(px + y * 320)) & 2047u) == 5u) c = r.palette[165];
      dst[k] = c;
    }
  }
  uint64_t stateHash() const override {
    uint64_t h = hashBytes(height_, 16384); h = hashBytes(image_, 19200, h);
    h = hashWord(h, angle_); h = hashWord(h, uint32_t(camera_x_)); h = hashWord(h, uint32_t(camera_y_));
    h = hashWord(h, uint32_t(horizon_override_)); return hashWord(h, frame_);
  }
};
}
Scene* makeVoxel() { return new(std::nothrow) Voxel; }
}} // namespace visions::population
