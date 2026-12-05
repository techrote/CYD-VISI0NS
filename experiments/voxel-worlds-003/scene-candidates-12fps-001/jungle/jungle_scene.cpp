#include "jungle_scene.h"
#include "visions/population/common.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <new>

namespace visions { namespace population { namespace jungle_candidate {
namespace {

constexpr unsigned kSide = 128u;
constexpr unsigned kCells = kSide * kSide;
constexpr unsigned kHeightBytes = kCells;
constexpr unsigned kMaterialBytes = kCells / 2u;
constexpr unsigned kFrameBytes = unsigned(kWidth) * unsigned(kHeight);
constexpr unsigned kDepthStep = 2u;
constexpr unsigned kMaxDepth = 56u;
constexpr unsigned kMinTerrainDepth = 16u;
constexpr unsigned kTreeCount = 80u;
constexpr unsigned kMaxSpritesPerFrame = 24u;
constexpr unsigned kMaxTreeInsertionShifts = kTreeCount * kMaxSpritesPerFrame;
constexpr int kFocal = 176;
constexpr int kVerticalFocal = 56;
constexpr unsigned kMaxScreenTreeHeight = 142u;
constexpr unsigned kMaxCrownHalfWidth = 48u;
constexpr int kDefaultHorizon = 60;
constexpr int kMinHorizon = 32;
constexpr int kMaxHorizon = 144;
constexpr size_t kStateBytes = kHeightBytes + kMaterialBytes + kFrameBytes;
constexpr unsigned kTerrainPlanes = (kMaxDepth - kMinTerrainDepth) / kDepthStep + 1u;
constexpr unsigned kMaxCrownRows = (kMaxScreenTreeHeight * 3u / 4u + 1u) / 2u;
constexpr unsigned kMaxCrownBlocksPerRow = kMaxCrownHalfWidth + 1u;
constexpr unsigned kMaxCrownPixelWrites = kMaxCrownRows * kMaxCrownBlocksPerRow * 4u;
constexpr unsigned kMaxTrunkPixelWrites = (kMaxScreenTreeHeight / 2u) * 2u * 11u;
constexpr unsigned kMaxBranchPixelWrites = 24u;
constexpr unsigned kMaxSpritePixelWrites = kMaxCrownPixelWrites + kMaxTrunkPixelWrites + kMaxBranchPixelWrites;

static_assert(kStateBytes == 101376u, "jungle candidate arena budget changed");
static_assert(kMaxDepth % kDepthStep == 0u, "depth rows must remain evenly bounded");
static_assert(kTerrainPlanes == 21u && kTerrainPlanes * unsigned(kWidth) == 6720u,
              "terrain sample bound changed");
static_assert(kMaxTreeInsertionShifts == 1920u,
              "nearest-tree selection shift bound changed");
static_assert(kMaxCrownPixelWrites == 10388u && kMaxSpritePixelWrites == 11974u,
              "tree sprite pixel-write bound changed");
static_assert(kMaxSpritesPerFrame * kMaxSpritePixelWrites == 287376u,
              "sprite work must remain under its documented ceiling");

enum Material : unsigned { Water, Mud, Stone, Moss, Fern, Soil, Root }; // 4-bit packed.

struct Tree {
  uint16_t x_q8;
  uint16_t y_q8;
  uint8_t height;
  uint8_t crown_radius;
  uint8_t type;
  uint8_t id;
};
static_assert(sizeof(Tree) == 8u, "tree descriptor budget changed");

struct VisibleTree {
  const Tree* tree = nullptr;
  uint16_t depth_q8 = 0;
};

struct Rgb { uint8_t r, g, b; };

constexpr Rgb kGround[3][7][6] = {
  { // emerald creek
    {{6,35,40},{10,52,58},{18,79,80},{33,112,100},{61,148,121},{117,183,148}},
    {{37,37,31},{53,51,39},{76,69,47},{104,92,55},{138,118,69},{165,139,86}},
    {{42,52,48},{59,72,59},{82,93,67},{111,116,73},{143,139,84},{172,158,103}},
    {{10,43,33},{17,62,39},{27,86,48},{42,112,61},{65,137,76},{91,159,91}},
    {{7,35,30},{12,54,37},{21,76,46},{34,103,58},{51,128,70},{74,151,85}},
    {{31,40,34},{45,55,41},{65,72,48},{88,93,56},{115,116,67},{142,137,80}},
    {{31,48,37},{43,66,45},{60,87,54},{82,109,64},{104,132,77},{130,153,93}}
  },
  { // amberbreak
    {{36,47,47},{55,68,62},{78,89,71},{108,114,82},{143,145,98},{179,170,123}},
    {{48,39,30},{70,51,35},{94,66,39},{123,83,43},{153,103,50},{181,125,61}},
    {{51,49,41},{75,68,51},{102,88,60},{132,108,68},{162,132,79},{190,154,94}},
    {{33,49,30},{51,69,36},{73,91,42},{100,117,50},{128,143,61},{157,166,78}},
    {{26,42,28},{43,61,34},{64,82,41},{89,107,49},{116,133,60},{144,158,74}},
    {{46,47,35},{66,65,43},{89,84,50},{116,106,58},{145,130,69},{173,153,81}},
    {{39,51,35},{57,71,43},{79,94,52},{105,118,62},{132,143,75},{160,166,91}}
  },
  { // deep-cyan twilight
    {{3,30,49},{5,46,69},{9,67,89},{16,91,107},{30,121,129},{70,159,159}},
    {{24,30,38},{31,42,50},{43,59,65},{60,80,81},{82,104,98},{111,132,115}},
    {{28,45,57},{37,60,73},{51,79,90},{69,102,108},{94,128,126},{124,153,145}},
    {{5,37,39},{7,52,50},{11,72,63},{17,93,75},{26,117,89},{40,143,105}},
    {{4,30,37},{6,43,47},{9,61,58},{14,81,69},{22,104,82},{34,130,98}},
    {{20,35,46},{27,49,60},{38,67,75},{52,88,91},{72,112,109},{99,139,129}},
    {{21,40,46},{29,55,60},{42,73,75},{59,95,92},{78,119,111},{103,145,132}}
  }
};

constexpr Rgb kCanopy[3][4] = {
  {{5,31,29},{9,54,36},{18,91,48},{43,139,73}},
  {{28,37,26},{53,67,31},{91,105,41},{153,155,60}},
  {{3,24,38},{5,43,56},{10,75,77},{27,117,111}}
};
constexpr Rgb kTrunk[3][3] = {
  {{48,35,27},{87,57,38},{133,91,56}},
  {{56,39,29},{101,67,41},{155,104,57}},
  {{29,37,45},{58,66,68},{94,101,91}}
};
constexpr Rgb kSky[3][5] = {
  {{3,12,24},{5,24,34},{12,47,52},{38,88,83},{110,142,119}},
  {{17,17,33},{42,37,48},{94,66,57},{164,112,72},{218,163,102}},
  {{1,9,24},{2,20,42},{5,38,66},{11,70,91},{40,120,126}}
};

uint16_t pack565(Rgb c) { return rgb565(c.r, c.g, c.b); }

uint8_t noise(uint32_t seed, int x, int y, unsigned cell) {
  const unsigned ux = unsigned(x) & 127u, uy = unsigned(y) & 127u;
  const unsigned gx = ux / cell, gy = uy / cell;
  const unsigned fx0 = (ux % cell) * 256u / cell;
  const unsigned fy0 = (uy % cell) * 256u / cell;
  const unsigned fx = fx0 * fx0 * (768u - 2u * fx0) / 65536u;
  const unsigned fy = fy0 * fy0 * (768u - 2u * fy0) / 65536u;
  const unsigned period = 128u / cell;
  const auto corner = [&](unsigned cx, unsigned cy) {
    return mix(seed ^ ((cx % period) * 73244475u) ^ ((cy % period) * 15267329u)) & 255u;
  };
  const unsigned a = (corner(gx, gy) * (256u - fx) + corner(gx + 1u, gy) * fx) >> 8;
  const unsigned b = (corner(gx, gy + 1u) * (256u - fx) + corner(gx + 1u, gy + 1u) * fx) >> 8;
  return uint8_t((a * (256u - fy) + b * fy) >> 8);
}

int wrapQ8(int v) { return v & 32767; }
int wrapDiffQ8(int v) {
  v &= 32767;
  return v >= 16384 ? v - 32768 : v;
}

int centerlineQ8(int y_q8) {
  const uint32_t phase = uint32_t(y_q8) * 2u;
  const int broad = sine(phase) * (11 * 256) / 32768;
  const int quick = sine(phase * 3u + 7100u) * (4 * 256) / 32768;
  return 64 * 256 + broad + quick;
}

unsigned materialAt(const uint8_t* packed, unsigned cell) {
  const uint8_t byte = packed[cell >> 1];
  return (cell & 1u) ? (byte >> 4) : (byte & 15u);
}

void setMaterial(uint8_t* packed, unsigned cell, unsigned material) {
  uint8_t& byte = packed[cell >> 1];
  const uint8_t nibble = uint8_t(material & 15u);
  if (cell & 1u) byte = uint8_t((byte & 15u) | (nibble << 4));
  else byte = uint8_t((byte & 240u) | nibble);
}

class JungleScene final : public Scene {
  uint8_t* height_ = nullptr;
  uint8_t* material_ = nullptr;
  uint8_t* image_ = nullptr;
  std::array<Tree, kTreeCount> trees_{};
  std::array<uint16_t, 256> colors_{};
  uint32_t frame_ = 0;
  uint32_t seed_ = 0;
  int camera_x_q8_ = 64 * 256;
  int camera_y_q8_ = 0;
  int horizon_ = kDefaultHorizon;
  int eye_ = 35;
  unsigned preset_ = 0;

