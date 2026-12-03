#pragma once
#include <cstddef>
#include <cstdint>

namespace vl {

constexpr int kFluidFxWidth = 320;
constexpr int kFluidFxHeight = 240;
constexpr unsigned kFluidFxCount = 3;

// Independent RGB565 interpretations of CyberSand's acid, water, and mercury
// appearance branches. Tick is a nominal 30 Hz presentation clock. These are
// procedural appearances rather than fluid simulations or alpha composites.
// Effect IDs: 0 acid, 1 water, 2 mercury. Output is contiguous width*rows.
// The cached scalar grids make this a single-owner API; prepare/render calls
// must not overlap between threads. Arbitrary in-bounds crops and row strips
// reproduce the same pixels as a full-frame render. Invalid input is a no-op.
void prepareFluidFx(uint32_t tick, unsigned effect);
void renderFluidFx(uint16_t* dst, int x0, int y0, int width, int rows,
                   uint32_t tick, unsigned effect);
const char* fluidFxName(unsigned effect);
size_t fluidFxStateBytes();

}  // namespace vl
