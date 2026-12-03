#pragma once

#include <stdint.h>

namespace shader_caustics {

static const int kWidth = 320;
static const int kHeight = 240;

enum Effect : uint8_t {
  kPoolCaustics = 0,
  kTurbulentMarble = 1
};

struct Controls {
  uint8_t strength;  // 0..255 texture amplitude
  uint8_t speed;     // 0..8 phase steps per frame
  uint8_t hue;       // 0..255 palette rotation
  uint8_t phase;     // base phase, wraps at 256
};

// Render a native-coordinate rectangle to compact RGB565. No allocation,
// floating point, scaling, UI, or hidden framebuffer is used.
void renderRect(Effect effect, const Controls& controls, uint32_t frame,
                int x, int y, int width, int height, uint16_t* dst);

}  // namespace shader_caustics
