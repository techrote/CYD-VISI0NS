#pragma once

#include "visions/scene.h"
#include <cstdint>

namespace visions { namespace population {

struct V2lProjectionStats {
  uint64_t sample_visits = 0;
  uint64_t visibility_rejects = 0;
  uint64_t quotient_divides = 0;
  uint64_t material_reads = 0;
  uint64_t depth_bound_evaluations = 0;
};

// `optimized=false` is the exact signed-division oracle; `use_depth_bound`
// independently toggles the PR #27 conservative last-depth bound.
Scene* makeStormglassV2l(bool optimized, bool use_depth_bound,
                         V2lProjectionStats* stats = nullptr);

}} // namespace visions::population
