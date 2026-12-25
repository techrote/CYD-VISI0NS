#pragma once
#include "visions/scene.h"
namespace visions { namespace population {
// Valid for 0 <= lo <= hi <= 32. Avoid shifting by 32.
constexpr uint32_t volumeLowMask(unsigned n) { return n==32 ? UINT32_MAX : (uint32_t(1)<<n)-1u; }
constexpr uint32_t volumeBand(unsigned lo,unsigned hi) { return volumeLowMask(hi)&~volumeLowMask(lo); }
// n must be nonzero. Portable fallback also supports MSVC native qualification.
inline unsigned volumeFirstBit(uint32_t n) {
#if defined(__GNUC__) || defined(__clang__)
  return unsigned(__builtin_ctz(n));
#else
  unsigned bit=0;
  if(!(n&0xffffu)){n>>=16;bit+=16;}
  if(!(n&0xffu)){n>>=8;bit+=8;}
  if(!(n&0xfu)){n>>=4;bit+=4;}
  if(!(n&3u)){n>>=2;bit+=2;}
  return bit+((n&1u)==0);
#endif
}
inline unsigned volumeRunEnd(uint32_t n,unsigned lo) {
  const uint32_t gaps=~n & ~volumeLowMask(lo);
  return gaps?volumeFirstBit(gaps):32u;
}
#if !defined(ARDUINO)
struct VolumeAudit { int x_q8,y_q8,eye; unsigned column; uint32_t occupied,frame; };
bool inspectVolume(const Scene&,VolumeAudit&);
bool volumeCoverageOracle();
#endif
}}
