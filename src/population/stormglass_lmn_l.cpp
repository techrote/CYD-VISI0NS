#if defined(VISIONS_STORMGLASS_LMN_EXPERIMENT)
// Frozen experiment source is inside src/ so OTA source identity hashes it.
#include "stormglass_lmn/v2l.inc"
#include "stormglass_lmn/named_scene.h"
namespace visions { namespace population {
namespace {
constexpr SceneInfo kProductionInfo = kInfo;
constexpr SceneInfo kReferenceInfo = lmn_detail::metadata(kInfo, "stormglass-v2l-reference", "LANTERN REFERENCE");
constexpr SceneInfo kVisibilityInfo = lmn_detail::metadata(kInfo, "stormglass-v2l-visibility", "LANTERN VISIBILITY");
}
Scene* makeStormglassV2lProduction() { return lmn_detail::named(makeStormglassV2l(true, true), kProductionInfo); }
Scene* makeStormglassV2lReferenceProduction() { return lmn_detail::named(makeStormglassV2l(false, false), kReferenceInfo); }
Scene* makeStormglassV2lVisibilityProduction() { return lmn_detail::named(makeStormglassV2l(true, false), kVisibilityInfo); }
}}
#endif
