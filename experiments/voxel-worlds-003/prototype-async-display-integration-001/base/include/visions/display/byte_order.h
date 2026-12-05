#pragma once
#include <cstddef>
#include <cstdint>

namespace visions::display {
// Exact in-place RGB565 byte-order conversion. The caller supplies count valid
// uint16_t objects; a null pointer is permitted only for count zero. No pixel
// storage or conversion table is allocated. Applying either function twice
// restores the original words.
void swapRgb565Scalar(uint16_t* pixels,size_t count);
// Uses pairs only for four-byte-aligned storage; halfword-aligned storage falls
// back to scalar. memcpy preserves aliasing rules and the final odd word is
// handled independently. This is a comparison candidate, not the default sink.
void swapRgb565Pairs(uint16_t* pixels,size_t count);
} // namespace visions::display
