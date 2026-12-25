#pragma once
#include <cstddef>

namespace visions::test {
// Independent expected roster: 32 original scenes, 24 merged landscape
// families (PRs 28, 30-36), and 27 merged Prism families (PR 37).
// VISIONS_PR_SCENES_028_036 is now a tooling compatibility define only.
// Extend this contract explicitly when new mainline families are admitted.
inline constexpr std::size_t kMainlineSceneCount = 32u + 24u + 27u;
inline constexpr std::size_t kExpectedSceneCount = kMainlineSceneCount
#if defined(VISIONS_STORMGLASS_LMN_EXPERIMENT)
    + 7u
#endif
#if defined(VISIONS_AMBER003_EXPERIMENT)
    + 3u
#endif
    ;

inline constexpr const char* kMergedSceneIds[] = {
    "atlas-celestial", "atlas-biomes", "atlas-voyager",
    "strata-depths", "strata-skyworks", "strata-frontier",
    "volume-relics", "volume-life", "volume-horizons",
    "kinetic-cosmos", "kinetic-life", "kinetic-machina",
    "aether-storm", "aether-ecology", "aether-cosmos",
    "hydro-mirror", "hydro-shoals", "hydro-rivers",
    "nimbus-skies", "nimbus-climes", "nimbus-expeditions",
    "radiance-polar", "radiance-nebula", "radiance-expeditions",
    "prism-gates", "prism-life", "prism-expeditions",
    "prism-topology", "prism-architecture", "prism-harmonics",
    "prism-voyages", "prism-manifolds", "prism-monuments",
    "prism-resonance", "prism-gravity", "prism-polyhedra",
    "prism-arcades", "prism-fields", "prism-infinity",
    "prism-curvature", "prism-megastructures", "prism-weaves",
    "prism-deepflight", "prism-vector-assault", "prism-tunnel-wars",
    "prism-battlezone-horizons", "prism-arcade-flux", "prism-space-battle",
    "prism-vector-racing", "prism-vector-mazes", "prism-planetary"
};
static_assert(sizeof(kMergedSceneIds) / sizeof(kMergedSceneIds[0]) == 24u + 27u);
} // namespace visions::test
