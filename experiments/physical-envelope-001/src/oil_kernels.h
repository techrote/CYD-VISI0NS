#pragma once
#include <cstddef>
#include <cstdint>
namespace vl {
constexpr int kOilMaxPlanes=4;
void fillOilPlanes(uint8_t *const planes[], int layers, uint32_t frame);
void renderOilBase(uint16_t *dst,int x0,int y0,int width,int rows,uint32_t frame);
void applyOilPlanes(uint16_t *pixels,const uint8_t *const planes[],size_t bit_offset,size_t count,int layers);
}
