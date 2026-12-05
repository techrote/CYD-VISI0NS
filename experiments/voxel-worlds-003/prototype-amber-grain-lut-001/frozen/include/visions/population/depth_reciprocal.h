#pragma once

#include <array>
#include <cstdint>

namespace visions { namespace population {
namespace detail {

constexpr std::array<uint16_t, 169> makeVoxelDepthReciprocals() {
  std::array<uint16_t, 169> values{};
  for (unsigned depth = 2; depth <= 168; ++depth)
    values[depth] = uint16_t(65536u / depth);
  return values;
}

inline constexpr auto kVoxelDepthReciprocal = makeVoxelDepthReciprocals();

// Exact signed truncating division for the voxel projections' bounded inputs:
// |numerator| < 16,384 and depth in [2, 168]. The floored reciprocal never
// overestimates the quotient; its maximum error is < 16,384 / 65,536 = 0.25,
// so at most one upward correction is needed. The maximum product also fits
// uint32_t: 16,383 * (65,536 / 2) < 2^32.
inline int divideVoxelDepth(int numerator, unsigned depth) {
  const bool negative = numerator < 0;
  const unsigned magnitude = unsigned(negative ? -numerator : numerator);
  unsigned quotient = (magnitude * kVoxelDepthReciprocal[depth]) >> 16;
  if ((quotient + 1u) * depth <= magnitude) ++quotient;
  return negative ? -int(quotient) : int(quotient);
}

} // namespace detail
}} // namespace visions::population
