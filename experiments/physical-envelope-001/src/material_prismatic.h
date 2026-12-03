#ifndef CYD_VISI0NS_MATERIAL_PRISMATIC_H
#define CYD_VISI0NS_MATERIAL_PRISMATIC_H

#include <stddef.h>
#include <stdint.h>

namespace vl {

constexpr int kPrismaticFxWidth = 320;
constexpr int kPrismaticFxHeight = 240;

// Draw a deterministic, animated RGB565 prismatic interference texture at
// native resolution. The caller owns a contiguous width*rows destination.
// Tick is an explicit nominal-30Hz frame clock. Valid crops and strips are
// anchored to full-screen coordinates and match a full-frame render exactly.
void renderPrismaticTexture(uint16_t* dst, int x0, int y0, int width, int rows,
                            uint32_t tick);

}  // namespace vl

#endif  // CYD_VISI0NS_MATERIAL_PRISMATIC_H
