#pragma once
#include <cstdint>
#include <algorithm>
#include <cmath>
namespace visions::kernels {
// Smooth Julia escape correction in Q8: 2-log2(log2(|z|^2)).
// Covers the post-escape range |z|^2 in [4,32], with clamped exterior.
// The caller adds iteration*256. Table/interpolation avoids per-pixel logs.
int16_t escapeCorrectionQ8(float magnitude_squared);
struct JuliaSample { unsigned iterations; float orbit_trap; float magnitude_squared; };
// Finite bounded initial coordinates, |c|<1 and iteration_limit<=96 in scenes.
// Bail out at squared radius4 before each update; no divergent value is reused.
inline JuliaSample juliaFloat(float real, float imag, float c_real, float c_imag,
                             unsigned iteration_limit) {
  float trap = 10.0f, magnitude = 0.0f;
  unsigned iteration = 0;
  for (; iteration < iteration_limit; ++iteration) {
    const float a = real * real, b = imag * imag;
    magnitude = a + b;
    if (magnitude > 4.0f) break;
    trap = std::min(trap, std::abs(real + imag * 0.4f));
    imag = 2.0f * real * imag + c_imag;
    real = a - b + c_real;
  }
  return {iteration, trap, magnitude};
}
}
