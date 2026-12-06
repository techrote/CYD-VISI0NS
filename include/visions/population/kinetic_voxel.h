#pragma once
#include "visions/scene.h"
namespace visions { namespace population {
#if !defined(ARDUINO)
struct KineticAudit { int x_q8,y_q8,eye,ground; uint32_t occupied,frame; };
bool kineticCoverageOracle();
bool inspectKinetic(const Scene&,KineticAudit&);
#endif
}}
