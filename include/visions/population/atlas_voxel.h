#pragma once
#include "visions/scene.h"
namespace visions { namespace population {
#if !defined(ARDUINO)
struct AtlasRouteAudit { int x_q8,y_q8,eye,ground; uint32_t frame; };
bool inspectAtlasRoute(const Scene&,AtlasRouteAudit&);
#endif
}}
