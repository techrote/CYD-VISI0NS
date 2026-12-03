#pragma once

#include <stdint.h>

namespace cyd_shader_flow_quality {

static const int kWidth = 320;
static const int kHeight = 240;
static const int kPixels = kWidth * kHeight;

enum Effect : uint8_t {
  // Six sine samples per pixel, retaining both levels of the original warp.
  kSilkWoven = 0,
  // Five sine samples per pixel before reuse of axis-only terms.
  kSilkSoft = 1,
  // Four sine samples per pixel before reuse of axis-only terms.
  kSilkFast = 2,
  // Braid variants retain the two moving crossing carriers.
  kBraidSoft = 3,
  kBraidFast = 4,
};

struct Controls {
  uint8_t strength;
  uint8_t hue;
  uint8_t speed;
};

// Approximate native-resolution RGB565 silk variants. Output remains exactly
// 320x240; these presets intentionally remove carrier detail from the original.
void renderFrame(Effect effect, const Controls& controls, uint32_t frame,
                 uint16_t* dst);
void renderRect(Effect effect, const Controls& controls, uint32_t frame,
                int x, int y, int width, int height, uint16_t* dst);

}  // namespace cyd_shader_flow_quality
