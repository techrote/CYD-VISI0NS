#pragma once

#include "../src/shader_textures.h"

namespace shader_caustics_approx {

// Intentional equation simplifications, kept separate from production code.
void renderRect(shader_caustics::Effect effect,
                const shader_caustics::Controls& controls,
                uint32_t frame, int x, int y, int width, int height,
                uint16_t* dst);

}  // namespace shader_caustics_approx
