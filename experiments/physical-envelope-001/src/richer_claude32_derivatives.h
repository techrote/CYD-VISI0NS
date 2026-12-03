#pragma once

#include <cstdint>

namespace vl {

// Two original dramatic derivatives of the retained HQ32 examples.
const char* richerClaude32Name(unsigned local);
void renderRicherClaude32(uint16_t* dst, int x0, int y0, int w, int h,
                          uint32_t tick, unsigned local);

}  // namespace vl
