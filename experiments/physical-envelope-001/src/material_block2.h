#ifndef CYD_VISI0NS_MATERIAL_BLOCK2_H
#define CYD_VISI0NS_MATERIAL_BLOCK2_H

#include <stdint.h>

namespace vl {

// Explicit quality tradeoff: shade the even x/y coordinate of each 2x2 block
// using the unchanged full-quality fields, then repeat that RGB565 value.
// The LCD output stays 320x240 RGB565; this does not reduce transfer bytes.
// Full-quality rendering remains renderMaterialFx and is the default.
bool materialBlock2Supported(unsigned effect);

// The crop has the same coordinate system and packing as renderMaterialFx.
// Returns false without writing when the effect or destination is invalid.
bool renderMaterialBlock2(uint16_t* dst, int x0, int y0, int width, int rows,
                          uint32_t tick, unsigned effect);

}  // namespace vl

#endif
