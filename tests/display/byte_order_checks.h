#pragma once
#include "visions/display/byte_order.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <memory>

namespace visions::display::test {
inline uint16_t swapInput(size_t index) { return static_cast<uint16_t>(index * 317 + 911); }
inline void requireSwap(bool condition, const char* check, size_t count, size_t offset, size_t index) {
  if (condition) return;
  std::fprintf(stderr,"FAIL RGB565 %s: count=%zu offset=%zu index=%zu\n",check,count,offset,index);
  std::abort();
}
// Shared by the benchmark and the existing hosted adapter test. Large native
// oracle storage lives on the heap instead of adding 128 KiB to a test stack.
inline void qualifyByteOrder() {
  using Swap = void (*)(uint16_t*,size_t);
  struct alignas(4) Storage { std::array<uint16_t,65536+10> words; };
  auto memory=std::make_unique<Storage>();
  auto& storage=memory->words;
  constexpr uint16_t Guard=0xb47d;
  for (Swap swap : {swapRgb565Scalar,swapRgb565Pairs}) {
    swap(nullptr,0);
    for (size_t count : {0u,1u,2u,3u,17u,31u,320u,589u,1280u,2560u,5120u,65535u,65536u})
      for (size_t offset : {0u,1u}) {
        storage.fill(Guard);
        uint16_t* pixels=storage.data()+4+offset;
        for (size_t i=0;i<count;++i) pixels[i]=swapInput(i);
        swap(pixels,count);
        for (size_t i=0;i<count;++i) {
          const uint16_t value=swapInput(i);
          requireSwap(pixels[i]==static_cast<uint16_t>((value%256)*256+value/256),"oracle",count,offset,i);
        }
        for (size_t i=0;i<4+offset;++i) requireSwap(storage[i]==Guard,"prefix guard",count,offset,i);
        for (size_t i=4+offset+count;i<storage.size();++i) requireSwap(storage[i]==Guard,"suffix guard",count,offset,i);
        swap(pixels,count);
        for (size_t i=0;i<count;++i) requireSwap(pixels[i]==swapInput(i),"involution",count,offset,i);
      }
  }
}
} // namespace visions::display::test
