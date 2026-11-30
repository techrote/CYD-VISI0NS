#pragma once
#include <cstdint>
namespace visions { namespace population {
// Periodic Gray-Scott step. Concentrations and F/K are unsigned Q12 values.
// Stencil: (-20 centre + 4 cardinal neighbours + 1 diagonal neighbours)/20.
// Du=diffusion_q8/256, Dv=Du/2, dt=1 (default Du=1). Signed divisions truncate toward zero. Both output
// concentrations clamp to [0,4096]. Inputs/outputs must be disjoint.
void grayScottQ12(const uint16_t* u, const uint16_t* v, uint16_t* out_u,
                  uint16_t* out_v, int width, int height, int feed, int kill, int diffusion_q8 = 256);
}} // namespace visions::population
