#pragma once

#include <cstdint>

namespace vl {

constexpr unsigned kRetro26PackCount = 36;
constexpr uint8_t kRetro26TargetFps = 26;

// Render one native-resolution RGB565 scene or a bounded tile using global x/y.
void renderRetro26Pack(uint16_t* dst, int x, int y, int w, int h,
                       uint32_t tick, unsigned local_scene);
const char* retro26PackName(unsigned local_scene);
uint8_t retro26PackTargetFps(unsigned local_scene);

}  // namespace vl
