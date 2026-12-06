#pragma once
#include "visions/scene.h"
namespace visions { namespace population {
#if !defined(ARDUINO)
struct RadianceAudit { int x_q8,y_q8,eye,ground; uint32_t frame; unsigned active,dual; bool valid; };
bool inspectRadiance(const Scene&,RadianceAudit&);
bool radianceOracle();
#endif
}}
