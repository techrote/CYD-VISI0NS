#pragma once

#include <cstddef>
#include <cstdint>

namespace vl {

constexpr unsigned kThermalFxCount = 2;

// Classic CYD RGB565 appearances inspired by CyberSand's Fire and Lava
// material branches. Effect 0 is Fire; effect 1 is Lava. Time is a nominal
// 30 Hz tick used only as a deterministic presentation clock.
//
// State is held in two small scalar grids and has one owner: prepare/render
// calls for this module must not overlap between tasks. render auto-prepares
// if tick/effect differ. The destination is contiguous RGB565, width*rows
// pixels. x0/y0 are absolute coordinates in the 320x240 field; arbitrary
// valid strips and crops are supported. Invalid input is a no-op.
void prepareThermalFx(uint32_t tick, unsigned effect);
void renderThermalFx(uint16_t* dst, int x0, int y0, int width, int rows,
                     uint32_t tick, unsigned effect);
// Portrait presentation of Fire only. Coordinates are in a 240x320 logical
// viewport and are mapped into the stable 320x240 Fire design-space field.
void renderThermalFirePortrait(uint16_t* dst, int x0, int y0, int width,
                               int rows, uint32_t tick);
const char* thermalFxName(unsigned effect);
size_t thermalFxStateBytes();

}  // namespace vl
