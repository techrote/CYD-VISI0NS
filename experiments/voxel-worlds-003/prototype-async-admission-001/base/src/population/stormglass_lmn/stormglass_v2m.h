#pragma once

#include "visions/scene.h"
#include <cstdint>

namespace visions { namespace population {

struct WorkCounts {
  uint32_t projection_visits = 0;
  uint32_t accepted_spans = 0;
  uint32_t row_divisions = 0;
  uint32_t fog_evaluations = 0;
  uint32_t stepper_spans = 0;
};

Scene* makeStormglassV2m();
#if !defined(ARDUINO)
Scene* makeStormglassV2mReference();
bool readStormglassV2mWork(const Scene* scene, WorkCounts& out);
#endif

}} // namespace visions::population
