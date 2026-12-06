#pragma once
#include "visions/scene.h"
namespace visions { namespace population {
#if !defined(ARDUINO)
struct VaultAudit { int x_q8,y_q8,eye; unsigned column; uint32_t occupied,frame; uint64_t dynamic_hash; unsigned dynamic_columns; };
bool inspectVault(const Scene&,VaultAudit&);
bool vaultCoverageOracle();
#endif
}}
