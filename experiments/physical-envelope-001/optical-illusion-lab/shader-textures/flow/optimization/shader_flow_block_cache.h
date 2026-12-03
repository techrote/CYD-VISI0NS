#pragma once

#include <stdint.h>

namespace cyd_shader_flow_block_cache {

static const int kWidth = 320;
static const int kHeight = 240;
static const int kPixels = kWidth * kHeight;

enum Effect : uint8_t {
  kSilkFlow = 0,
  kBraidedCurrents = 1,
};

struct Controls {
  uint8_t strength;  // 0..255 output intensity.
  uint8_t hue;       // 0..63 palette rotation.
  uint8_t speed;     // 0..8 phase steps per displayed frame.
};

// Deterministic native-resolution RGB565 kernels. No allocation or UI.
void renderFrame(Effect effect, const Controls& controls, uint32_t frame,
                 uint16_t* dst);
void renderRect(Effect effect, const Controls& controls, uint32_t frame,
                int x, int y, int width, int height, uint16_t* dst);

}  // namespace cyd_shader_flow_block_cache

