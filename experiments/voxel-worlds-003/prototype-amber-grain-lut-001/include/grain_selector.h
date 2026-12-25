#pragma once
#include <cstdint>

namespace visions::grain {
// Unsigned modulo arithmetic also defines negative q residues safely.
constexpr unsigned directIndex(int a, int b, int q) {
  return unsigned(((uint32_t(a)-uint32_t(q))&15u)<2u) |
         (unsigned(((uint32_t(b)-uint32_t(q))&31u)<3u)<<1);
}
constexpr uint32_t rotateRight(uint32_t value, unsigned count) {
  count &= 31u;
  return count ? (value>>count)|(value<<(32u-count)) : value;
}
struct Masks {
  uint32_t dark,lit;
  unsigned index(int q) const {
    const unsigned phase=(0u-uint32_t(q))&31u;
    return unsigned((dark>>phase)&1u) | (unsigned((lit>>phase)&1u)<<1);
  }
};
constexpr Masks makeMasks(int a,int b) {
  return {rotateRight(0x00030003u,uint32_t(a)),rotateRight(0x00000007u,uint32_t(b))};
}
inline void makeColors(uint8_t (&colors)[32],const uint8_t (&shade)[4],int a,int b) {
  for(unsigned q=0;q<32;++q)colors[q]=shade[directIndex(a,b,int(q))];
}
constexpr unsigned threshold(unsigned mode) {
  return mode==1?16u:mode==2?32u:mode==3?64u:0u;
}
} // namespace visions::grain
