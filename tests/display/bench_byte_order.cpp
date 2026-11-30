// Independent retained experiment. The default display adapters continue to
// use the qualified scalar conversion; this file compares an exact alternative.
#include <cstddef>
#include <cstdint>
#include <cstring>
#if defined(_MSC_VER)
#define VISIONS_NOINLINE __declspec(noinline)
#else
#define VISIONS_NOINLINE __attribute__((noinline))
#endif

extern "C" VISIONS_NOINLINE void visions_swap_scalar16(uint16_t* pixels,size_t count) {
  for(size_t i=0;i<count;++i)pixels[i]=static_cast<uint16_t>((pixels[i]<<8)|(pixels[i]>>8));
}
extern "C" VISIONS_NOINLINE void visions_swap_packed32(uint16_t* pixels,size_t count) {
  if(!count)return;
  if(reinterpret_cast<uintptr_t>(pixels)&3u){visions_swap_scalar16(pixels,count);return;}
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

#if !defined(VISIONS_BYTE_ORDER_COMPILE_ONLY)
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>

namespace {
using Swap=void(*)(uint16_t*,size_t);
constexpr uint16_t Guard=0xb47d;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL byte-order experiment line %d: %s\n",__LINE__,#x);std::abort();}}while(0)
uint16_t original(size_t index){return static_cast<uint16_t>(index*317+911);}
void qualify() {
  alignas(4)std::array<uint16_t,65536+10> storage{};
  for(Swap swap:{visions_swap_scalar16,visions_swap_packed32}) {
    swap(nullptr,0);
    for(size_t count:{0u,1u,2u,3u,17u,31u,320u,589u,1280u,2560u,5120u,65535u,65536u})
      for(size_t offset:{0u,1u}) {
        storage.fill(Guard);uint16_t* pixels=storage.data()+4+offset;
        for(size_t i=0;i<count;++i)pixels[i]=original(i);
        swap(pixels,count);
        for(size_t i=0;i<count;++i) {
          const uint16_t value=original(i);
          CHECK(pixels[i]==static_cast<uint16_t>((value%256)*256+value/256));
        }
        for(size_t i=0;i<4+offset;++i)CHECK(storage[i]==Guard);
        for(size_t i=4+offset+count;i<storage.size();++i)CHECK(storage[i]==Guard);
        swap(pixels,count);
        for(size_t i=0;i<count;++i)CHECK(pixels[i]==original(i));
      }
  }
}
uint64_t nowNs(){return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
  std::chrono::steady_clock::now().time_since_epoch()).count());}
uint64_t digest(const uint16_t* p,size_t count){
  uint64_t h=14695981039346656037ull;
  for(size_t i=0;i<count;++i){h^=p[i];h*=1099511628211ull;}return h;
}
void benchmark() {
  constexpr unsigned Iterations=2048,Batches=7;
  alignas(4)std::array<uint16_t,5122> storage{};
  std::puts("evidence,pixels,alignment_offset_bytes,kernel,iterations_per_batch,batches,mean_min_ns,mean_median_ns,mean_max_ns,final_hash");
  for(size_t count:{320u,589u,1280u,2560u,5120u})for(size_t offset:{0u,1u})
    for(unsigned kernel=0;kernel<2;++kernel) {
      const Swap swap=kernel?visions_swap_packed32:visions_swap_scalar16;
      uint16_t* pixels=storage.data()+offset;
      for(size_t i=0;i<count;++i)pixels[i]=original(i);
      for(unsigned warm=0;warm<64;++warm)swap(pixels,count);
      std::array<uint64_t,Batches> means{};
      for(unsigned batch=0;batch<Batches;++batch) {
        const uint64_t began=nowNs();
        for(unsigned n=0;n<Iterations;++n)swap(pixels,count);
        means[batch]=(nowNs()-began)/Iterations;
      }
      for(size_t i=0;i<count;++i)CHECK(pixels[i]==original(i));
      std::sort(means.begin(),means.end());
      std::printf("host-byte-swap-only,%zu,%zu,%s,%u,%u,%llu,%llu,%llu,%016llx\n",
        count,offset*sizeof(uint16_t),kernel?"packed32-memcpy":"scalar16",Iterations,Batches,
        static_cast<unsigned long long>(means.front()),static_cast<unsigned long long>(means[Batches/2]),
        static_cast<unsigned long long>(means.back()),static_cast<unsigned long long>(digest(pixels,count)));
    }
}
}
int main(int argc,char** argv) {
  if(argc>2||(argc==2&&std::strcmp(argv[1],"--check")))return 64;
  qualify();
  if(argc==2)std::puts("PASS exact RGB565 swap alternatives: all 65536 code values, odd tails, guards, null/empty and aligned/halfword-aligned buffers");
  else benchmark();
}
#endif
