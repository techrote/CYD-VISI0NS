#pragma once

#include "async_display_kernel/scene.h"
#include <cstdint>

namespace async_display_kernel { namespace population {

struct WorkCounts {
  uint32_t projection_visits = 0;
  uint32_t accepted_spans = 0;
  uint32_t row_diasync_display_kernel = 0;
  uint32_t fog_evaluations = 0;
  uint32_t stepper_spans = 0;
};

Scene* makeStormglassV2m();
#if !defined(ARDUINO)
Scene* makeStormglassV2mReference();
bool readStormglassV2mWork(const Scene* scene, WorkCounts& out);
#endif

}} // namespace async_display_kernel::population
