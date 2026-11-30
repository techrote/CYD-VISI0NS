#pragma once

#include <cstddef>
#include <cstdint>

namespace vl {

constexpr int kMaskMaxLayers = 8;
constexpr size_t kMaskFrameBytes = 9600; // 320 * 240 / 8, LSB-first.

// Fill `layers` complete packed 320x240 one-bit masks. Supported layer counts
// are 1, 2, 4 and 8. A set bit activates the corresponding ordered modifier.
// `planes[0..layers)` must each point to at least kMaskFrameBytes writable
// non-overlapping bytes. Invalid counts, duplicate/null plane pointers, or a
// null pointer array are a no-op. Generation uses periodic integer patterns
// only; it allocates no memory and does no math-trig.
void fillMaskPlanes(uint8_t *const planes[], int layers, uint32_t frame);

// Apply set mask bits in layer order at arbitrary LSB-first bit_offset. Each
// source plane must cover bit_offset + pixels bits; base/dst must cover pixels
// RGB565 values. Source planes must be mutually disjoint and disjoint from the
// RGB565 buffers. Valid layer counts are 1, 2, 4 and 8. A zero-pixel call is a
// no-op. Exact dst==base aliasing is supported; partial overlap is not.
// Null inputs, unsupported layer counts and size_t range overflow are no-ops.
//
// Operations repeat every four layers:
//   0: invert RGB565 (pixel XOR 0xffff)
//   1: independently floor-halved RGB565 channels
//   2: floor-rounded 50% tint with that layer's fixed RGB565 tint
//   3: XOR the green channel mask (pixel XOR 0x07e0)
// Subsequent enabled layers apply to the already modified pixel.
// Tint order for layers 0..7 is red, green, blue, yellow, magenta, cyan, white,
// and 0x8410 gray. Only layers 2 and 6 use tint under the four-operation cycle.
void applyMaskPlanesReference(const uint16_t *base, uint16_t *dst,
                              const uint8_t *const *planes,
                              size_t bit_offset, size_t pixels, int layers);

// Portable block-of-eight competitor. It loads mask bytes without aligned
// word assumptions and skips destination chunks when every active plane byte
// is zero. The output and alias contract exactly match the reference function.
void applyMaskPlanesFast(const uint16_t *base, uint16_t *dst,
                         const uint8_t *const *planes,
                         size_t bit_offset, size_t pixels, int layers);

} // namespace vl
