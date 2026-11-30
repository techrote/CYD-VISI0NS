#pragma once

#include <cstdint>

namespace vl {

// One generation of toroidal Conway Life over a packed, LSB-first bit grid.
// The representation matches lifePackedStep: bit (x & 7) in byte
// (y * (width / 8) + x / 8) stores cell (x, y). Width must be a positive
// multiple of 32; height must be positive. Source and destination storage must
// be distinct, non-overlapping buffers of at least width * height / 8 bytes.
// Returns false for null pointers, identical buffers, invalid dimensions, or a
// size calculation that would overflow. On false, destination is untouched.
bool lifeBitsStep(const uint8_t *src, uint8_t *dst, int width, int height);

} // namespace vl
