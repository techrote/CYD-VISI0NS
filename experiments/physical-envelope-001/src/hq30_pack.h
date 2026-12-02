#pragma once

#include <cstdint>

namespace vl {

constexpr unsigned kHq30PackCount = 24;

// High-fidelity native 320x240 effects designed for ~30 fps: per-pixel work is
// held to roughly 20 integer operations plus a dithered 256-step palette, so a
// 4-row tile stays well inside one 512 us DMA slot with the zero-copy transport.
void renderHq30Pack(uint16_t* dst, int x, int y, int w, int h,
                    uint32_t tick, unsigned local_scene);
const char* hq30PackName(unsigned local_scene);

}  // namespace vl
