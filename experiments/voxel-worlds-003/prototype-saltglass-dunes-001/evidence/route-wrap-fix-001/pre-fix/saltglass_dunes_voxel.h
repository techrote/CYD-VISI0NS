#pragma once

#include "visions/scene.h"

namespace visions { namespace population {

// Standalone scene candidate. Population registry integration is intentionally
// left to the root agent after review.
extern const SceneInfo kSaltglassDunesVoxelInfo;
Scene* makeSaltglassDunesVoxel();

}} // namespace visions::population
