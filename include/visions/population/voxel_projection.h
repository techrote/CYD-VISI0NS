#pragma once
namespace visions { namespace population {
// For positive depth and ceiling > 0, max(0,horizon + n/depth) < ceiling
// iff n < limit*depth (limit > 0), otherwise n <= (limit-1)*depth.
// C++ signed division truncates toward zero. All callers bound n and depth.
inline bool voxelVisible(int numerator, int depth, int limit) {
  return limit > 0 ? numerator < limit * depth
                   : numerator <= (limit - 1) * depth;
}
inline int voxelFog(int color, int target, int amount) {
  return color + (target - color) * amount / 256;
}
}} // namespace visions::population
