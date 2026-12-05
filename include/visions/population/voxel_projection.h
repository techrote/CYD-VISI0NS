#pragma once
namespace visions { namespace population {
// For positive depth and ceiling > 0, max(0,horizon + n/depth) < ceiling
// iff n < limit*depth (limit > 0), otherwise n <= (limit-1)*depth.
// C++ signed division truncates toward zero. All callers bound n and depth.
inline bool voxelVisible(int numerator, int depth, int limit) {
  return limit > 0 ? numerator < limit * depth
                   : numerator <= (limit - 1) * depth;
}
// Work indices 0..159 and 160..319 belong to the two executor lanes.
// Both mappings are permutations, and remain correct for arbitrary disjoint
// subranges. The experimental grouped mapping keeps four adjacent bytes in
// the same lane at the normal 160-column split; it is not a target speed claim.
constexpr unsigned voxelColumn(unsigned work, bool interleave, bool grouped) {
  if (!interleave) return work;
  const unsigned lane = work >= 160u ? 1u : 0u;
  const unsigned local = work - lane * 160u;
  return grouped ? ((local >> 2u) * 8u + (local & 3u) + lane * 4u)
                 : (local * 2u + lane);
}
inline int voxelFog(int color, int target, int amount) {
  return color + (target - color) * amount / 256;
}
}} // namespace visions::population
