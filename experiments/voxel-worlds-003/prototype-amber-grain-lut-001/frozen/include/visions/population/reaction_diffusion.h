#pragma once
#include <cstdint>
namespace visions { class Scene; namespace population {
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
// Row subset of the same rounded Q15 step. Sources are immutable; only output
// rows [begin,end) are written. Caller guarantees 0 <= begin <= end <= height.
void grayScottQ15RoundedRows(const uint16_t* u, const uint16_t* v, uint16_t* out_u,
                  uint16_t* out_v, int width, int height, int feed, int kill, int diffusion_q8,
                  unsigned begin, unsigned end);
// Synchronous Jacobi FP32 alternative using in-place concentration planes and
// six width-sized float scratch rows. Inputs are finite [0,1], F/K remain Q12,
// diffusion is Q8. Two planes plus scratch use (2*width*height+6*width)*4 bytes.
// Arrays and scratch must be disjoint. Positive dimensions; no allocation.
void grayScottFloatRolling(float* u, float* v, float* workspace, int width, int height,
                           int feed_q12, int kill_q12, int diffusion_q8 = 256);
// Deterministic concentration seeds shared by the live scene and comparison
// laboratory. Positive dimensions and width*height output entries; no allocation.
void seedMorphogenQ12(uint16_t* u, uint16_t* v, int width, int height, uint32_t seed, unsigned preset);
void seedMorphogenFloat(float* u, float* v, int width, int height, uint32_t seed, unsigned preset);
// Retained complete Scene alternative. Two FP32 planes reuse the derived byte
// appearance as six scratch rows during update, keeping the same 84672-byte
// Arena bound as the default Q15 Scene. The row-dependent update is serial.
Scene* makeMorphogenFloat();
}} // namespace visions::population
