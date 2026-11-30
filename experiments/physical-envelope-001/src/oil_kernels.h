#pragma once
#include <cstddef>
#include <cstdint>
namespace vl {
constexpr int kOilWidth=320;
constexpr int kOilHeight=240;
constexpr int kOilMaxPlanes=4;
constexpr size_t kOilPlaneBytes=static_cast<size_t>(kOilWidth)*kOilHeight/8U;
static_assert(kOilPlaneBytes==9600U,"oil geometry must match packed mask geometry");

// Packed LSB-first semantic planes. Supported counts: 1,2,4.
// Invalid/null inputs are no-ops. Each plane must provide kOilPlaneBytes.
// Geometry is fixed at 320x240 so bit_offset/count refer to that raster.
void fillOilPlanes(uint8_t *const planes[],int layers,uint32_t frame);

// Native RGB565 substrate for an arbitrary tile inside the fixed raster.
void renderOilBase(uint16_t *dst,int x0,int y0,int width,int rows,uint32_t frame);

// Ordered in-place modifier application. Invalid layer counts/null inputs or
// ranges outside the fixed raster are no-ops. Operations by layer:
// 0 cyan/green lift; 1 B/R/G remap; 2 XOR 0x8010; 3 3/4 attenuation.
void applyOilPlanes(uint16_t *pixels,const uint8_t *const planes[],
                    size_t bit_offset,size_t count,int layers);
}
