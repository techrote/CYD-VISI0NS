#if defined(VISIONS_AMBER003_EXPERIMENT)
#if !defined(VISIONS_STORMGLASS_LMN_EXPERIMENT)
#error "Amber003 comparison requires the preserved LMN Amber baseline"
#endif
// One unchanged engine snapshot, three direct factories; no wrapper allocation.
#include "amber003/engine.inc"
#endif
