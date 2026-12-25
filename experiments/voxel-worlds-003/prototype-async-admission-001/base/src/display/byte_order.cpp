#include "visions/display/byte_order.h"
#include <cstring>

namespace visions::display {
void swapRgb565Scalar(uint16_t* pixels,size_t count) {
  for(size_t i=0;i<count;++i)pixels[i]=static_cast<uint16_t>((pixels[i]<<8)|(pixels[i]>>8));
}
void swapRgb565Pairs(uint16_t* pixels,size_t count) {
  if(!count)return;
  if(reinterpret_cast<uintptr_t>(pixels)&3u){swapRgb565Scalar(pixels,count);return;}
  auto* aligned=pixels;
#if defined(__GNUC__) || defined(__clang__)
  aligned=static_cast<uint16_t*>(__builtin_assume_aligned(pixels,4));
#endif
  for(size_t i=0;i<count/2;++i) {
    uint32_t pair;std::memcpy(&pair,aligned+2*i,sizeof(pair));
    pair=((pair<<8)&0xff00ff00u)|((pair>>8)&0x00ff00ffu);
    std::memcpy(aligned+2*i,&pair,sizeof(pair));
  }
  if(count&1u)aligned[count-1]=static_cast<uint16_t>((aligned[count-1]<<8)|(aligned[count-1]>>8));
}
} // namespace visions::display
