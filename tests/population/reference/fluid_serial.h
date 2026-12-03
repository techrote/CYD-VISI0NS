#pragma once
#include "visions/population/fluid.h"
// Qualification-only serial implementation, retained from the admitted
// pre-dispatch source at 075ae24b4abe50eece9f3182ea1119d2c4ce87cb.
// It is not compiled into firmware or the application library.
namespace visions { namespace population { namespace reference {
void fluidAdvectVelocity(const float*, const float*, float*, float*, int, int, float, float);
void fluidAdvectDye(const uint8_t*, const float*, const float*, uint8_t*, int, int, float, float);
void fluidAdvectDyeCorrected(const uint8_t*, const float*, const float*, uint8_t*, float*, int, int, float, float);
void fluidDivergence(const float*, const float*, float*, int, int);
void fluidProject(float*, float*, float*, float*, float*, int, int, unsigned);
FluidScene* makeFluid(bool corrected_dye = true);
}}} // namespace visions::population::reference
