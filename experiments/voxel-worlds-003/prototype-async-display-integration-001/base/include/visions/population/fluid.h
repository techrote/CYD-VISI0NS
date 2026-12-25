#pragma once
#include "visions/scene.h"

namespace visions { namespace population {
// Periodic staggered grid: u[x,y] is at (x+1/2,y), v[x,y] at (x,y+1/2),
// while pressure/dye are cell-centred. Grid spacing and step duration are one.
// Positive dimensions, disjoint output arrays, finite input components [-4,4].
// dt and retention lie in [0,1]. The byte dye is an artistic concentration,
// not a conservative transported mass density.
// All kernels allocate nothing. Projection scratch is independent of inputs.
// An optional synchronous executor partitions immutable-source/disjoint-output
// rows. Each returned dispatch is a complete barrier before any pointer swap.
// Null selects serial execution. A supplied unavailable worker must fall back
// to the complete caller range, as required by ComputeExecutor's contract.
void fluidAdvectVelocity(const float* u, const float* v, float* next_u, float* next_v,
                         int width, int height, float dt, float retention, ComputeExecutor* compute = nullptr);
void fluidAdvectDye(const uint8_t* dye, const float* u, const float* v, uint8_t* next,
                    int width, int height, float dt, float retention, ComputeExecutor* compute = nullptr);
// Bounded MacCormack dye alternative. Predictor holds width*height floats;
// correction clamps to the original departure-cell neighbourhood before the
// same final byte truncation. Predictor and output do not alias any input.
void fluidAdvectDyeCorrected(const uint8_t* dye, const float* u, const float* v,
                             uint8_t* next, float* predictor, int width, int height,
                             float dt, float retention, ComputeExecutor* compute = nullptr);
void fluidDivergence(const float* u, const float* v, float* divergence, int width, int height,
                     ComputeExecutor* compute = nullptr);
// Weighted Jacobi, omega=2/3, solves laplacian(p)=divergence. The supplied
// pressure is a finite initial guess. Each iteration is synchronous. With zero
// iterations, subtract the gradient of that initial guess. Final pressure is
// retained in pressure, including odd iteration counts. Positive dimensions.
void fluidProject(float* u, float* v, float* pressure, float* divergence, float* scratch,
                  int width, int height, unsigned iterations, ComputeExecutor* compute = nullptr);

struct FluidMetrics {
  double divergence_rms = 0;
  double kinetic_mean = 0; // mean(u*u+v*v); projection-spectrum uses mean((u*u+v*v)/2).
  float maximum_component = 0;
  uint32_t dye_sum = 0;
  uint64_t velocity_hash = 0;
  uint32_t simulation_updates = 0;
  bool finite = true;
};
// Input is in [0,196608). This separate third-rate clock preserves the Q16
// sine period across both intermediate phase and update-counter rollover.
inline uint32_t fluidAdvanceThirdClock(uint32_t clock) {
  const uint32_t next = clock + 193u;
  return next >= 196608u ? next - 196608u : next;
}
class FluidScene : public Scene {
 public:
  virtual FluidMetrics metrics() const = 0;
};
// The registered Scene uses corrected dye. false retains the complete
// first-order alternative for matched numerical and graphical comparison.
FluidScene* makeFluid(bool corrected_dye = true);
}} // namespace visions::population
