#pragma once
#include "visions/scene.h"

namespace visions { namespace population {
// Periodic staggered grid: u[x,y] is at (x+1/2,y), v[x,y] at (x,y+1/2),
// while pressure/dye are cell-centred. Grid spacing and step duration are one.
// Positive dimensions, disjoint output arrays, finite input components [-4,4].
// dt and retention lie in [0,1]. The byte dye is an artistic concentration,
// not a conservative transported mass density.
// All kernels allocate nothing. Projection scratch is independent of inputs.
void fluidAdvectVelocity(const float* u, const float* v, float* next_u, float* next_v,
                         int width, int height, float dt, float retention);
void fluidAdvectDye(const uint8_t* dye, const float* u, const float* v, uint8_t* next,
                    int width, int height, float dt, float retention);
// Bounded MacCormack dye alternative. Predictor holds width*height floats;
// correction clamps to the original departure-cell neighbourhood before the
// same final byte truncation. Predictor and output do not alias any input.
void fluidAdvectDyeCorrected(const uint8_t* dye, const float* u, const float* v,
                             uint8_t* next, float* predictor, int width, int height,
                             float dt, float retention);
void fluidDivergence(const float* u, const float* v, float* divergence, int width, int height);
// Weighted Jacobi, omega=2/3, solves laplacian(p)=divergence. The supplied
// pressure is a finite initial guess. Each iteration is synchronous. With zero
// iterations, subtract the gradient of that initial guess. Final pressure is
// retained in pressure, including odd iteration counts. Positive dimensions.
void fluidProject(float* u, float* v, float* pressure, float* divergence, float* scratch,
                  int width, int height, unsigned iterations);

struct FluidMetrics {
  double divergence_rms = 0;
  double kinetic_mean = 0;
  float maximum_component = 0;
  uint32_t dye_sum = 0;
  uint64_t velocity_hash = 0;
  uint32_t simulation_updates = 0;
  bool finite = true;
};
class FluidScene : public Scene {
 public:
  virtual FluidMetrics metrics() const = 0;
};
// The registered Scene uses corrected dye. false retains the complete
// first-order alternative for matched numerical and graphical comparison.
FluidScene* makeFluid(bool corrected_dye = true);
}} // namespace visions::population
