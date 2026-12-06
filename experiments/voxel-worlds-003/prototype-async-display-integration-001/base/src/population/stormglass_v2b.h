#pragma once

#include "visions/scene.h"

namespace visions { namespace population {

// Standalone low-camera storm-ocean derivative; intentionally not registered.
Scene* makeStormglassV2b();
size_t stormglassV2bObjectBytes();

#if defined(VISIONS_STORMGLASS_V2B_COUNT_WORK)
extern uint32_t stormglassV2bProjectionSamples;
#endif

}} // namespace visions::population
