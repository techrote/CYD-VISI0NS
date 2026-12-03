#include "exact_candidates.h"

#include <string.h>

#include "shader_tables.h"

namespace shader_caustics_exact {
namespace {
using shader_caustics::Controls;
using shader_caustics::Effect;
using shader_caustics::kHeight;
using shader_caustics::kTurbulentMarble;
using shader_caustics::kWidth;

static inline int absInt(int value) {
  return value < 0 ? -value : value;
}

static inline uint8_t clamp8(int value) {
  if (value < 0) return 0;
  if (value > 255) return 255;
  return static_cast<uint8_t>(value);
}

static inline uint16_t paletteColor(Effect effect, uint8_t value,
                                    uint8_t hue) {
  const uint8_t index = static_cast<uint8_t>(value + hue);
  return effect == shader_caustics::kPoolCaustics
      ? shader_caustics::tables::kCausticPalette[index]
      : shader_caustics::tables::kMarblePalette[index];
}

static inline uint8_t causticIndex(int x, int y, uint8_t phase) {
  const int warp_y = static_cast<int>(shader_caustics::tables::kSine[
      static_cast<uint8_t>(y * 2 + phase * 2)]) - 128;
  const int warp_x = static_cast<int>(shader_caustics::tables::kSine[
      static_cast<uint8_t>(x * 2 - phase * 3)]) - 128;
  const uint8_t pa = static_cast<uint8_t>(x * 3 + phase + warp_y / 8);
  const uint8_t pb = static_cast<uint8_t>(y * 3 - phase + warp_x / 8);
  const int a = shader_caustics::tables::kSine[pa];
  const int b = shader_caustics::tables::kSine[pb];
  const uint8_t pc = static_cast<uint8_t>(x * 2 + y * 2 + phase + (a - b) / 8);
  const int c = shader_caustics::tables::kSine[pc];
  const int ua = a - 128;
  const int ub = b - 128;
  const int uc = c - 128;
  const int pair_focus = absInt(ua * ub) + absInt(ub * uc) + absInt(uc * ua);
  const int contour = absInt(a - b) + absInt(b - c) + absInt(c - a);
  return clamp8(16 + (a + b + c) / 48 + pair_focus / 256 + contour / 24);
}

static inline uint8_t marbleIndex(int x, int y, uint8_t phase) {
  const int warp_x = (static_cast<int>(shader_caustics::tables::kSine[
      static_cast<uint8_t>(y * 2 + phase * 3)]) - 128) / 8;
  const int warp_y = (static_cast<int>(shader_caustics::tables::kSine[
      static_cast<uint8_t>(x * 3 - phase * 2)]) - 128) / 8;
  const int warp_diagonal = (static_cast<int>(shader_caustics::tables::kSine[
      static_cast<uint8_t>(x + y + phase * 2)]) - 128) / 16;
  const uint8_t fiber_phase = static_cast<uint8_t>(
      x * 2 + y * 3 + warp_x * 4 + warp_y * 3 + warp_diagonal * 6 + phase);
  const uint8_t grain_phase = static_cast<uint8_t>(
      x * 5 - y * 2 + warp_x * 2 - warp_y * 4 + phase * 2);
  const uint8_t cloud_phase = static_cast<uint8_t>(
      static_cast<int>(fiber_phase) * 3 + grain_phase + phase);
  const int ridge = 127 - absInt(static_cast<int>(shader_caustics::tables::kSine[fiber_phase]) - 128);
  const int grain = shader_caustics::tables::kSine[grain_phase];
  const int cloud = absInt(static_cast<int>(shader_caustics::tables::kSine[cloud_phase]) - 128);
  return clamp8(18 + ridge + grain / 3 + cloud / 2);
}

static inline bool validRect(Effect effect, int x, int y, int width, int height,
                             const uint16_t* dst) {
  return dst && width > 0 && height > 0 && x >= 0 && y >= 0 &&
      x < kWidth && y < kHeight && width <= kWidth - x &&
      height <= kHeight - y && effect <= kTurbulentMarble;
}

static inline uint8_t renderPhase(const Controls& controls, uint32_t frame) {
  const uint8_t speed = controls.speed > 8 ? 8 : controls.speed;
  return static_cast<uint8_t>(controls.phase + frame * speed);
}

static void buildPaletteMap(Effect effect, const Controls& controls,
                            uint16_t* map) {
  for (int i = 0; i < 256; ++i) {
    const uint8_t source = static_cast<uint8_t>(i);
    const uint8_t value = static_cast<uint8_t>(
        (static_cast<uint16_t>(source) * controls.strength + 127) / 255);
    map[i] = paletteColor(effect, value, controls.hue);
  }
}

template <bool UseMap>
static inline uint16_t colorize(Effect effect, const Controls& controls,
                                uint8_t source, const uint16_t* map) {
  if (UseMap) return map[source];
  const uint8_t value = static_cast<uint8_t>(
      (static_cast<uint16_t>(source) * controls.strength + 127) / 255);
  return paletteColor(effect, value, controls.hue);
}

template <bool UseMap>
static void renderPoolRows(const Controls& controls, uint8_t phase,
                           int x0, int y0, int width, int height,
                           const uint16_t* map, uint16_t* dst) {
  int out = 0;
  for (int y = y0; y < y0 + height; ++y) {
    // The transverse y warp is invariant across this row.
    const int warp_y = static_cast<int>(shader_caustics::tables::kSine[
        static_cast<uint8_t>(y * 2 + phase * 2)]) - 128;
    uint8_t warp_x_index = static_cast<uint8_t>(x0 * 2 - phase * 3);
    uint8_t pa = static_cast<uint8_t>(x0 * 3 + phase + warp_y / 8);
    uint8_t pc_base = static_cast<uint8_t>(x0 * 2 + y * 2 + phase);
    const int pb_base = y * 3 - phase;
    for (int i = 0; i < width; ++i) {
      const int warp_x = static_cast<int>(
          shader_caustics::tables::kSine[warp_x_index]) - 128;
      const uint8_t pb = static_cast<uint8_t>(pb_base + warp_x / 8);
      const int a = shader_caustics::tables::kSine[pa];
      const int b = shader_caustics::tables::kSine[pb];
      const uint8_t pc = static_cast<uint8_t>(pc_base + (a - b) / 8);
      const int c = shader_caustics::tables::kSine[pc];
      const int ua = a - 128;
      const int ub = b - 128;
      const int uc = c - 128;
      const int pair_focus = absInt(ua * ub) + absInt(ub * uc) + absInt(uc * ua);
      const int contour = absInt(a - b) + absInt(b - c) + absInt(c - a);
      const uint8_t source = clamp8(
          16 + (a + b + c) / 48 + pair_focus / 256 + contour / 24);
      dst[out++] = colorize<UseMap>(shader_caustics::kPoolCaustics,
                                    controls, source, map);
      warp_x_index = static_cast<uint8_t>(warp_x_index + 2);
      pa = static_cast<uint8_t>(pa + 3);
      pc_base = static_cast<uint8_t>(pc_base + 2);
    }
  }
}

template <bool UseMap>
static void renderMarbleRows(const Controls& controls, uint8_t phase,
                             int x0, int y0, int width, int height,
                             const uint16_t* map, uint16_t* dst) {
  int out = 0;
  for (int y = y0; y < y0 + height; ++y) {
    // The y-driven warp and x-independent bases are invariant within a row.
    const int warp_x = (static_cast<int>(shader_caustics::tables::kSine[
        static_cast<uint8_t>(y * 2 + phase * 3)]) - 128) / 8;
    uint8_t warp_y_index = static_cast<uint8_t>(x0 * 3 - phase * 2);
    uint8_t diagonal_index = static_cast<uint8_t>(x0 + y + phase * 2);
    uint8_t fiber_base = static_cast<uint8_t>(
        x0 * 2 + y * 3 + warp_x * 4 + phase);
    uint8_t grain_base = static_cast<uint8_t>(
        x0 * 5 - y * 2 + warp_x * 2 + phase * 2);
    for (int i = 0; i < width; ++i) {
      const int warp_y = (static_cast<int>(shader_caustics::tables::kSine[
          warp_y_index]) - 128) / 8;
      const int warp_diagonal = (static_cast<int>(shader_caustics::tables::kSine[
          diagonal_index]) - 128) / 16;
      const uint8_t fiber_phase = static_cast<uint8_t>(
          fiber_base + warp_y * 3 + warp_diagonal * 6);
      const uint8_t grain_phase = static_cast<uint8_t>(grain_base - warp_y * 4);
      const uint8_t cloud_phase = static_cast<uint8_t>(
          static_cast<int>(fiber_phase) * 3 + grain_phase + phase);
      const int ridge = 127 - absInt(static_cast<int>(
          shader_caustics::tables::kSine[fiber_phase]) - 128);
      const int grain = shader_caustics::tables::kSine[grain_phase];
      const int cloud = absInt(static_cast<int>(
          shader_caustics::tables::kSine[cloud_phase]) - 128);
      const uint8_t source = clamp8(18 + ridge + grain / 3 + cloud / 2);
      dst[out++] = colorize<UseMap>(kTurbulentMarble, controls, source, map);
      warp_y_index = static_cast<uint8_t>(warp_y_index + 3);
      diagonal_index = static_cast<uint8_t>(diagonal_index + 1);
      fiber_base = static_cast<uint8_t>(fiber_base + 2);
      grain_base = static_cast<uint8_t>(grain_base + 5);
    }
  }
}

template <bool UseMap>
static void renderRows(Effect effect, const Controls& controls, uint8_t phase,
                       int x, int y, int width, int height,
                       const uint16_t* map, uint16_t* dst) {
  if (effect == shader_caustics::kPoolCaustics) {
    renderPoolRows<UseMap>(controls, phase, x, y, width, height, map, dst);
  } else {
    renderMarbleRows<UseMap>(controls, phase, x, y, width, height, map, dst);
  }
}
}  // namespace

void renderRectPaletteMap(Effect effect, const Controls& controls,
                          uint32_t frame, int x, int y, int width, int height,
                          uint16_t* dst) {
  if (!validRect(effect, x, y, width, height, dst)) return;
  uint16_t map[256];
  if (controls.strength == 0) {
    const uint16_t color = paletteColor(effect, 0, controls.hue);
    for (int i = 0; i < width * height; ++i) dst[i] = color;
    return;
  }
  buildPaletteMap(effect, controls, map);
  // The candidate retains the baseline field equations but maps each source
  // index to RGB565 only once per rectangle.
  int out = 0;
  const uint8_t phase = renderPhase(controls, frame);
  if (effect == shader_caustics::kPoolCaustics) {
    for (int row = y; row < y + height; ++row)
      for (int col = x; col < x + width; ++col)
        dst[out++] = map[causticIndex(col, row, phase)];
  } else {
    for (int row = y; row < y + height; ++row)
      for (int col = x; col < x + width; ++col)
        dst[out++] = map[marbleIndex(col, row, phase)];
  }
}

void renderRectRowHoisted(Effect effect, const Controls& controls,
                          uint32_t frame, int x, int y, int width, int height,
                          uint16_t* dst) {
  if (!validRect(effect, x, y, width, height, dst)) return;
  renderRows<false>(effect, controls, renderPhase(controls, frame),
                    x, y, width, height, 0, dst);
}

void renderRectRowMapped(Effect effect, const Controls& controls,
                         uint32_t frame, int x, int y, int width, int height,
                         uint16_t* dst) {
  if (!validRect(effect, x, y, width, height, dst)) return;
  if (controls.strength == 0) {
    const uint16_t color = paletteColor(effect, 0, controls.hue);
    for (int i = 0; i < width * height; ++i) dst[i] = color;
    return;
  }
  uint16_t map[256];
  buildPaletteMap(effect, controls, map);
  renderRows<true>(effect, controls, renderPhase(controls, frame),
                   x, y, width, height, map, dst);
}

}  // namespace shader_caustics_exact
