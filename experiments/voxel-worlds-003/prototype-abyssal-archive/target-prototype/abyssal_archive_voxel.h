#pragma once

#include "visions/scene.h"

#if defined(VISIONS_ABYSSAL_COUNT_WORK)
namespace visions { namespace population {
struct AbyssalArchiveWorkCounters {
  uint32_t columns, depth_samples, clear_writes, floor_writes, wall_writes, rib_writes;
};
extern AbyssalArchiveWorkCounters gAbyssalArchiveWork;
}}
#endif

namespace visions { namespace population {

// Experimental scene factory. It is deliberately not part of the production
// population registry yet; integration follows visual and target qualification.
Scene* makeAbyssalArchiveVoxel();

}} // namespace visions::population
