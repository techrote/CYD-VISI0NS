#include "motion_illusions.h"

#include <stdio.h>

struct Case {
  cyd_motion::Controls controls;
  uint32_t frame;
};

int main() {
  static uint8_t map[cyd_motion::kRadialPhaseMapBytes];
  static uint16_t reference[cyd_motion::kPixels];
  static uint16_t accelerated[cyd_motion::kPixels];
  for (size_t i = 0; i < sizeof(map); ++i) map[i] = 0xa5;
  if (!cyd_motion::buildRadialPhaseMap(map, sizeof(map))) {
    fprintf(stderr, "phase-map build rejected exact-size buffer\n");
    return 1;
  }
  const Case cases[] = {
      {{220, 0, 1}, 0}, {{220, 0, 1}, 1}, {{220, 0, 1}, 64},
      {{220, 0, 1}, 255}, {{96, 0, 8}, 127}, {{200, 128, 4}, 311},
      {{255, 255, 8}, 511}, {{0, 0, 8}, 17}, {{173, 37, 7}, 503},
  };
  const size_t case_count = sizeof(cases) / sizeof(cases[0]);
  for (size_t i = 0; i < case_count; ++i) {
    cyd_motion::renderFrame(cyd_motion::kRadialSequence,
                            cases[i].controls, cases[i].frame,
                            reference);
    cyd_motion::renderRadialMapRect(cases[i].controls, cases[i].frame,
                                    0, 0, cyd_motion::kWidth,
                                    cyd_motion::kHeight, map, accelerated);
    for (size_t pixel = 0; pixel < cyd_motion::kPixels; ++pixel) {
      if (reference[pixel] != accelerated[pixel]) {
        fprintf(stderr,
                     "mismatch case=%zu frame=%lu pixel=%zu ref=%04x map=%04x\n",
                     i, static_cast<unsigned long>(cases[i].frame), pixel,
                     reference[pixel], accelerated[pixel]);
        return 1;
      }
    }
  }
  printf("PASS cases=%zu pixels=%zu rgb565_equal=1 phase_map_bytes=%zu\n",
         case_count, cyd_motion::kPixels * case_count, sizeof(map));
  return 0;
}
