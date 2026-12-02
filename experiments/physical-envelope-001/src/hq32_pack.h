#pragma once

#include <cstdint>

namespace vl {

constexpr unsigned kHq32PackCount = 24;

// High-fidelity native 320x240 effects designed for ~32 fps with the zero-copy
// transport (XFER stream, ROWS 16, PIPE 1). Per-pixel work is held to roughly
// half of a 16-row tile's ~2.05 ms DMA slot so rendering stays fully hidden
// behind the 30.72 ms wire time.
void renderHq32Pack(uint16_t* dst, int x, int y, int w, int h,
                    uint32_t tick, unsigned local_scene);
const char* hq32PackName(unsigned local_scene);

}  // namespace vl
