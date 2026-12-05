#pragma once
#include "visions/scene.h"
namespace visions { namespace population {
#if !defined(ARDUINO)
struct PrismAudit { unsigned travel,segments,discarded; int eye; uint32_t frame; };
bool inspectPrism(const Scene&,PrismAudit&);
bool prismOracle();
#endif
}}
