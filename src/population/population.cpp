#include "visions/population/common.h"
#include "visions/population/fluid.h"
#include "visions/population/tidelock.h"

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
  {"renaissance", "RENAISSANCE", "Voxel landscapes", "Native procedural crystal, basalt and organic landscapes", "Travel speed", "Eye height", {"Crystal Floodlands", "Basalt Cathedral", "Mycelial Expanse"}, 101376, 0x52454e41u},
  {"expedition", "EXPEDITION", "Voxel landscapes", "Continuous native canyon, city and dune routes", "Travel speed", "Eye height", {"Cloudfall Gorge", "Obsidian Metropolis", "Spectral Dunes"}, 101376, 0x45585045u}
};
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
    case TidelockIndex: return makeTidelock();
    case RenaissanceIndex: return makeRenaissance(); case ExpeditionIndex: return makeExpedition(); default: return nullptr;
  }
}
} // namespace visions
