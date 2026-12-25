#pragma once
#include "visions/scene.h"
namespace visions { namespace population {
#if !defined(ARDUINO)
struct StrataAudit { int x_q8,y_q8,eye,floor,roof; uint32_t frame; };
bool inspectStrata(const Scene&, StrataAudit&);
#endif
}}
