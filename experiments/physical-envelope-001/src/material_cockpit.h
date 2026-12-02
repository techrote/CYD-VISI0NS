#ifndef CYD_VISI0NS_MATERIAL_COCKPIT_H
#define CYD_VISI0NS_MATERIAL_COCKPIT_H

#include <stddef.h>
#include <stdint.h>

namespace vl {

constexpr int kCockpitSceneWidth = 320;
constexpr int kCockpitSceneHeight = 240;

// Standalone native-resolution cockpit composition. This draws only the
// cockpit scene and its own exterior vista; it is not a game-world overlay.
// The caller owns the RGB565 output tile, whose stride equals width.
void renderCockpitScene(uint16_t* dst, int x0, int y0, int width, int rows,
                        uint32_t tick);

size_t cockpitSceneStateBytes();

}  // namespace vl

#endif  // CYD_VISI0NS_MATERIAL_COCKPIT_H
