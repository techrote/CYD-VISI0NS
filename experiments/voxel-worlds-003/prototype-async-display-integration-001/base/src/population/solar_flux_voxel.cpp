#include "visions/population/common.h"
#include "solar_flux_voxel.h"
#include "solar_flux_voxel_tables.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <type_traits>

namespace visions { namespace population {
namespace {
using namespace solar_flux_voxel_target;

constexpr size_t kCellCount = kGridWidth * kGridHeight;
constexpr size_t kPackedCellBytes = kCellCount / 2;
constexpr size_t kStateBytes = 5248;
constexpr int kSceneWidth = 320;
constexpr int kSceneHeight = 240;
constexpr int kSolarCenterX = 160;
constexpr int kSolarCenterY = 126;
constexpr uint8_t kPathCount = 4;
constexpr int16_t kInactiveY = -1;

struct FilamentDef {
  int16_t x0;
  int16_t x1;
  int16_t lift;
  int8_t y_offset;
  uint8_t far_side;
  uint8_t bend;
};

// Bounds and color variation mirror the native host prototype. The renderer
// keeps exactly four paths for every preset, so their worst-case work is equal.
constexpr FilamentDef kFilaments[3][kPathCount] = {
  {{31,174,47,5,1,3},{102,292,35,9,0,4},{8,143,25,11,0,3},{190,315,42,4,1,3}},
  {{18,160,38,7,0,5},{82,305,49,4,1,3},{0,123,29,13,0,4},{175,319,34,9,1,5}},
  {{23,186,54,3,1,4},{110,317,31,10,0,4},{0,135,36,5,0,5},{165,307,46,7,1,3}},
};
static_assert(sizeof(FilamentDef) == 10u && sizeof(kFilaments) == 120u,
              "document the 120-byte read-only filament geometry table");

constexpr SceneInfo kSolarFluxVoxelInfo = {
  "solarflux", "SOLAR FLUX", "Centered voxel solar orbit",
  "A starless convex photosphere with a close forward-facing orbit and four moving flux filaments.",
  "ORBIT SPEED", "FLARE LIFT",
  {"CROWN ARC", "ACTIVE MERIDIAN", "FLARE BRAID"},
  kStateBytes, 0x51A2F10Du
};

struct State {
  uint8_t cell_colors[kPackedCellBytes];
  int16_t filament_y[kPathCount][kSceneWidth];
  uint8_t active_path_mask[kSceneHeight];
  int16_t min_y[kPathCount];
  int16_t max_y[kPathCount];
  uint16_t filament_x0[kPathCount];
  uint16_t filament_x1[kPathCount];
  uint32_t phase;
  uint32_t frame;
  uint8_t path_draw_order[kPathCount];
  uint8_t preset;
  uint8_t far_side_mask;
  int8_t flare_bias;
  uint8_t horizon_row_code; // 0 is scene-default; otherwise absolute row + 1.
};
static_assert(std::is_trivial<State>::value, "scene arena state must remain trivial");
static_assert(sizeof(State) == 5248, "update the documented Solar Flux state footprint");
static_assert(sizeof(State) == kStateBytes, "SceneInfo state_bytes must match the exact Solar Flux allocation");

inline uint16_t paletteColor(unsigned preset, unsigned index) {
  switch (preset % 3u) {
    case 0: return kPalette0[index & 15u];
    case 1: return kPalette1[index & 15u];
    default:return kPalette2[index & 15u];
  }
}

inline uint8_t atlasMaterial(unsigned u, unsigned v) {
  const unsigned index = ((v & 63u) << 6) | (u & 63u);
  const uint8_t pair = kMaterial4bpp[index >> 1];
  return static_cast<uint8_t>((index & 1u) ? (pair & 15u) : (pair >> 4));
}

inline bool insideSun(unsigned cell) {
  return (kInsideMask1bpp[cell >> 3] & (0x80u >> (cell & 7u))) != 0;
}

inline unsigned packedCellColor(const State& state, unsigned cell) {
  const uint8_t pair = state.cell_colors[cell >> 1];
  return (cell & 1u) ? (pair & 15u) : (pair >> 4);
}

inline void storePackedCellColor(State& state, unsigned cell, unsigned color) {
  uint8_t& pair = state.cell_colors[cell >> 1];
  if (cell & 1u) pair = static_cast<uint8_t>((pair & 0xF0u) | (color & 15u));
  else pair = static_cast<uint8_t>((pair & 0x0Fu) | ((color & 15u) << 4));
}

inline int clampInt(int value, int low, int high) {
  return value < low ? low : value > high ? high : value;
}

inline uint8_t encodeHorizonRow(int row) {
  return row >= 32 && row <= 144 ? static_cast<uint8_t>(row + 1) : 0u;
}

inline int cameraAimShift(uint8_t horizon_row_code) {
  if (!horizon_row_code) return 0;
  const int row_delta = int(horizon_row_code) - 1 - 88;
  return clampInt(row_delta, -(kSceneHeight - 1), kSceneHeight - 1);
}

inline int8_t flareBias(const Parameters& params) {
  return static_cast<int8_t>((unit(params.y) - 0.5f) * 16.0f);
}

class SolarFluxVoxel final : public Scene {
  State* state_ = nullptr;

