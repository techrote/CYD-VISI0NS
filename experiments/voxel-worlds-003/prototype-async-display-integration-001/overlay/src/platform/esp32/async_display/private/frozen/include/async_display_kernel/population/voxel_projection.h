#pragma once
namespace async_display_kernel { namespace population {
// For positive depth and ceiling > 0, max(0,horizon + n/depth) < ceiling
// iff n < limit*depth (limit > 0), otherwise n <= (limit-1)*depth.
// C++ signed division truncates toward zero. All callers bound n and depth.
inline bool voxelVisible(int numerator, int depth, int limit) {
  return limit > 0 ? numerator < limit * depth
                   : numerator <= (limit - 1) * depth;
}
// Once the remaining skyline is at/below the horizon, the highest map
// cell gives a conservative last possible visible depth. With signed
// truncation, visibility requires (max_height-eye)*focal >= (1-limit)*z.
// Tighten only after accepting a span; never skip a potentially visible cell.
constexpr int voxelLastDepth(int depth, int limit, int height_budget) {
  if (limit > 0) return depth;
  const int slope = 1 - limit;
  return height_budget >= slope * depth ? depth :
         height_budget > 0 ? height_budget / slope : 0;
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
// reciprocal=floor(65536/depth), 2<=depth<=168 and |n|<65536.
// Its estimate cannot exceed trunc(|n|/depth) and is at most one below it.
// Therefore one conditional increment replaces both correction loops.
constexpr int voxelDivideByDepth(int n, unsigned depth, unsigned reciprocal) {
  const unsigned magnitude=unsigned(n < 0 ? -n : n);
  unsigned q=(magnitude*reciprocal)>>16;
  q += (q+1u)*depth<=magnitude ? 1u : 0u;
  return n < 0 ? -int(q) : int(q);
}
inline int voxelFog(int color, int target, int amount) {
  return color + (target - color) * amount / 256;
}
}} // namespace async_display_kernel::population
