#pragma once

#include <cstdint>

namespace vl {

constexpr unsigned kRicherClaude16Count = 2;

const char* richerClaude16Name(unsigned local_scene);
void renderRicherClaude16(uint16_t* dst, int x, int y, int w, int h,
                          uint32_t tick, unsigned local_scene);

}  // namespace vl