  void buildSurface() {
    State& s = *state_;
    std::memset(s.cell_colors, 0, sizeof(s.cell_colors));
    const unsigned longitude = (s.phase >> 10) & 63u;
    for (unsigned gy = 0; gy < kGridHeight; ++gy) {
      const int y = static_cast<int>(gy * kVoxel + kVoxel / 2);
      const int dy = y - kSolarCenterY;
      for (unsigned gx = 0; gx < kGridWidth; ++gx) {
        const unsigned cell = gy * kGridWidth + gx;
        if (!insideSun(cell)) {
          storePackedCellColor(s, cell, 0);
          continue;
        }
        unsigned radial = unsigned(kRadiusXQ[gx]) + unsigned(kRadiusYQ[gy]);
        if (radial > 256u) radial = 256u;
        const unsigned u = (gx + longitude) & 63u;
        const unsigned v = gy & 63u;
        const unsigned material = atlasMaterial(u, v);
        const unsigned fine = material & 3u;
        const int plate = static_cast<int>((material >> 2) & 3u) - 1;
        int level;
        if (fine == 2u) {
          level = clampInt(5 + plate, 2, 7); // a compact dark active region
        } else if (fine == 3u) {
          level = std::min(15, 9 + static_cast<int>((material >> 2) & 3u));
        } else {
          const int pore = fine == 0u ? -1 : 0;
          const int light = (static_cast<int>(gx * kVoxel + kVoxel / 2) - kSolarCenterX < -20 && dy < 0) ? 1 : 0;
          level = clampInt(static_cast<int>(kRadialBand[radial]) + plate + pore + light, 0, 15);
        }
        storePackedCellColor(s, cell, static_cast<unsigned>(level));
      }
    }
  }

