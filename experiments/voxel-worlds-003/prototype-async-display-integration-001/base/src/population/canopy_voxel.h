#pragma once

#include "visions/scene.h"

namespace visions { namespace population {

// Unregistered low-camera jungle voxel experiment. Root integration owns the
// population registry; this declaration keeps the implementation independently
// buildable until then.
Scene* makeCanopyVoxel();

}} // namespace visions::population
