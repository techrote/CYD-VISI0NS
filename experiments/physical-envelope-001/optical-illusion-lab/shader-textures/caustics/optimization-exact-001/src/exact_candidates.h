#pragma once

#include "shader_textures.h"

namespace shader_caustics_exact {

// Alternative render paths for exact-output comparison. These do not replace
// or modify the production renderer.
void renderRectPaletteMap(shader_caustics::Effect effect,
                          const shader_caustics::Controls& controls,
                          uint32_t frame, int x, int y, int width, int height,
                          uint16_t* dst);

void renderRectRowHoisted(shader_caustics::Effect effect,
                          const shader_caustics::Controls& controls,
                          uint32_t frame, int x, int y, int width, int height,
                          uint16_t* dst);

void renderRectRowMapped(shader_caustics::Effect effect,
                         const shader_caustics::Controls& controls,
                         uint32_t frame, int x, int y, int width, int height,
                         uint16_t* dst);

}  // namespace shader_caustics_exact