  const SceneInfo info_ = {
    "junglecandidate", "VERDANT SINK", "Voxel forest flythrough",
    "Low flight through a winding creek corridor beneath layered voxel canopies.",
    "ROUTE PACE", "CAMERA HEIGHT",
    {"Mosslight Gorge", "Amberbreak Hollow", "Deep Cyan Basin"},
    kStateBytes, 0x4a554e47u
  };

  void buildPalette() {
    colors_.fill(pack565({3, 10, 20}));
    // Sky ramp occupies 0..15; terrain has 6 intensity bands per material.
    for (unsigned i = 0; i < 16u; ++i) {
      const unsigned q = i * 4u;
      unsigned stop = std::min(3u, q / 16u);
      const unsigned t = q - stop * 16u;
      const Rgb a = kSky[preset_][stop], b = kSky[preset_][stop + 1u];
      const Rgb c = {uint8_t((unsigned(a.r) * (16u - t) + unsigned(b.r) * t + 8u) >> 4),
                     uint8_t((unsigned(a.g) * (16u - t) + unsigned(b.g) * t + 8u) >> 4),
                     uint8_t((unsigned(a.b) * (16u - t) + unsigned(b.b) * t + 8u) >> 4)};
      colors_[i] = pack565(c);
    }
    for (unsigned m = 0; m < 7u; ++m)
      for (unsigned s = 0; s < 6u; ++s)
        colors_[16u + m * 24u + s] = pack565(kGround[preset_][m][s]);
    for (unsigned t = 0; t < 4u; ++t) colors_[192u + t] = pack565(kCanopy[preset_][t]);
    for (unsigned t = 0; t < 3u; ++t) colors_[200u + t] = pack565(kTrunk[preset_][t]);
  }

