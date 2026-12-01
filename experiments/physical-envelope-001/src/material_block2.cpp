#include "material_block2.h"

#include "material_dispatch.h"

namespace vl {

bool materialBlock2Supported(unsigned effect) {
    return effect == kMaterialIce || effect == kMaterialMercury ||
           effect == kMaterialLava;
}

bool renderMaterialBlock2(uint16_t* dst, int x0, int y0, int width, int rows,
                          uint32_t tick, unsigned effect) {
    if (!dst || !materialBlock2Supported(effect) || width <= 0 || rows <= 0 ||
        x0 < 0 || y0 < 0 || x0 > 320 || y0 > 240 ||
        width > 320 - x0 || rows > 240 - y0) return false;

    prepareMaterialFx(tick, effect);
    for (int row = 0; row < rows;) {
        const int y = y0 + row;
        const int repeatRows = ((y & 1) == 0 && row + 1 < rows) ? 2 : 1;
        for (int col = 0; col < width;) {
            const int x = x0 + col;
            const int repeatCols = ((x & 1) == 0 && col + 1 < width) ? 2 : 1;
            uint16_t pixel = 0;
            renderMaterialFx(&pixel, x & ~1, y & ~1, 1, 1, tick, effect);
            for (int dy = 0; dy < repeatRows; ++dy) {
                uint16_t* out = dst + (row + dy) * width + col;
                out[0] = pixel;
                if (repeatCols == 2) out[1] = pixel;
            }
            col += repeatCols;
        }
        row += repeatRows;
    }
    return true;
}

}  // namespace vl
