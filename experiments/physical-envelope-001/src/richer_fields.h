#pragma once
#include "richer_effects.h"
namespace vl {
const char* richerFieldsName(unsigned id);
void renderRicherFields(uint16_t* dst, int x, int y, int w, int h,
                       uint32_t tick, unsigned id, const RicherParams& params);
}
