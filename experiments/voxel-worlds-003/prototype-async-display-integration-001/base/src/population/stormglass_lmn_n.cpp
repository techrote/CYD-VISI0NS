#if defined(VISIONS_STORMGLASS_LMN_EXPERIMENT)
#include "stormglass_lmn/v2n.inc"
#include "stormglass_lmn.h"
#include "stormglass_lmn/named_scene.h"

namespace visions { namespace population {
namespace {
const SceneInfo kInterleavedInfo = lmn_detail::metadata(kV2nInfo, "stormglass-v2n-interleaved", "BREAKWATER INTERLEAVED");
const SceneInfo kGrouped4Info = lmn_detail::metadata(kV2nInfo, "stormglass-v2n-grouped4", "BREAKWATER GROUPED FOUR");
}
Scene* makeStormglassV2nSerialProduction() { return lmn_detail::named(makeStormglassV2nSchedule(0u), kV2nInfo); }
Scene* makeStormglassV2nInterleaved() { return lmn_detail::named(makeStormglassV2nSchedule(1u), kInterleavedInfo); }
Scene* makeStormglassV2nGrouped4() { return lmn_detail::named(makeStormglassV2nSchedule(2u), kGrouped4Info); }
}}
#endif
