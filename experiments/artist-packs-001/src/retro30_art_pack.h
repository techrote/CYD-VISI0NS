#pragma once

#include <cstdint>

namespace vl {

// Curated 30 FPS art catalog. Output is native-resolution RGB565; each render
// writes a packed w-by-h tile using global screen coordinates x/y.
void renderRetro30ArtPack(uint16_t* dst, int x, int y, int w, int h,
                          uint32_t tick, unsigned local_scene);
const char* retro30ArtPackName(unsigned local_scene);
unsigned retro30ArtPackCount();
uint8_t retro30ArtPackTargetFps(unsigned local_scene);

}  // namespace vl
