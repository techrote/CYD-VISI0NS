#pragma once

#include <stddef.h>
#include <stdint.h>

namespace vl {

// 320x240 procedural presentations inspired by CyberSand's Smoke and Steam
// material finishes. Time is a nominal 30 Hz tick for deterministic captures.
// The cached field is single-owner: prepare/render for this module must not
// overlap between tasks. A render call may cover any in-bounds crop or tile.
void prepareVapourFx(uint32_t tick, unsigned effect);
void renderVapourFx(uint16_t* dst, int x0, int y0, int width, int rows,
                    uint32_t tick, unsigned effect);
const char* vapourFxName(unsigned effect);
size_t vapourFxStateBytes();

} // namespace vl
