// Fixed graphical workloads for compiler inspection. No elapsed-time claim.
#include "visions/kernels/math.h"
extern "C" void visions_probe_bilinear_scalar(const uint8_t* field, uint8_t* output, int y) {
  for (int x = 0; x < 320; ++x)
    output[x] = visions::kernels::bilinear8(field, 81, 61, x * 64, y * 64);
}
extern "C" void visions_probe_bilinear_cached(const uint8_t* field, uint8_t* output, int y) {
  visions::kernels::Bilinear8Row row(field, 81, 61, y * 64);
  for (int x = 0; x < 320; ++x) output[x] = row.sample(x * 64);
}