  void buildWorld() {
    for (int y = 0; y < int(kSide); ++y) {
      const int center = (centerlineQ8(y * 256) >> 8) & 127;
      for (int x = 0; x < int(kSide); ++x) {
        int d = std::abs(x - center);
        d = std::min(d, 128 - d);
        const int coarse = noise(seed_, x, y, 32);
        const int mid = noise(seed_ ^ 0x531u, x, y, 16);
        const int grain = noise(seed_ ^ 0x93du, x, y, 4);
        unsigned m;
        int h;
        if (d < 3) {
          m = Water; h = 12 + int(mid / 85u);
        } else if (d < 6) {
          m = Mud; h = 16 + int(grain / 85u);
        } else if (d < 9) {
          m = (grain > 180u) ? Stone : Root; h = 20 + int(mid / 45u) + int(grain / 70u);
        } else if (d < 16) {
          m = (grain > 184u) ? Stone : (d < 12 ? Moss : Fern);
          h = 22 + int(coarse / 35u) + int(mid / 60u) + int(grain / 80u);
        } else if (d < 34) {
          m = (grain > 198u) ? Root : Fern;
          h = 25 + int(coarse / 24u) + int(mid / 64u) + int(grain / 90u);
        } else {
          m = (grain > 205u) ? Stone : (grain > 130u ? Moss : Soil);
          h = 28 + int(coarse / 24u) + int(mid / 50u) + int(grain / 80u);
        }
        const unsigned index = unsigned(y) * kSide + unsigned(x);
        height_[index] = uint8_t(std::max(0, std::min(255, h)));
        setMaterial(material_, index, m);
      }
    }
  }

