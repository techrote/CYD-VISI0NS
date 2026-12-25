#pragma once
#include <cstdint>

namespace visions { struct Palette; namespace population {
// Reconstruct a 112x84 byte concentration field into 320x240 RGB565 pixels.
// Both paths use exact rational 7/20 coordinates and the same relief shading.
// Valid spans have 0 <= x <= 320, 0 <= count <= 320-x and 0 <= y < 240.
// A zero-length span does not dereference field or output. Arrays must be
// disjoint. Both implementations are const, allocation-free and reentrant.
void morphogenRasterReference(const uint8_t* field, const Palette& palette,
                             int x, int y, int count, uint16_t* output);
void morphogenRasterRolling(const uint8_t* field, const Palette& palette,
                           int x, int y, int count, uint16_t* output);
}} // namespace visions::population
