#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif

#include "motion_illusions.h"
#include <stdio.h>
#include <stdint.h>

using cyd_motion::Controls;
using cyd_motion::Effect;

struct RenderCase {
  Effect effect;
  Controls controls;
  uint32_t frame;
};

static const RenderCase kCases[] = {
    {cyd_motion::kLuminanceDrift, {220, 0, 1}, 96},
    {cyd_motion::kRadialSequence, {220, 0, 1}, 96},
    {cyd_motion::kCounterphaseMoire, {220, 0, 1}, 96},
    {cyd_motion::kCafeWall, {220, 0, 1}, 96},
    {cyd_motion::kLuminanceDrift, {220, 128, 1}, 129},
    {cyd_motion::kRadialSequence, {220, 128, 1}, 129},
    {cyd_motion::kCounterphaseMoire, {220, 128, 1}, 129},
    {cyd_motion::kCafeWall, {220, 128, 1}, 129},
    {cyd_motion::kLuminanceDrift, {220, 255, 8}, 900},
    {cyd_motion::kRadialSequence, {220, 255, 8}, 900},
    {cyd_motion::kCounterphaseMoire, {220, 255, 8}, 900},
    {cyd_motion::kCafeWall, {220, 255, 8}, 900},
    {cyd_motion::kCafeWall, {255, 0, 1}, 0},
    {cyd_motion::kCafeWall, {255, 0, 1}, 322},
    {cyd_motion::kCafeWall, {255, 0, 1}, 643},
    {cyd_motion::kLuminanceDrift, {220, 0, 8}, 64},
    {cyd_motion::kLuminanceDrift, {220, 0, 99}, 64},
    {cyd_motion::kRadialSequence, {220, 0, 8}, 64},
    {cyd_motion::kRadialSequence, {220, 0, 99}, 64},
    {cyd_motion::kCounterphaseMoire, {220, 0, 8}, 64},
    {cyd_motion::kCounterphaseMoire, {220, 0, 99}, 64},
    {cyd_motion::kCafeWall, {220, 0, 8}, 64},
    {cyd_motion::kCafeWall, {220, 0, 99}, 64},
    {cyd_motion::kLuminanceDrift, {180, 0, 0}, 0},
    {cyd_motion::kLuminanceDrift, {180, 0, 0}, 500},
    {cyd_motion::kRadialSequence, {180, 0, 0}, 0},
    {cyd_motion::kRadialSequence, {180, 0, 0}, 500},
    {cyd_motion::kCounterphaseMoire, {180, 0, 0}, 0},
    {cyd_motion::kCounterphaseMoire, {180, 0, 0}, 500},
    {cyd_motion::kCafeWall, {180, 0, 0}, 0},
    {cyd_motion::kCafeWall, {180, 0, 0}, 500},
};

static bool writeWords(FILE* file, const uint16_t* words, int count) {
  for (int i = 0; i < count; ++i) {
    const uint8_t bytes[2] = {
        static_cast<uint8_t>(words[i] & 0xFFu),
        static_cast<uint8_t>(words[i] >> 8)};
    if (fwrite(bytes, 1, sizeof(bytes), file) != sizeof(bytes)) return false;
  }
  return true;
}

int main(int argc, char** argv) {
  if (argc != 2) return 2;
  FILE* output = fopen(argv[1], "wb");
  if (output == NULL) return 3;

  uint16_t strip[cyd_motion::kWidth * 8];
  for (size_t c = 0; c < sizeof(kCases) / sizeof(kCases[0]); ++c) {
    for (int y = 0; y < cyd_motion::kHeight; y += 8) {
      cyd_motion::renderRect(kCases[c].effect, kCases[c].controls,
                             kCases[c].frame, 0, y,
                             cyd_motion::kWidth, 8, strip);
      if (!writeWords(output, strip, 8 * cyd_motion::kWidth)) {
        fclose(output);
        return 4;
      }
    }
  }

  // renderPixel is checked only as a probe against the already-rendered rows.
  static const int kProbeXY[][2] = {{0, 0}, {159, 119}, {160, 120},
                                     {319, 239}, {77, 198}};
  for (int effect = 0; effect < 4; ++effect) {
    const Effect selected = static_cast<Effect>(effect);
    const Controls controls = {220, 0, 1};
    for (size_t i = 0; i < sizeof(kProbeXY) / sizeof(kProbeXY[0]); ++i) {
      const uint16_t pixel = cyd_motion::renderPixel(
          selected, controls, 96, kProbeXY[i][0], kProbeXY[i][1]);
      if (!writeWords(output, &pixel, 1)) {
        fclose(output);
        return 5;
      }
    }
  }

  return fclose(output) == 0 ? 0 : 6;
}
