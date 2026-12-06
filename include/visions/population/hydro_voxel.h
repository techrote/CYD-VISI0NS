#pragma once
#include "visions/scene.h"
namespace visions { namespace population {
#if !defined(ARDUINO)
struct HydroAudit { int x_q8,y_q8,eye,surface; uint32_t frame; unsigned wet,shallow; bool valid; };
bool inspectHydro(const Scene&,HydroAudit&);
bool hydroReflectionOracle();
#endif
}}
