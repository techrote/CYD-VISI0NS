#pragma once

#include <stdint.h>

namespace contrast_inversion {

static const int kWidth = 320;
static const int kHeight = 240;
static const int kPixels = kWidth * kHeight;

enum class MotionMode : uint8_t {
    Static = 0,
    Augment = 1,
    Cancel = 2,
};

struct Controls {
    // 0..255. Strength is the endpoint of the effect envelope.
    uint8_t strength;
    MotionMode motion;
    // A triangle cycle in the range 0..511. Drive it slowly (several seconds
    // per half-cycle); the easing has zero slope at both endpoints.
    uint16_t phase;
};

enum class Effect : uint8_t {
    InvertMix = 0,
    // Canonical dark ground, medium-gray orthogonal rails, white junction disks.
    ScintillatingGrid = 1,
    SimultaneousContrast = 2,
    CornsweetEdge = 3,
};

// Converts a grayscale luminance to a native RGB565 word.
uint16_t gray565(uint8_t luminance);

// Expands RGB565 to an 8-bit RGB triplet for host preview output.
void unpack565(uint16_t pixel, uint8_t* red, uint8_t* green, uint8_t* blue);

// Endpoint strength after smooth animate-augment/cancel modulation.
uint8_t effectiveStrength(const Controls& controls);

// Exact 8-bit luminance blend: Y*(255-mix) + (255-Y)*mix, rounded /255.
// mix=0 returns Y; mix=255 returns 255-Y; mix=128 collapses near mid-gray.
uint8_t invertMix(uint8_t luminance, uint8_t mix);

// Each renderer writes exactly kPixels native RGB565 pixels in row-major order.
// No scaling, text, stateful allocation, floating point, or external libraries.
// renderRow writes kWidth pixels; y must be 0..kHeight-1. It allows a caller to
// stream the image through a small line buffer instead of allocating a frame.
void renderRow(Effect effect, const Controls& controls, int y, uint16_t* destination_row);
void render(Effect effect, const Controls& controls, uint16_t* destination);

}  // namespace contrast_inversion
