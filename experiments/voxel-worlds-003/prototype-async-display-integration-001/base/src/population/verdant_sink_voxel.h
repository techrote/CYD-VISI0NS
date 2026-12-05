#pragma once

#include "visions/scene.h"

namespace visions { namespace population {

// Target port of the host-auditioned Verdant Sink scene.
extern const SceneInfo kVerdantSinkInfo;
Scene* makeVerdantSinkVoxel();

}} // namespace visions::population
