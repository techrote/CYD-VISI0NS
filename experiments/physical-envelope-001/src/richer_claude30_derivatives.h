#pragma once

#include <cstdint>

namespace vl {

constexpr unsigned kRicherClaude30DerivativeCount = 2;

const char* richerClaude30Name(unsigned local);
void renderRicherClaude30(uint16_t* dst, int x0, int y0, int w, int h,
                          uint32_t tick, unsigned local);

}  // namespace vl
