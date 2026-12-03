#pragma once

#include <cstdint>

namespace vl {

constexpr unsigned kRetro18PackCount = 36;

// Render one native-coordinate tile of one scene. The caller owns dst and may
// render arbitrary valid tiles; coordinates remain in full-screen space.
void renderRetro18Pack(uint16_t* dst, int x, int y, int w, int h,
                       uint32_t tick, unsigned local_scene);
const char* retro18PackName(unsigned local_scene);
unsigned retro18PackTargetFps(unsigned local_scene);

}  // namespace vl
