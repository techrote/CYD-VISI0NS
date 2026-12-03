#pragma once

#include <cstdint>

namespace vl {

// Eight 320x240 native RGB565 showcase kernels built from low-color
// demoscene-era field, mask, and interference techniques.
const char* retro24MasksName(unsigned local_scene);
void renderRetro24Masks(uint16_t* dst, int x, int y, int w, int h,
                        uint32_t tick, unsigned local_scene);

}  // namespace vl
