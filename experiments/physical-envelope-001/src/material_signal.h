#ifndef CYD_VISI0NS_MATERIAL_SIGNAL_H
#define CYD_VISI0NS_MATERIAL_SIGNAL_H

#include <stddef.h>
#include <stdint.h>

namespace vl {

constexpr int kSignalFxWidth = 320;
constexpr int kSignalFxHeight = 240;
constexpr unsigned kSignalFxCount = 8;

// Eight industrial/electrical RGB565 appearances. A nominal 30 Hz tick is
// explicit for deterministic captures. Cached fields have a single owner:
// prepare/render may not overlap across tasks. Every valid crop/strip is
// absolute-screen anchored and exactly matches full-frame raster output.
void prepareSignalFx(uint32_t tick, unsigned effect);
void setSignalFxStorage(uint8_t* storage, size_t bytes);
void renderSignalFx(uint16_t* dst, int x0, int y0, int width, int rows,
                    uint32_t tick, unsigned effect);
const char* signalFxName(unsigned effect);
size_t signalFxStateBytes();

}  // namespace vl

#endif
