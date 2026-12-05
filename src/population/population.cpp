#include "visions/population/common.h"
#include "visions/population/fluid.h"
#include "visions/population/ocean.h"
#include "visions/population/tidelock.h"
#include "canopy_voxel.h"
#include "rift_voxel.h"
#include "solar_flux_voxel.h"
#include "saltglass_dunes_voxel.h"
#include "stormglass_voxel.h"
#include "verdant_sink_voxel.h"
#include "citadel_voxel.h"
#include "stormglass_v2a.h"
#include "stormglass_v2b.h"
#if defined(VISIONS_STORMGLASS_LMN_EXPERIMENT)
#include "stormglass_lmn.h"
#endif
#if defined(VISIONS_AMBER003_EXPERIMENT)
#include "amber003/amber003.h"
#endif

namespace visions { namespace population {
const SceneInfo kInfo[SceneCount] = {
  {"gate", "GATE", "Polar tunnel", "Perspective tunnel with cached quadrant geometry and three procedural materials", "Travel", "Twist", {"Ember vault", "Circuit throat", "Liquid aperture"}, 76800, 0x47415445u},
  {"ashfire", "ASHFIRE", "Cellular heat", "Wind-driven stochastic heat diffusion with smooth reconstruction", "Fuel", "Crosswind", {"Furnace", "Spirit flames", "Solar corona"}, 19360, 0x41534846u},
  {"kaleido", "KALEIDO", "Geometry", "Concentric rotating star polygons rendered directly from line commands", "Rotation", "Complexity", {"Heptagram", "Orbital loom", "Crystal engine"}, 2304, 0x4b414c45u},
  {"glyphfall", "GLYPHFALL", "Glyph particles", "Deterministic procedural glyph streams with independent lanes and depth", "Velocity", "Persistence", {"Rain script", "Ascending cipher", "Counterflow"}, 640, 0x474c5950u},
  {"attractor", "ATTRACTOR", "Chaotic map", "De Jong attractors accumulated into a 16-bit exposure field with tone mapping", "Exposure", "Shape drift", {"Silk butterfly", "Cinder knot", "Magnetic veil"}, 57600, 0x41545452u},
  {"flowfield", "FLOWFIELD", "Particle advection", "768 particles trace slowly evolving vector fields into an indexed history", "Advection", "Trail length", {"Vortex lattice", "Twin eddies", "Braided current"}, 25440, 0x464c4f57u},
  {"morphogen", "MORPHOGEN", "Reaction-diffusion", "Rounded Q15 Gray-Scott chemistry on a 112 by 84 periodic grid", "Feed", "Kill", {"Coral labyrinth", "Mitosis", "Fingerprint"}, 84672, 0x4d4f5250u},
  {"excitable", "EXCITABLE", "Packed cellular waves", "Four-state excitable automaton stored natively at two bits per cell", "Excitation", "Pacemakers", {"Spiral tissue", "Neural sparks", "Wave collisions"}, 28800, 0x45584349u},
  {"organism", "ORGANISM", "Stochastic growth", "Diffusion-limited branching with bit-packed occupancy and bounded walkers", "Adhesion", "Growth rate", {"Coral colony", "Root network", "Electrode garden"}, 23400, 0x4f524741u},
  {"feedback", "FEEDBACK", "RGB565 image recursion", "Colour-preserving affine feedback with bounded bilinear reconstruction", "Recursion", "Rotation", {"Prism bloom", "Orbit echoes", "Pixel turbine"}, 76800, 0x46454544u},
  {"voxel", "VOXEL", "Heightfield projection", "Front-to-back voxel-space terrain with a compact height map", "Steering", "Altitude", {"Basalt sea", "Dune planet", "Neon citadel"}, 35584, 0x564f5845u},
  {"reticulum", "RETICULUM", "Particle chemotaxis", "Sensing and depositing agents form evolving transport meshes in their own trail field", "Sensor reach", "Trail memory", {"Living mesh", "Foraging veins", "Nomad colonies"}, 53088, 0x52455449u},
  {"fluid", "FLUID", "Pressure-projected flow", "Staggered fluid velocities advect dye through a periodic pressure-projected domain", "Drive", "Dye life", {"Thermal plumes", "Counter-rotors", "Shear tapestry"}, 79872, 0x464c5549u},
  {"voxelworld", "VOXEL WORLDS", "Voxel landscapes", "Three traversable worlds projected to native 320 by 240 indexed pixels", "Flight", "Altitude", {"Cloudsea archipelago", "The Amber Rift", "Lumenopolis"}, 101376, 0x574f524cu},
  {"tidelock", "TIDELOCK", "Voxel landscapes", "Low-camera canyon worlds with a tangent-following river route", "Travel speed", "Eye height", {"Tidelock Chasm", "Obsidian Fault", "Amber Reach"}, 101376, 0x54494445u},
  {"squallglass", "SQUALLGLASS", "Heightfield ocean", "Low open-sea flyover with crossing swell, broken foam and a narrow sunset reflection", "Flyover speed", "Camera height", {"Squallglass", "Bluewater", "Stormbreak"}, 93184, 0x4f434541u},
  {"canopy", "CANOPY VOXEL", "Low-camera voxel jungle", "A native-resolution creek flyover framed by stepped banks and pre-baked canopy silhouettes", "Route pace", "Canopy density", {"Mosslight Creek", "Amberbreak Shallows", "Deep Canopy Basin"}, 101376, 0x51A7C0DEu},
  {"riftvoxel", "RIFT CAUSEWAY", "Voxel landscapes", "Low-camera fault canyon with terraced walls, advancing stone ribs and an animated central seam", "Cruise speed", "Eye height", {"Amber Rift", "Blue Glass Rift", "Cinder Crown"}, 101376, 0x52494654u},
  {"solarflux", "SOLAR FLUX", "Centered voxel solar orbit", "A starless convex photosphere with a close forward-facing orbit and moving flux filaments", "Orbit speed", "Flare lift", {"Crown Arc", "Active Meridian", "Flare Braid"}, 5248, 0x51A2F10Du},
  {"saltglass", "SALTGLASS DUNES", "Fast voxel landscapes", "A low flight over wind-folded dunes and a wandering luminous salt ribbon.", "FLIGHT PACE", "CAMERA HEIGHT", {"ROSEGLASS DAWN", "BLUE SALT MOON", "VERDIGRIS MIRAGE"}, 101376, 0x53414c54u},
  {"stormglass", "STORMGLASS REACH", "Voxel ocean archipelago", "Low forward flight through terraced islands above a rough, world-anchored sea.", "FLIGHT PACE", "EYE HEIGHT", {"EMBER TIDELANDS", "GLACIAL PASSAGE", "VERDANT REACH"}, 101376, 0x53544752u},
  {"verdantsink", "VERDANT SINK", "Low-camera voxel jungle", "Native-resolution creek flyover beneath layered voxel canopies.", "ROUTE PACE", "CAMERA HEIGHT", {"Mosslight Gorge", "Amberbreak Hollow", "Deep Cyan Basin"}, 101376, 0x4a554e47u},
  {"citadelpass", "CITADEL PASS", "Voxel megastructure", "Low-camera forward flight through a stepped citadel canyon with a clear transit lane.", "Route pace", "Camera height", {"Brass Sepulchre", "Cyan Ossuary", "Verdigris Garden"}, 93184, 0x43495459u},
  {"stormglass-v2a", "COBALT RUNNEL", "Voxel storm-ocean flight", "Low flight through a breached basalt sea wall above a rough cobalt channel.", "FLIGHT PACE", "EYE HEIGHT", {"COBALT BREAK", "EMBER BREACH", "GREEN TEMPEST"}, 101376, 0x53544732u},
  {"stormglass-v2b", "LOW SQUALL RUN", "Low-camera storm ocean", "A low flight follows a dark trough between close cross-swells and wind-torn foam.", "FLIGHT PACE", "WAVE CLEARANCE", {"BLACK SQUALL", "CROSS SWELL", "BLUE HOUR"}, 101376, 0x53515632u},
  {"renaissance", "RENAISSANCE", "Voxel landscapes", "Native procedural crystal, basalt and organic landscapes", "Travel speed", "Eye height", {"Crystal Floodlands", "Basalt Cathedral", "Mycelial Expanse"}, 101376, 0x52454e41u},
  {"expedition", "EXPEDITION", "Voxel landscapes", "Continuous native canyon, city and dune routes", "Travel speed", "Eye height", {"Cloudfall Gorge", "Obsidian Metropolis", "Spectral Dunes"}, 101376, 0x45585045u}
#if defined(VISIONS_STORMGLASS_LMN_EXPERIMENT)
  ,{"stormglass-v2l", "LANTERN GORGE", "Stratified canyon voxel flight", "Low river flight with luminous seep cascades; PR27 visibility/depth experiment", "FLIGHT PACE", "EYE HEIGHT", {"BLUE HOUR", "SEEP LANTERNS", "EMBER STRATA"}, 101376, 0x4c414e54u}
  ,{"stormglass-v2m", "AMBER SHEAR", "Voxel river gorge", "Amber strata and fractured shelves; exact scanline quotient and fog experiment", "FLIGHT PACE", "EYE HEIGHT", {"Saffron Divide", "Copper Haze", "Obsidian Glass"}, 101376, 0x414d4252u}
  ,{"stormglass-v2n", "BREAKWATER SWITCHBACK", "Native voxel coast", "Low coastal inlet flight with serial column projection", "FLIGHT PACE", "EYE HEIGHT", {"Blue Current", "Low Sun", "Viridian Squall"}, 101376, 0x5354474eu}
  ,{"stormglass-v2n-interleaved", "BREAKWATER INTERLEAVED", "Native voxel coast", "Breakwater Switchback with interleaved column ownership", "FLIGHT PACE", "EYE HEIGHT", {"Blue Current", "Low Sun", "Viridian Squall"}, 101376, 0x5354474eu}
  ,{"stormglass-v2n-grouped4", "BREAKWATER GROUPED FOUR", "Native voxel coast", "Breakwater Switchback with grouped-four column ownership", "FLIGHT PACE", "EYE HEIGHT", {"Blue Current", "Low Sun", "Viridian Squall"}, 101376, 0x5354474eu}
  ,{"stormglass-v2l-reference", "LANTERN REFERENCE", "Stratified canyon voxel flight", "Lantern Gorge with direct division and full depth traversal", "FLIGHT PACE", "EYE HEIGHT", {"BLUE HOUR", "SEEP LANTERNS", "EMBER STRATA"}, 101376, 0x4c414e54u}
  ,{"stormglass-v2l-visibility", "LANTERN VISIBILITY", "Stratified canyon voxel flight", "Lantern Gorge with early visibility and reciprocal division only", "FLIGHT PACE", "EYE HEIGHT", {"BLUE HOUR", "SEEP LANTERNS", "EMBER STRATA"}, 101376, 0x4c414e54u}
#endif
#if defined(VISIONS_AMBER003_EXPERIMENT)
  ,{"amber003-cache", "AMBER SHEAR CACHE", "Voxel canyon",
  "Low flight through fractured ochre shelves and glowing shear seams",
  "Route pace", "Camera eye height",
  {"Saffron Divide", "Copper Haze", "Obsidian Glass"},
  101376u, 0x414d4252u
}
  ,{"amber003-math", "AMBER SHEAR MATH", "Voxel canyon",
  "Low flight through fractured ochre shelves and glowing shear seams",
  "Route pace", "Camera eye height",
  {"Saffron Divide", "Copper Haze", "Obsidian Glass"},
  101376u, 0x414d4252u
}
  ,{"amber003-worker", "AMBER SHEAR WORKER", "Voxel canyon",
  "Low flight through fractured ochre shelves and glowing shear seams",
  "Route pace", "Camera eye height",
  {"Saffron Divide", "Copper Haze", "Obsidian Glass"},
  101376u, 0x414d4252u
}
#endif
};
const SceneInfo& kOceanInfo = kInfo[OceanIndex];
} // namespace population
const SceneInfo* populationSceneInfo(size_t& count) { count = population::SceneCount; return population::kInfo; }
Scene* createPopulationScene(size_t index) {
  using namespace population;
  switch (index) {
    case GateIndex: return makeGate(); case AshfireIndex: return makeAshfire();
    case KaleidoIndex: return makeKaleido(); case GlyphfallIndex: return makeGlyphfall();
    case AttractorIndex: return makeAttractor(); case FlowfieldIndex: return makeFlowfield();
    case MorphogenIndex: return makeMorphogen(); case ExcitableIndex: return makeExcitable();
    case OrganismIndex: return makeOrganism(); case FeedbackIndex: return makeFeedback();
    case VoxelIndex: return makeVoxel(); case ReticulumIndex: return makeReticulum();
    case FluidIndex: return makeFluid(); case WorldsIndex: return makeWorlds();
    case TidelockIndex: return makeTidelock(); case OceanIndex: return makeOcean();
    case CanopyVoxelIndex: return makeCanopyVoxel(); case RiftVoxelIndex: return makeRiftVoxel();
    case SolarFluxVoxelIndex: return makeSolarFluxVoxel();
    case SaltglassDunesVoxelIndex: return makeSaltglassDunesVoxel();
    case StormglassVoxelIndex: return makeStormglassVoxel();
    case VerdantSinkVoxelIndex: return makeVerdantSinkVoxel();
    case CitadelVoxelIndex: return makeCitadelVoxel();
    case StormglassV2AIndex: return makeStormglassV2A();
    case StormglassV2BIndex: return makeStormglassV2b();
    case RenaissanceIndex: return makeRenaissance(); case ExpeditionIndex: return makeExpedition();
#if defined(VISIONS_STORMGLASS_LMN_EXPERIMENT)
    case StormglassV2LIndex: return makeStormglassV2lProduction();
    case StormglassV2MIndex: return makeStormglassV2m();
    case StormglassV2NIndex: return makeStormglassV2nSerialProduction();
    case StormglassV2NInterleavedIndex: return makeStormglassV2nInterleaved();
    case StormglassV2NGrouped4Index: return makeStormglassV2nGrouped4();
    case StormglassV2LReferenceIndex: return makeStormglassV2lReferenceProduction();
    case StormglassV2LVisibilityIndex: return makeStormglassV2lVisibilityProduction();
#endif
#if defined(VISIONS_AMBER003_EXPERIMENT)
    case Amber003CacheIndex: return makeAmber003Cache();
    case Amber003MathIndex: return makeAmber003Math();
    case Amber003WorkerIndex: return makeAmber003Worker();
#endif
    default: return nullptr;
  }
}
} // namespace visions
