#ifndef MATERIAL_TRENCH_H
#define MATERIAL_TRENCH_H

#include <stddef.h>
#include <stdint.h>

namespace vl {

constexpr int kTrenchFlightWidth = 320;
constexpr int kTrenchFlightHeight = 240;
constexpr size_t kTrenchFlightObstacleCount = 4;
constexpr size_t kTrenchFlightPatchCacheBytes = 4892U;

// Input for a future live flight loop. steeringQ8 is signed normalized Q8
// steering (clamped internally to +/-256, which projects to +/-24 screen
// pixels); progressQ8 is cumulative forward travel in Q8 world steps. The
// renderer owns no gameplay state.
struct TrenchFlightPose {
  int16_t steeringQ8;
  uint32_t progressQ8;
};

enum TrenchFlightObstacleType {
  kTrenchFlightGate = 1,
  kTrenchFlightCraft = 2,
  kTrenchFlightWallBlock = 3,
  kTrenchFlightOverhang = 4,
};

// Deterministic world-space encounter data shared by drawing and collision
// checks. Values use Q8 world units; a zero openingWidthQ8 denotes a solid
// obstacle, while the gate reports its clear opening.
struct TrenchFlightObstacle {
  TrenchFlightObstacleType type;
  int16_t lateralCenterQ8;
  int16_t verticalCenterQ8;
  uint16_t halfWidthQ8;
  uint16_t halfHeightQ8;
  uint16_t openingWidthQ8;
  uint32_t depthQ8;
};

// Render native-resolution RGB565 tiles from an allocation-free world-only
// first-person trench-flight scene. The caller owns dst and its stride equals
// width. Invalid rectangles leave dst untouched. Cockpit rendering belongs in
// a separate scene/compositor layer.
void renderTrenchFlight(uint16_t* dst, int x0, int y0, int width, int rows,
                        uint32_t tick);

// Pose-aware renderer for gameplay/integration experiments. tick continues to
// drive visual animation; steering and progress independently move the view
// through the scene. The caller owns dst and its stride equals width.
void renderTrenchFlight(uint16_t* dst, int x0, int y0, int width, int rows,
                        uint32_t tick, const TrenchFlightPose& pose);

// Variant for gameplay hits: bit N hides encounter record N for this frame
// while retaining the same projection and world state. Bit 1 suppresses the
// projected craft; the base overload renders all encounters.
void renderTrenchFlight(uint16_t* dst, int x0, int y0, int width, int rows,
                        uint32_t tick, const TrenchFlightPose& pose,
                        uint8_t hiddenEncounterMask);

// Returns records in stable order: gate, craft, side-wall block, overhang.
// The query is pure, allocation-free, and uses the same progress/tick formulas
// as the renderer. Solid records have openingWidthQ8=0.
void queryTrenchFlightObstacles(uint32_t tick,
                                const TrenchFlightPose& pose,
                                TrenchFlightObstacle out[kTrenchFlightObstacleCount]);

// Persistent renderer state is a packed 2bpp material cache. It does not hold
// a framebuffer; its exact static SRAM use is reported here.
size_t trenchFlightStateBytes();

}  // namespace vl

#endif  // MATERIAL_TRENCH_H
