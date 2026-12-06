#pragma once

#include "visions/scene.h"

namespace visions { namespace population {

// Isolated Cobalt Runnel derivative; it is intentionally not registered.
Scene* makeStormglassV2A();
size_t stormglassV2AObjectBytes();

#if defined(VISIONS_STORMGLASS_V2A_COUNT_WORK)
extern uint32_t stormglassV2AProjectionSamples;
#endif

}} // namespace visions::population
