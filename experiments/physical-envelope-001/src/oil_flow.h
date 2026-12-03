#pragma once
#include <cstddef>
#include <cstdint>
namespace vl {
constexpr int kOilFlowWidth=320,kOilFlowHeight=240;
constexpr unsigned kOilFlowPresetCount=3;
// Owner-directed portable reconstruction of CyberSand's swirl/eddy/contour
// appearance model; integer hash changes the exact noise realization. No
// material simulation, burning treatment, or rare sparkle pass is included.
// Presets: 0 "marbled-film" (2x logical zoom, donor speed), 1 "broad-slick"
// (4x zoom, 3/4 speed), 2 "fine-eddies" (1x zoom, donor speed). Nominal 30Hz.
// Fixed two-field grid at 4px spacing; no RGB frame or dynamic allocation.
// Native RGB565 destination, arbitrary valid crops. Invalid input is a no-op.
// State is single-owner; calls must not overlap. Rendering auto-prepares when
// frame/preset changes. Frame repeats after 2^20 counts (~9.7h at 30Hz).
void prepareOilFlow(uint32_t frame,unsigned preset);
void renderOilFlow(uint16_t* dst,int x0,int y0,int width,int rows,
                   uint32_t frame,unsigned preset);
const char* oilFlowPresetName(unsigned preset);
size_t oilFlowStateBytes();
}
