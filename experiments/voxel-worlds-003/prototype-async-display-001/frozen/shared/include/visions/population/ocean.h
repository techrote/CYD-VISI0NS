#pragma once

#include "visions/scene.h"

namespace visions { namespace population {

// Metadata alias and factory for the registered Squallglass population scene.
extern const SceneInfo& kOceanInfo;
Scene* makeOcean();

}} // namespace visions::population
