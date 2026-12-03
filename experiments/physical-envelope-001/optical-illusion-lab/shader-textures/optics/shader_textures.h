#pragma once

#include <stdint.h>

namespace shader_textures {

static const int kWidth = 320;
static const int kHeight = 240;

enum class Effect : uint8_t {
  LiquidCrystal = 0,
  ThinFilmMoire = 1,
};

struct Controls {
  // 0..255 controls luminous amplitude, hue is a cyclic palette offset,
  // speed is clamped to 0..8. Frame phase advances once per four frame ticks.
  uint8_t amount;
  uint8_t hue;
  uint8_t speed;
};

// Render native-coordinate RGB565 rows into a compact caller-owned strip.
// No dynamic allocation, scaling, text, UI, floating point, or display calls.
void renderRows(Effect effect, uint16_t* destination, int first_row,
                int row_count, const Controls& controls, uint32_t frame);

// Probe-only pixel renderer, useful for small deterministic host checks.
uint16_t renderPixel(Effect effect, int x, int y, const Controls& controls,
                     uint32_t frame);

}  // namespace shader_textures
