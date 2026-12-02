#pragma once

#include <cstdint>

namespace vl {

// Sixteen independent native-resolution RGB565 procedural scenes. local_scene
// is in [0, 15]; callers may invoke this for any row tile using global x/y.
void renderRetro30Pack(uint16_t* dst, int x, int y, int w, int h,
                       uint32_t tick, unsigned local_scene);
const char* retro30PackName(unsigned local_scene);

}  // namespace vl