  void buildTrees() {
    for (unsigned i = 0; i < kTreeCount; ++i) {
      const uint32_t r = mix(seed_ ^ (0x9e3779b9u * (i + 1u)));
      const int y = int((i * 47u + 13u) & 127u);
      const int center = (centerlineQ8(y * 256) >> 8) & 127;
      const unsigned side = (r >> 29) & 1u;
      const unsigned reach = 8u + ((r >> 8) % 24u);
      const int x = (center + (side ? int(reach) : -int(reach)) + 128) & 127;
      trees_[i] = Tree{uint16_t(x * 256), uint16_t(y * 256),
                       uint8_t(50u + ((r >> 16) % 31u)),
                       uint8_t(7u + ((r >> 23) % 7u)),
                       uint8_t((r >> 27) & 3u), uint8_t(i)};
    }
  }

  void drawCanopyTree(const Tree& t, uint16_t depth_q8,
                      const std::array<int16_t, kWidth>& terrain_top,
                      const std::array<uint8_t, kWidth>& terrain_depth) {
    // Use the same curved route center at this world row as terrain projection.
    // The previous camera-tangent approximation drifted trees sideways on bends.
    const int route_center_q8 = centerlineQ8(int(t.y_q8));
    const int lateral_q8 = wrapDiffQ8(int(t.x_q8) - route_center_q8);
    const int cx = kWidth / 2 + lateral_q8 * kFocal / int(depth_q8);
    if (cx < -70 || cx >= kWidth + 70) return;
    const unsigned cell = (unsigned(t.y_q8 >> 8) & 127u) * kSide + (unsigned(t.x_q8 >> 8) & 127u);
    const int ground = height_[cell];
    const int base_y = horizon_ - (ground - eye_) * kVerticalFocal * 256 / int(depth_q8);
    int hpx = int(t.height) * kVerticalFocal * 256 / int(depth_q8);
    hpx = std::min(hpx, int(kMaxScreenTreeHeight));
    if (hpx < 5) return;
    const int crown_h = std::max(4, hpx * 3 / 4);
    const int crown_w = std::min(int(kMaxCrownHalfWidth),
                                 std::max(3, int(t.crown_radius) * kFocal * 256 / int(depth_q8)));
    const int top_y = base_y - hpx;
    const int crown_bottom = top_y + crown_h;
    static constexpr int shape[4][10] = {
      {2,4,7,9,10,10,9,8,6,3}, // broad rounded crown
      {1,3,5,7,9,10,8,6,4,2},  // stepped cedar
      {2,5,8,10,10,8,6,5,4,3}, // fan crown
      {3,6,8,9,9,8,8,7,6,5}    // dense pillar
    };
    const unsigned type = t.type & 3u;
    const int block = (type == 1u) ? 4 : 2;
    const int bands = (type == 1u) ? 5 : 10;
    for (int by = 0; by < crown_h; by += block) {
      const int band = std::min(bands - 1, by * bands / crown_h);
      const int half = crown_w * shape[type][band] / 10;
      const int sy = top_y + by;
      const int shade = (band < bands / 3) ? 3 : (band < (bands * 2) / 3 ? 2 : 1);
      const uint8_t canopy_index = uint8_t(192u + unsigned(shade));
      for (int ox = -half; ox <= half; ox += block) {
        const int sx = cx + ox;
        if (sx < 0 || sx >= kWidth) continue;
        const unsigned lobe = (unsigned(std::abs(ox) / block) + unsigned(band * 3) + t.id) & 7u;
        if (lobe == 7u && type != 3u) continue;
        const int jitter = int(mix(seed_ ^ (unsigned(sx / 4) * 0x45d9f3bu) ^
                                   (unsigned(sy / 4) * 0x119de1f3u) ^ t.id) & 3u) - 1;
        const int y0 = std::max(0, sy + jitter);
        const int sprite_bottom = int(depth_q8) <= int(terrain_depth[sx]) * 256
            ? base_y : int(terrain_top[sx]);
        const int y1 = std::min({kHeight, sy + block + jitter, sprite_bottom});
        for (int yy = y0; yy < y1; ++yy)
          for (int xx = sx; xx < std::min(kWidth, sx + block); ++xx)
            image_[unsigned(yy) * kWidth + unsigned(xx)] = canopy_index;
      }
    }
    // Narrow stepped trunk and two short branches give the crown a grounded silhouette.
    const int trunk_w = std::max(2, std::min(10, 2 * kFocal * 256 / int(depth_q8)));
    const int trunk_top = crown_bottom - std::max(2, crown_h / 5);
    for (int y = trunk_top; y < base_y; y += 2) {
      if (y < 0 || y >= kHeight) continue;
      const int half = trunk_w / 2;
      for (int x = std::max(0, cx - half); x <= std::min(kWidth - 1, cx + half); ++x) {
        const int sprite_bottom = int(depth_q8) <= int(terrain_depth[x]) * 256
            ? base_y : int(terrain_top[x]);
        const int y1 = std::min({kHeight, y + 2, sprite_bottom, base_y});
        for (int yy = y; yy < y1; ++yy)
          image_[unsigned(yy) * kWidth + unsigned(x)] = uint8_t(200u + (t.type % 3u));
      }
    }
    const int branch_y = crown_bottom - std::max(3, crown_h / 7);
    if (branch_y >= 1 && branch_y < kHeight) {
      for (int s : {-1, 1}) {
        for (int n = 1; n <= trunk_w + 2; ++n) {
          const int x = cx + s * n;
          const int y = branch_y - n / 2;
          if (x >= 0 && x < kWidth && y >= 0 && y < kHeight &&
              y < (int(depth_q8) <= int(terrain_depth[x]) * 256
                       ? base_y : int(terrain_top[x])))
            image_[unsigned(y) * kWidth + unsigned(x)] = 201u;
        }
      }
    }
  }

