#pragma once
#include <cstdint>

namespace vl {
// Native 320x240 laboratory controls; no output scaling or text overlay.
struct RicherParams {
    uint16_t phase;
    uint16_t scale_q8;
    uint8_t speed, hue, amount, quality;
};
inline RicherParams richerDefaults() { return {0, 256, 2, 0, 128, 0}; }
RicherParams& richerParams();
}  // namespace vl
