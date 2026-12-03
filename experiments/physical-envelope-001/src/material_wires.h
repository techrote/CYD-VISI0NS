#ifndef CYD_VISI0NS_MATERIAL_WIRES_H
#define CYD_VISI0NS_MATERIAL_WIRES_H

#include <stddef.h>
#include <stdint.h>

namespace vl {

constexpr int kWireFxWidth = 320;
constexpr int kWireFxHeight = 240;

// Prepare the fixed, screen-anchored cable silhouettes for one nominal 30 Hz
// tick. Rendering strips for a prepared frame is deterministic and allocation
// free. One caller owns this small cache; do not prepare while another task is
// rendering it.
void prepareWireFx(uint32_t tick);

// Render an RGB565 crop into a contiguous `width * rows` destination. x0/y0
// are absolute coordinates in the 320x240 scene.
void renderWireFx(uint16_t* dst, int x0, int y0, int width, int rows,
                  uint32_t tick);

size_t wireFxStateBytes();

}  // namespace vl

#endif
