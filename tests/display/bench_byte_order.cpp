// The same portable kernels are callable by the native lab, target display
// adapter and target computational benchmark. Scalar remains the sink baseline.
#include "visions/display/byte_order.h"
#include "byte_order_checks.h"
#include <cstring>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>

namespace {
using visions::display::swapRgb565Scalar;
using visions::display::swapRgb565Pairs;
using Swap=void(*)(uint16_t*,size_t);
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL byte-order experiment line %d: %s\n",__LINE__,#x);std::abort();}}while(0)
uint16_t original(size_t index){return visions::display::test::swapInput(index);}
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
      const Swap swap=kernel?swapRgb565Pairs:swapRgb565Scalar;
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
  visions::display::test::qualifyByteOrder();
  if(argc==2)std::puts("PASS exact RGB565 swap alternatives: all 65536 code values, odd tails, guards, null/empty and aligned/halfword-aligned buffers");
  else benchmark();
}
