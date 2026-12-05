#pragma once

#include <cstdint>

namespace visions { namespace population {
namespace detail {

// Exact reference for projecting a signed Q15 ray through a Q8 distance.
inline int32_t oceanOffsetQ8Reference(int ray_q15, uint32_t distance_q8) {
  return int32_t(int64_t(ray_q15) * int64_t(distance_q8) / 32768);
}

// Exact signed-truncating result using only 32-bit products. Split |ray| into
// 128*high + low. If high*distance = 256*q + r, then
//
//   |ray|*distance/32768 = q + (128*r + low*distance)/32768.
//
// The ocean camera bounds high*distance and the tail well below UINT32_MAX.
inline int32_t oceanOffsetQ8Split32(int ray_q15, uint32_t distance_q8) {
  const uint32_t magnitude = uint32_t(ray_q15 < 0 ? -int64_t(ray_q15) : ray_q15);
  const uint32_t high = magnitude >> 7;
  const uint32_t low = magnitude & 127u;
  const uint32_t high_product = high * distance_q8;
  const uint32_t tail = ((high_product & 255u) << 7) + low * distance_q8;
  const uint32_t offset = (high_product >> 8) + (tail >> 15);
  return ray_q15 < 0 ? -int32_t(offset) : int32_t(offset);
}

// Approximate Q12 direction helpers retained as a separately selectable
// quality/speed experiment. The maximum camera displacement is under 8/256
// world units for the registered ocean projection bounds.
inline int oceanRayQ12(int ray_q15) {
  return ray_q15 >= 0 ? (ray_q15 + 4) / 8 : -((-ray_q15 + 4) / 8);
}

inline int32_t oceanOffsetQ8Q12(int ray_q12, uint32_t distance_q8) {
  const int32_t product = int32_t(ray_q12) * int32_t(distance_q8);
  return product >= 0 ? product / 4096 : -((-product) / 4096);
}

} // namespace detail
}} // namespace visions::population
