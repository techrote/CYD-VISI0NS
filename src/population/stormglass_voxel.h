#pragma once

#include "visions/scene.h"

namespace visions { namespace population {

// Standalone candidate, deliberately not registered in the firmware.
Scene* makeStormglassVoxel();
size_t stormglassObjectBytes();

#if defined(VISIONS_STORMGLASS_COUNT_WORK)
extern uint32_t stormglassProjectionSamples;
#endif

}} // namespace visions::population
