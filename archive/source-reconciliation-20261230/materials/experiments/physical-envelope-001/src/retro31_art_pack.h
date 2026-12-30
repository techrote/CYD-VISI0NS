#pragma once

#include <cstdint>

namespace vl {

constexpr unsigned kRetro31ArtPackCount = 512U;

// Low-colour full-native-resolution RGB565 procedural art for the classic CYD.
// 31 FPS is a design target, not a measured guarantee. At 40 MHz, the ideal
// full-frame RGB565 data floor is 30.72 ms, leaving about 1.54 ms to the target.
void renderRetro31ArtPack(uint16_t* dst, int x, int y, int w, int h,
                          uint32_t tick, unsigned local_scene);
const char* retro31ArtPackName(unsigned index);
unsigned retro31ArtPackCount();
uint8_t retro31ArtPackTargetFps(unsigned index);

}  // namespace vl
