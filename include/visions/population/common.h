#pragma once
#include "visions/scene.h"
#include <algorithm>
#include <cmath>

namespace visions { namespace population {
constexpr int kFieldW = 160, kFieldH = 120;
constexpr float kTau = 6.2831853071795864769f;
extern const int16_t kSine[256];
inline int sine(uint32_t phase) {
  const unsigned i = (phase >> 8) & 255u;
  const int a = kSine[i], b = kSine[(i + 1u) & 255u];
  return a + (b - a) * int(phase & 255u) / 256;
}
inline int wave(uint32_t phase) { return (sine(phase) + 32768) >> 8; }
inline int clamp8(int x) { return std::max(0, std::min(255, x)); }
inline float unit(float x) { return std::isfinite(x) ? std::max(0.0f, std::min(1.0f, x)) : 0.5f; }
inline uint32_t mix(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; return x ^ (x >> 16); }
inline uint64_t hashWord(uint64_t h, uint32_t word) {
  uint8_t bytes[4] = {uint8_t(word), uint8_t(word >> 8), uint8_t(word >> 16), uint8_t(word >> 24)};
  return hashBytes(bytes, 4, h);
}
inline uint16_t dim565(uint16_t c, unsigned intensity) {
  const unsigned r = ((c >> 11) * intensity + 127) / 255;
  const unsigned g = (((c >> 5) & 63) * intensity + 127) / 255;
  const unsigned b = ((c & 31) * intensity + 127) / 255;
  return uint16_t((r << 11) | (g << 5) | b);
}
inline uint16_t mix565(uint16_t a, uint16_t b, unsigned t) {
  const unsigned it = 256u - t;
  return uint16_t(((((a >> 11) * it + (b >> 11) * t) >> 8) << 11) |
                 (((((a >> 5) & 63) * it + ((b >> 5) & 63) * t) >> 8) << 5) |
                 (((a & 31) * it + (b & 31) * t) >> 8));
}
inline unsigned sample2(const uint8_t* field, int x, int y) {
  const int sx = x >> 1, sy = y >> 1;
  const int nx = std::min(sx + 1, kFieldW - 1), ny = std::min(sy + 1, kFieldH - 1);
  unsigned a = field[sy * kFieldW + sx], b = field[ny * kFieldW + sx];
  if (x & 1) { a = (a + field[sy * kFieldW + nx] + 1) >> 1; b = (b + field[ny * kFieldW + nx] + 1) >> 1; }
  return (y & 1) ? (a + b + 1) >> 1 : a;
}
inline unsigned sample4(const uint8_t* field, int x, int y) {
  const int sx = x >> 2, sy = y >> 2, nx = std::min(sx + 1, 79), ny = std::min(sy + 1, 59);
  const int fx = x & 3, fy = y & 3;
  const int a = field[sy * 80 + sx] * (4 - fx) + field[sy * 80 + nx] * fx;
  const int b = field[ny * 80 + sx] * (4 - fx) + field[ny * 80 + nx] * fx;
  return unsigned((a * (4 - fy) + b * fy + 8) >> 4);
}
inline void addPoint(uint8_t* field, int x, int y, unsigned value) {
  if (unsigned(x) < unsigned(kFieldW) && unsigned(y) < unsigned(kFieldH)) {
    uint8_t& c = field[y * kFieldW + x]; c = uint8_t(std::min(255u, unsigned(c) + value));
  }
}
inline void line(uint8_t* field, int x0, int y0, int x1, int y1, unsigned value) {
  const int dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  const int dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int error = dx + dy;
  for (int guard = 0; guard < 400; ++guard) {
    addPoint(field, x0, y0, value);
    if (x0 == x1 && y0 == y1) return;
    const int e = 2 * error;
    if (e >= dy) { error += dy; x0 += sx; }
    if (e <= dx) { error += dx; y0 += sy; }
  }
}
enum SceneIndex : size_t { GateIndex, AshfireIndex, KaleidoIndex, GlyphfallIndex,
  AttractorIndex, FlowfieldIndex, MorphogenIndex, ExcitableIndex, OrganismIndex,
  FeedbackIndex, VoxelIndex, ReticulumIndex, FluidIndex, WorldsIndex, TidelockIndex,
  OceanIndex, CanopyVoxelIndex, RiftVoxelIndex, SolarFluxVoxelIndex,
  SaltglassDunesVoxelIndex, StormglassVoxelIndex, VerdantSinkVoxelIndex,
  CitadelVoxelIndex, StormglassV2AIndex, StormglassV2BIndex,
  RenaissanceIndex, ExpeditionIndex, AtlasCelestialIndex, AtlasBiomesIndex, AtlasVoyagerIndex, StrataDepthsIndex, StrataSkyworksIndex, StrataFrontierIndex, VolumeRelicsIndex, VolumeLifeIndex, VolumeHorizonsIndex, KineticCosmosIndex, KineticLifeIndex, KineticMachinaIndex, AetherStormIndex, AetherEcologyIndex, AetherCosmosIndex, HydroMirrorIndex, HydroShoalsIndex, HydroRiversIndex, NimbusSkiesIndex, NimbusClimesIndex, NimbusExpeditionsIndex, RadiancePolarIndex, RadianceNebulaIndex, RadianceExpeditionsIndex, PrismGatesIndex, PrismLifeIndex, PrismExpeditionsIndex, PrismTopologyIndex, PrismArchitectureIndex, PrismHarmonicsIndex, PrismVoyagesIndex, PrismManifoldsIndex, PrismMonumentsIndex, PrismResonanceIndex, PrismGravityIndex, PrismPolyhedraIndex, PrismArcadesIndex, PrismFieldsIndex, PrismInfinityIndex, PrismCurvatureIndex, PrismMegastructuresIndex, PrismWeavesIndex, PrismDeepflightIndex, PrismVectorAssaultIndex, PrismTunnelWarsIndex, PrismBattlezoneHorizonsIndex, PrismArcadeFluxIndex, PrismSpaceBattleIndex, PrismVectorRacingIndex, PrismVectorMazesIndex, PrismPlanetaryIndex, VaultDepthsIndex, VaultRelicsIndex, VaultExpeditionsIndex, VaultBastionsIndex, VaultMachinaIndex, VaultLivingIndex, VaultDeepwaysIndex, VaultSkylinesIndex, VaultGeologyIndex, VaultInfrastructureIndex, VaultXenoIndex, VaultKineticMachinaIndex, VaultTransformingIndex, VaultBiomechanicsIndex, VaultDynamicExpeditionsIndex, VaultVelocityMachinaIndex, VaultAdaptiveStructuresIndex, VaultRapidBiosystemsIndex, VaultFastDescentsIndex, SceneCount };
extern const SceneInfo kInfo[SceneCount];
Scene* makeGate(); Scene* makeAshfire(); Scene* makeKaleido(); Scene* makeGlyphfall();
Scene* makeAttractor(); Scene* makeFlowfield(); Scene* makeMorphogen(); Scene* makeExcitable();
Scene* makeOrganism(); Scene* makeFeedback(); Scene* makeVoxel(); Scene* makeReticulum();
Scene* makeWorlds();
Scene* makeTidelock();
Scene* makeOcean();
Scene* makeCanopyVoxel();
Scene* makeRiftVoxel();
Scene* makeSolarFluxVoxel();
Scene* makeSaltglassDunesVoxel();
Scene* makeStormglassVoxel();
Scene* makeVerdantSinkVoxel();
Scene* makeCitadelVoxel();
Scene* makeStormglassV2A();
Scene* makeStormglassV2b();
Scene* makeRenaissance(); Scene* makeExpedition();
Scene* makeAtlasCelestial(); Scene* makeAtlasBiomes(); Scene* makeAtlasVoyager();
Scene* makeStrataDepths(); Scene* makeStrataSkyworks(); Scene* makeStrataFrontier();
Scene* makeVolumeRelics(); Scene* makeVolumeLife(); Scene* makeVolumeHorizons();
Scene* makeKineticCosmos(); Scene* makeKineticLife(); Scene* makeKineticMachina();
Scene* makeAetherStorm(); Scene* makeAetherEcology(); Scene* makeAetherCosmos();
Scene* makeHydroMirror(); Scene* makeHydroShoals(); Scene* makeHydroRivers();
Scene* makeNimbusSkies(); Scene* makeNimbusClimes(); Scene* makeNimbusExpeditions();
Scene* makeRadiancePolar(); Scene* makeRadianceNebula(); Scene* makeRadianceExpeditions();
Scene* makePrismGates(); Scene* makePrismLife(); Scene* makePrismExpeditions();
Scene* makePrismTopology(); Scene* makePrismArchitecture(); Scene* makePrismHarmonics(); Scene* makePrismVoyages();
Scene* makePrismManifolds(); Scene* makePrismMonuments(); Scene* makePrismResonance(); Scene* makePrismGravity();
Scene* makePrismPolyhedra(); Scene* makePrismArcades(); Scene* makePrismFields(); Scene* makePrismInfinity();
Scene* makePrismCurvature(); Scene* makePrismMegastructures(); Scene* makePrismWeaves(); Scene* makePrismDeepflight();
Scene* makePrismVectorAssault(); Scene* makePrismTunnelWars(); Scene* makePrismBattlezoneHorizons(); Scene* makePrismArcadeFlux();
Scene* makePrismSpaceBattle(); Scene* makePrismVectorRacing(); Scene* makePrismVectorMazes(); Scene* makePrismPlanetary();
Scene* makeVaultDepths(); Scene* makeVaultRelics(); Scene* makeVaultExpeditions();
Scene* makeVaultBastions(); Scene* makeVaultMachina(); Scene* makeVaultLiving(); Scene* makeVaultDeepways();
Scene* makeVaultSkylines(); Scene* makeVaultGeology(); Scene* makeVaultInfrastructure(); Scene* makeVaultXeno();
Scene* makeVaultKineticMachina(); Scene* makeVaultTransforming(); Scene* makeVaultBiomechanics(); Scene* makeVaultDynamicExpeditions();
Scene* makeVaultVelocityMachina(); Scene* makeVaultAdaptiveStructures(); Scene* makeVaultRapidBiosystems(); Scene* makeVaultFastDescents();
}} // namespace visions::population
