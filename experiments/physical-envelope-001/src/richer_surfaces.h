#pragma once
#include <cstdint>
#include "richer_effects.h"
namespace vl {
constexpr unsigned kRicherSurfacesCount = 18;
const char* richerSurfacesName(unsigned id);
void renderRicherSurfaces(uint16_t* dst, int x, int y, int w, int h,
                          uint32_t tick, unsigned id, const RicherParams& params);
}
