#pragma once
#include "visions/scene.h"
namespace visions { namespace population {
#if !defined(ARDUINO)
struct NimbusAudit { int x_q8,y_q8,eye,ground; uint32_t frame; unsigned layer0,layer1; bool valid; };
bool inspectNimbus(const Scene&,NimbusAudit&);
bool nimbusCloudOracle();
#endif
}}