  void buildFilaments() {
    State& s = *state_;
    std::memset(s.filament_y, 0xFF, sizeof(s.filament_y));
    std::memset(s.active_path_mask, 0, sizeof(s.active_path_mask));
    s.far_side_mask = 0;
    unsigned far_order = 0;
    unsigned near_order = 2;
    for (unsigned path = 0; path < kPathCount; ++path) {
      const FilamentDef& def = kFilaments[s.preset][path];
      if (def.far_side) {
        s.far_side_mask |= static_cast<uint8_t>(1u << path);
        s.path_draw_order[far_order++] = static_cast<uint8_t>(path);
      } else {
        s.path_draw_order[near_order++] = static_cast<uint8_t>(path);
      }
      const uint32_t orbital = s.phase + path * 71u + s.preset * 29u;
      const int shift = (sine(orbital) * (5 + static_cast<int>(path))) >> 15;
      const int x0 = clampInt(def.x0 + shift, 0, kSceneWidth - 2);
      const int x1 = clampInt(def.x1 - shift / 2, x0 + 1, kSceneWidth - 1);
      s.filament_x0[path] = static_cast<uint16_t>(x0);
      s.filament_x1[path] = static_cast<uint16_t>(x1);
      const int y0 = int(kUpperLimbY[x0]) + def.y_offset + ((sine(orbital + 9000u) * 3) >> 15);
      const int y1 = int(kUpperLimbY[x1]) + def.y_offset + ((sine(orbital + 23000u) * 3) >> 15);
      const int lift = std::max(1, int(def.lift) + ((sine(orbital + 16000u) * 5) >> 15) + s.flare_bias);
      const unsigned span = static_cast<unsigned>(x1 - x0);
      const uint32_t inverse_span_q16 = (256u << 16) / span;
      int min_y = kSceneHeight - 1, max_y = 0;
      for (int x = x0; x <= x1; ++x) {
        const unsigned t = (static_cast<unsigned>(x - x0) * inverse_span_q16) >> 16;
        const int parabola = static_cast<int>((4u * static_cast<unsigned>(lift) * t * (256u - t)) >> 16);
        const uint32_t slow_phase = static_cast<uint32_t>(x * 263 + orbital * 3u + path * 1777u);
        const uint32_t fine_phase = static_cast<uint32_t>(x * 907 + orbital * 11u + path * 4511u);
        const int slow_bend = (sine(slow_phase) * int(def.bend)) >> 15;
        const int fine_bend = (sine(fine_phase) * (int(def.bend) / 2 + 1)) >> 15;
        const int lerped = (y0 * (256 - static_cast<int>(t)) + y1 * static_cast<int>(t)) >> 8;
        const int y = clampInt(lerped - parabola + slow_bend + fine_bend, 0, kSceneHeight - 1);
        s.filament_y[path][x] = static_cast<int16_t>(y);
        min_y = std::min(min_y, y);
        max_y = std::max(max_y, y);
      }
      s.min_y[path] = static_cast<int16_t>(min_y);
      s.max_y[path] = static_cast<int16_t>(max_y);
      const unsigned first_row = static_cast<unsigned>(std::max(0, min_y - 2));
      const unsigned last_row = static_cast<unsigned>(std::min(kSceneHeight - 1, max_y + 2));
      for (unsigned y = first_row; y <= last_row; ++y)
        s.active_path_mask[y] |= static_cast<uint8_t>(1u << path);
    }
  }

  inline uint16_t overlayPath(unsigned path, int x, int y, bool on_sun, uint16_t color) const {
    const int fy = state_->filament_y[path][x];
    if (fy < 0) return color;
    if (((state_->far_side_mask >> path) & 1u) && on_sun) return color;
    int distance = fy - y;
    if (distance < 0) distance = -distance;
    if (distance > 2) return color;
    const unsigned index = unsigned(state_->preset) * kPathCount + path;
    if (distance == 0 && !((state_->far_side_mask >> path) & 1u))
      return kFilamentCore565[index];
    if (distance <= 1)
      return kFilamentMain565[index];
    return kFilamentHalo565[index];
  }

 public:
  const SceneInfo& info() const override { return kSolarFluxVoxelInfo; }

  bool init(Arena& arena, uint32_t seed, unsigned preset) override {
    state_ = static_cast<State*>(arena.allocate(sizeof(State), alignof(State)));
    if (!state_ || arena.failed()) return false;
    state_->preset = static_cast<uint8_t>(preset % kPresetCount);
    state_->phase = mix(seed ^ kSolarFluxVoxelInfo.default_seed) & 0xFFFFu;
    state_->frame = 0;
    state_->flare_bias = 0;
    state_->horizon_row_code = 0;
    buildSurface();
    buildFilaments();
    return !arena.failed();
  }

  void update(const FrameContext& frame) override {
    if (!state_) return;
    const unsigned orbit_step = 96u + unsigned(unit(frame.params.x) * 82.0f + 0.5f);
    state_->phase += orbit_step + state_->preset * 11u;
    ++state_->frame;
    state_->flare_bias = flareBias(frame.params);
    state_->horizon_row_code = encodeHorizonRow(frame.horizon_row);
    buildSurface();
    buildFilaments();
  }

  void setHorizonRow(int16_t row, const Parameters& params) override {
    if (!state_) return;
    state_->horizon_row_code = encodeHorizonRow(row);
    state_->flare_bias = flareBias(params);
    buildFilaments();
  }