  void project() {
    std::array<int16_t, kWidth> ceiling{};
    std::array<int16_t, kWidth> terrain_top{};
    std::array<uint8_t, kWidth> terrain_depth{};
    for (int y = 0; y < kHeight; ++y) {
      const unsigned sky = std::min(15u, unsigned(y) * 15u / unsigned(std::max(1, horizon_)));
      std::fill(image_ + unsigned(y) * kWidth, image_ + unsigned(y + 1) * kWidth, uint8_t(sky));
    }
    ceiling.fill(kHeight);
    terrain_depth.fill(uint8_t(kMaxDepth));
    for (int depth = int(kMinTerrainDepth); depth <= int(kMaxDepth); depth += int(kDepthStep)) {
      const int forward_q8 = depth * 256;
      const int center = centerlineQ8(wrapQ8(camera_y_q8_ + forward_q8));
      const int world_y = wrapQ8(camera_y_q8_ + forward_q8);
      const int lateral_step_q8 = std::max(1, depth * 256 / kFocal);
      int lateral_q8 = -(kWidth / 2) * lateral_step_q8;
      const int projection_q8 = kVerticalFocal * 256 / depth;
      for (int x = 0; x < kWidth; ++x, lateral_q8 += lateral_step_q8) {
        const int world_x = wrapQ8(center + lateral_q8);
        const unsigned mx = unsigned(world_x >> 8) & 127u;
        const unsigned my = unsigned(world_y >> 8) & 127u;
        const unsigned cell = my * kSide + mx;
        const int h = int(height_[cell]);
        const int top = std::max(0, std::min(kHeight,
            horizon_ + (eye_ - h) * projection_q8 / 256));
        if (top >= ceiling[x]) continue;
        const unsigned mat = materialAt(material_, cell);
        const int slope = int(height_[my * kSide + ((mx + 1u) & 127u)]) - h;
        const int facing = std::max(-1, std::min(1, slope / 9));
        const int distance_fog = std::max(0, (depth - 25) / 7);
        const int band_base = 2 + facing + int((mix(seed_ ^ (mx * 131u + my * 733u + unsigned(h / 4))) >> 28) & 1u);
        const int band = std::max(0, std::min(5, band_base - distance_fog));
        const unsigned cell_grain = mix(seed_ ^ (mx * 2654435761u) ^ (my * 2246822519u));
        for (int y = top; y < ceiling[x]; ++y) {
          int color_band = band;
          const unsigned layer = unsigned(std::max(0, (y - horizon_) * depth / std::max(1, kVerticalFocal)));
          if (mat == Water) {
            const unsigned ripple = (mx * 3u + my * 5u + frame_ * 2u + unsigned(y / 3)) & 15u;
            color_band = ripple < 3u ? 5 : (ripple < 8u ? 3 : 1);
          } else if (mat == Stone || mat == Soil || mat == Mud) {
            const unsigned strata = (layer + mx * 3u + my + (cell_grain >> 5)) & 7u;
            if (strata < 2u) color_band = std::max(0, band - 1);
            else if (strata == 5u && mat == Stone) color_band = std::min(5, band + 1);
          } else if (mat == Fern || mat == Moss || mat == Root) {
            const unsigned leaves = (unsigned(x) * 3u + unsigned(y) * 5u + mx * 7u + my * 11u + frame_ / 12u + (cell_grain >> 7)) & 15u;
            if (leaves < 3u) color_band = std::min(5, band + 1);
            else if (leaves > 12u) color_band = std::max(0, band - 1);
          }
          const uint8_t color = uint8_t(16u + mat * 24u + unsigned(color_band));
          image_[unsigned(y) * kWidth + unsigned(x)] = color;
        }
        ceiling[x] = int16_t(top);
        terrain_depth[x] = uint8_t(depth);
      }
    }
    for (int x = 0; x < kWidth; ++x) terrain_top[x] = ceiling[x];
    // Select at most 24 nearest on-screen trees. This hard work cap protects
    // the slowest frame while keeping painter order far-to-near.
    std::array<VisibleTree, kMaxSpritesPerFrame> selected{};
    unsigned selected_count = 0;
    for (const Tree& tree : trees_) {
      const int dy_q8 = wrapQ8(int(tree.y_q8) - camera_y_q8_);
      if (dy_q8 < 4 * 256 || dy_q8 > int(kMaxDepth) * 256) continue;
      const int route_center_q8 = centerlineQ8(int(tree.y_q8));
      const int lateral_q8 = wrapDiffQ8(int(tree.x_q8) - route_center_q8);
      const int cx = kWidth / 2 + lateral_q8 * kFocal / dy_q8;
      const int half_width = std::min(int(kMaxCrownHalfWidth),
                                      int(tree.crown_radius) * kFocal * 256 / dy_q8);
      if (cx + half_width < 0 || cx - half_width >= kWidth) continue;
      if (selected_count == kMaxSpritesPerFrame
          && dy_q8 >= int(selected[selected_count - 1u].depth_q8)) continue;
      unsigned at = std::min(selected_count, kMaxSpritesPerFrame - 1u);
      while (at > 0u && int(selected[at - 1u].depth_q8) > dy_q8) {
        selected[at] = selected[at - 1u];
        --at;
      }
      selected[at] = VisibleTree{&tree, uint16_t(dy_q8)};
      if (selected_count < kMaxSpritesPerFrame) ++selected_count;
    }
    for (unsigned i = selected_count; i > 0u; --i) {
      const VisibleTree& tree = selected[i - 1u];
      drawCanopyTree(*tree.tree, tree.depth_q8, terrain_top, terrain_depth);
    }
  }

