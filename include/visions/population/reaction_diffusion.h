#pragma once
#include <cstdint>
namespace visions { namespace population {
// Periodic Gray-Scott step. Concentrations and F/K are Q12 values in [0,4096].
// Stencil: (-20 centre + 4 cardinal neighbours + 1 diagonal neighbours)/20.
// Du=diffusion_q8/256, Dv=Du/2, dt=1 (default Du=1); diffusion_q8 is [0,256].
// Signed divisions truncate toward zero. Outputs clamp to [0,4096]. Dimensions
// are positive and width*height fits int; inputs/outputs must be disjoint.
void grayScottQ12(const uint16_t* u, const uint16_t* v, uint16_t* out_u,
                  uint16_t* out_v, int width, int height, int feed, int kill, int diffusion_q8 = 256);
// Higher-precision alternative using the same uint16_t storage. Concentrations
// are Q15 [0,32768]; F/K remain Q12 [0,4096]. Other contracts match Q12.
// Products remain within signed int32_t range for valid input concentrations.
void grayScottQ15(const uint16_t* u, const uint16_t* v, uint16_t* out_u,
                  uint16_t* out_v, int width, int height, int feed, int kill, int diffusion_q8 = 256);
// Same Q15/Q12 domains, with nearest signed rounding (ties away from zero)
// at each stencil, reaction, diffusion and feed/kill division.
void grayScottQ15Rounded(const uint16_t* u, const uint16_t* v, uint16_t* out_u,
                  uint16_t* out_v, int width, int height, int feed, int kill, int diffusion_q8 = 256);
// Deterministic concentration seeds shared by the live scene and comparison
// laboratory. Positive dimensions and width*height output entries; no allocation.
void seedMorphogenQ12(uint16_t* u, uint16_t* v, int width, int height, uint32_t seed, unsigned preset);
}} // namespace visions::population
