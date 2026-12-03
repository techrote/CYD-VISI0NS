#pragma once

#include <cstdint>

namespace vl {

constexpr unsigned kHq16PackCount = 24;

// High-fidelity native 320x240 effects designed for ~16 fps: lit spheres,
// refraction, fBm noise, iterated fractals and per-channel RGB fields. Per-pixel
// work is roughly 2x the HQ30 pack; a 4-row tile stays inside ~0.6 ms on target.
void renderHq16Pack(uint16_t* dst, int x, int y, int w, int h,
                    uint32_t tick, unsigned local_scene);
const char* hq16PackName(unsigned local_scene);

}  // namespace vl