 public:
  const SceneInfo& info() const override { return info_; }

  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    height_ = arena.array<uint8_t>(kHeightBytes);
    material_ = arena.array<uint8_t>(kMaterialBytes);
    image_ = arena.array<uint8_t>(kFrameBytes);
    if (!height_ || !material_ || !image_ || arena.failed()) return false;
    seed_ = seed ? seed : info_.default_seed;
    preset_ = preset % kPresetCount;
    frame_ = 0;
    camera_y_q8_ = 18 * 256;
    camera_x_q8_ = centerlineQ8(camera_y_q8_);
    horizon_ = kDefaultHorizon;
    eye_ = 43;
    buildPalette();
    buildWorld();
    buildTrees();
    project();
    return true;
  }

  void setHorizonRow(int16_t requested, const Parameters& params) override {
    horizon_ = requested < 0 ? kDefaultHorizon : std::max(kMinHorizon, std::min(kMaxHorizon, int(requested)));
    eye_ = 34 + int(unit(params.y) * 16.0f + 0.5f);
    project();
  }

  void update(const FrameContext& f) override {
    const int pace = 46 + int(unit(f.params.x) * 84.0f + 0.5f); // Q8 units per fixed simulation step.
    camera_y_q8_ = wrapQ8(camera_y_q8_ + pace);
    camera_x_q8_ = centerlineQ8(camera_y_q8_);
    eye_ = 34 + int(unit(f.params.y) * 16.0f + 0.5f);
    horizon_ = f.horizon_row < 0 ? kDefaultHorizon : std::max(kMinHorizon, std::min(kMaxHorizon, int(f.horizon_row)));
    frame_ = f.frame;
    project();
  }

  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext&) const override {
    if (!dst || count <= 0) return;
    if (!image_ || unsigned(y) >= unsigned(kHeight)) {
      std::fill(dst, dst + count, uint16_t(0));
      return;
    }
    for (int k = 0; k < count; ++k) {
      const int px = x + k;
      dst[k] = unsigned(px) < unsigned(kWidth) ? colors_[image_[unsigned(y) * kWidth + unsigned(px)]] : 0u;
    }
  }

  uint64_t stateHash() const override {
    if (!height_ || !material_ || !image_) return 0;
    uint64_t h = hashBytes(height_, kHeightBytes);
    h = hashBytes(material_, kMaterialBytes, h);
    h = hashBytes(image_, kFrameBytes, h);
    h = hashWord(h, frame_);
    h = hashWord(h, uint32_t(camera_x_q8_));
    h = hashWord(h, uint32_t(camera_y_q8_));
    h = hashWord(h, uint32_t(eye_));
    h = hashWord(h, uint32_t(horizon_));
    return hashWord(h, preset_);
  }
};

} // namespace

Scene* makeJungleScene() { return new(std::nothrow) JungleScene; }

}}} // namespace visions::population::jungle_candidate
