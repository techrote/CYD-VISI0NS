#pragma once

#include <cstdint>

namespace vl {

constexpr unsigned kRetro32PackCount = 36;

// Native-resolution low-cost fields for 320x240 RGB565 tiles.
// 32 FPS is a design target only: at 40 MHz SPI the full-frame pixel-data floor
// is ~30.72 ms, leaving <0.53 ms before controller/driver overhead.
void renderRetro32Pack(uint16_t* dst, int x, int y, int w, int h,
                       uint32_t tick, unsigned local_scene);
const char* retro32PackName(unsigned local_scene);
uint8_t retro32PackTargetFps(unsigned local_scene);

}  // namespace vl
