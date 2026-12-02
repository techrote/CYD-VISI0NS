#pragma once

#include <cstdint>

namespace vl {

// Native-resolution RGB565 procedural scenes for the 24 fps goal cohort.
// The caller supplies an arbitrary tile in global 320x240 landscape coordinates.
const char* retro24FieldsName(unsigned local_scene);
void renderRetro24Fields(uint16_t* dst, int x, int y, int w, int h,
                         uint32_t tick, unsigned local_scene);

} // namespace vl

