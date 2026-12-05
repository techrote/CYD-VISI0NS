#pragma once

#include "visions/scene.h"

namespace visions { namespace population {

// Standalone scene candidate. Population registry integration is intentionally
// left to the root agent after review.
extern const SceneInfo kSaltglassDunesVoxelInfo;
Scene* makeSaltglassDunesVoxel();

#if defined(VISIONS_SALTGLASS_TEST_HOOKS)
struct SaltglassWrapMetrics {
  unsigned max_edge_height_step;
  unsigned route_seam_delta_q8;
};
SaltglassWrapMetrics saltglassWrapMetrics(uint32_t seed, unsigned preset);
#endif

}} // namespace visions::population
