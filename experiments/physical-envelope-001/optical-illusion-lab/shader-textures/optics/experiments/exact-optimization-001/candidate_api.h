#pragma once

#include "../../shader_textures.h"

// Opt-in comparison APIs. Link only the generated source(s) selected for a
// build. These functions accept the production Effect/Controls types and have
// no display or allocation side effects.
namespace optics_full_sine {
void renderRows(shader_textures::Effect effect, uint16_t* destination,
                int first_row, int row_count,
                const shader_textures::Controls& controls, uint32_t frame);
}

namespace optics_reused_macro {
void renderRows(shader_textures::Effect effect, uint16_t* destination,
                int first_row, int row_count,
                const shader_textures::Controls& controls, uint32_t frame);
}

namespace optics_pruned_warp_ripple {
void renderRows(shader_textures::Effect effect, uint16_t* destination,
                int first_row, int row_count,
                const shader_textures::Controls& controls, uint32_t frame);
}


namespace optics_thinfilm_turbulence_reuse {
void renderRows(shader_textures::Effect effect, uint16_t* destination,
                int first_row, int row_count,
                const shader_textures::Controls& controls, uint32_t frame);
}
