#pragma once
#include "visions/scene.h"
namespace visions { namespace population {
#if !defined(ARDUINO)
struct AetherAudit { int x_q8,y_q8,eye,ground; uint32_t frame; unsigned live,projected; bool bins_valid; };
bool inspectAether(const Scene&,AetherAudit&);
bool aetherDepthOracle();
#endif
}}