  void renderSpan(int x, int y, int count, uint16_t* dst, const RenderContext& render) const override {
    if (!dst || count <= 0) return;
    if (!state_ || y < 0 || y >= kSceneHeight) {
      std::fill(dst, dst + count, uint16_t(0));
      return;
    }
    const int render_horizon_code = encodeHorizonRow(render.horizon_row);
    const uint8_t effective_horizon_code = static_cast<uint8_t>(render_horizon_code
      ? render_horizon_code : int(state_->horizon_row_code));
    const int source_y = y - cameraAimShift(effective_horizon_code);
    if (source_y < 0 || source_y >= kSceneHeight) {
      std::fill(dst, dst + count, uint16_t(0));
      return;
    }
    const unsigned cell_y = static_cast<unsigned>(source_y) >> 2;
    const uint8_t active = state_->active_path_mask[source_y];
    uint8_t inside_cell_bits[kGridWidth / 8u]{};
    uint8_t active_paths[kPathCount];
    unsigned active_count = 0;
    for (unsigned order = 0; order < kPathCount; ++order) {
      const unsigned path = state_->path_draw_order[order];
      if (active & (1u << path)) active_paths[active_count++] = static_cast<uint8_t>(path);
    }
    int cached_cell_x = -1;
    bool cached_inside = false;
    uint16_t cached_surface = 0;
    for (int k = 0; k < count; ++k) {
      const int px = x + k;
      if (px < 0 || px >= kSceneWidth) { dst[k] = 0; continue; }
      const unsigned cell_x = static_cast<unsigned>(px) >> 2;
      if (static_cast<int>(cell_x) != cached_cell_x) {
        const unsigned cell = cell_y * kGridWidth + cell_x;
        cached_inside = insideSun(cell);
        if (cached_inside)
          inside_cell_bits[cell_x >> 3] |= static_cast<uint8_t>(0x80u >> (cell_x & 7u));
        cached_surface = cached_inside ? paletteColor(state_->preset, packedCellColor(*state_, cell)) : 0;
        cached_cell_x = static_cast<int>(cell_x);
      }
      dst[k] = cached_surface;
    }

    const int span_end = x + count;
    for (unsigned i = 0; i < active_count; ++i) {
      const unsigned path = active_paths[i];
      const int first_x = std::max(x, int(state_->filament_x0[path]));
      const int end_x = std::min(span_end, int(state_->filament_x1[path]) + 1);
      if (first_x >= end_x) continue;
      const bool far_side = (state_->far_side_mask & (1u << path)) != 0;
      int cached_overlay_cell_x = -1;
      bool cached_on_sun = false;
      for (int px = first_x; px < end_x; ++px) {
        const unsigned cell_x = static_cast<unsigned>(px) >> 2;
        if (far_side && static_cast<int>(cell_x) != cached_overlay_cell_x) {
          cached_on_sun =
            (inside_cell_bits[cell_x >> 3] & (0x80u >> (cell_x & 7u))) != 0;
          cached_overlay_cell_x = static_cast<int>(cell_x);
        }
        const unsigned dst_index = static_cast<unsigned>(px - x);
        dst[dst_index] = overlayPath(path, px, source_y, cached_on_sun, dst[dst_index]);
      }
    }
  }

  uint64_t stateHash() const override {
    if (!state_) return 0;
    uint64_t hash = hashBytes(state_->cell_colors, sizeof(state_->cell_colors));
    hash = hashBytes(state_->filament_y, sizeof(state_->filament_y), hash);
    hash = hashBytes(state_->active_path_mask, sizeof(state_->active_path_mask), hash);
    hash = hashWord(hash, state_->phase);
    hash = hashWord(hash, state_->frame);
    hash = hashWord(hash, unsigned(state_->preset) | (unsigned(state_->far_side_mask) << 8));
    hash = hashWord(hash, static_cast<uint32_t>(static_cast<int32_t>(state_->flare_bias)));
    if (state_->horizon_row_code)
      hash = hashWord(hash, state_->horizon_row_code);
    return hash;
  }

  bool contentBounds(ContentBounds& bounds) const override {
    // In default framing the sun ends at y=214 and filaments stay above y=220.
    // Nonzero view-aim shifts can expose a translated edge, so use full height.
    const bool shifted = state_ && cameraAimShift(state_->horizon_row_code) != 0;
    bounds = {0, 0, kSceneWidth, shifted ? kSceneHeight : 220};
    return true;
  }
};
} // namespace

Scene* makeSolarFluxVoxel() { return new(std::nothrow) SolarFluxVoxel; }
}} // namespace visions::population
