#pragma once

#include "visions/scene.h"

namespace visions { namespace population { namespace jungle_candidate {

// Candidate-only factory. It is intentionally not registered in the live app.
Scene* makeJungleScene();

}}} // namespace visions::population::jungle_candidate
