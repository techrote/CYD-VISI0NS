#pragma once

#include <stddef.h>
#include <stdint.h>

namespace cyd_motion {

static const int kWidth = 320;
static const int kHeight = 240;
static const int kPixels = kWidth * kHeight;
static const size_t kRadialPhaseMapBytes = static_cast<size_t>(kPixels) / 2;

enum Effect : uint8_t {
  kLuminanceDrift = 0,
  kRadialSequence = 1,
  kCounterphaseMoire = 2,
  kCafeWall = 3
};

// Controls are intended to be changed slowly by an external test rig.
// speed is clamped to 0..8.  A frame is one displayed native-resolution frame.
struct Controls {
  uint8_t strength;
  uint8_t cancel;
  uint8_t speed;
};

// Render one native 320x240 RGB565 frame. No allocation, scaling, text or UI.
void renderFrame(Effect effect, const Controls& controls, uint32_t frame,
                 uint16_t* dst);

// Render a native-coordinate rectangle into a compact RGB565 tile buffer.
// This is the preferred integration entry point when a full framebuffer will
// not fit in internal SRAM. Rectangles outside the 320x240 surface are ignored.
void renderRect(Effect effect, const Controls& controls, uint32_t frame,
                int x, int y, int width, int height, uint16_t* dst);

// Optional exact radial-sequence accelerator. The packed nibble map stores
// the radial base band and low two angle bits for every native pixel. It uses
// 38,400 bytes, contains no RGB pixels, and is independent of frame controls.
bool buildRadialPhaseMap(uint8_t* dst, size_t bytes);
void renderRadialMapRect(const Controls& controls, uint32_t frame,
                         int x, int y, int width, int height,
                         const uint8_t* phase_map, uint16_t* dst);

// Probe-only single-pixel entry point. It rebuilds frame controls/state for
// each call, so integration code must use renderRect() for efficient rastering.
// Coordinates outside the native surface return the neutral gray pixel.
uint16_t renderPixel(Effect effect, const Controls& controls, uint32_t frame,
                     int x, int y);

}  // namespace cyd_motion
