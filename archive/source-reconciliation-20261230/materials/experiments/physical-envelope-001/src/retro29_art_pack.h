#pragma once

#include <cstdint>

namespace vl {

constexpr unsigned kRetro29ArtPackCount = 512;

// Native-coordinate RGB565 renderer. The caller supplies one contiguous tile
// buffer of w*h pixels; each scene is deterministic for (scene,tick,x,y).
void renderRetro29ArtPack(uint16_t* dst, int x, int y, int w, int h,
                          uint32_t tick, unsigned local_scene);
const char* retro29ArtPackName(unsigned local_scene);
unsigned retro29ArtPackCount();
uint8_t retro29ArtPackTargetFps(unsigned local_scene);

}  // namespace vl
