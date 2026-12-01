#ifndef CYD_VISI0NS_MATERIAL_NATURE_H
#define CYD_VISI0NS_MATERIAL_NATURE_H

#include <stddef.h>
#include <stdint.h>

namespace vl {

constexpr int kNatureFxWidth = 320;
constexpr int kNatureFxHeight = 240;
constexpr unsigned kNatureFxCount = 8;

// Effect IDs: 0 foam, 1 powder, 2 ice, 3 wet-stone, 4 rust, 5 plant,
// 6 fungus, 7 mite. Time is a nominal 30 Hz presentation counter. The cached
// fields have one owner: prepare/render for this module must not overlap.
void prepareNatureFx(uint32_t tick, unsigned effect);
void setNatureFxStorage(uint8_t* storage, size_t bytes);
void renderNatureFx(uint16_t* dst, int x0, int y0, int width, int rows,
                    uint32_t tick, unsigned effect);
const char* natureFxName(unsigned effect);
size_t natureFxStateBytes();

}  // namespace vl

#endif
