#include "../src/oil_kernels.h"
#include "../src/mask_kernels.h"
#include <cstdint>
#include <cstdio>
#include <vector>
int main(){
 constexpr size_t N=320U*240U;
 std::vector<uint16_t> base(N), out(N);
 std::vector<uint8_t> mem[4]; uint8_t* w[4]={}; const uint8_t* r[4]={};
 for(int i=0;i<4;++i){mem[i].resize(vl::kMaskFrameBytes);w[i]=mem[i].data();r[i]=w[i];}
 vl::renderOilBase(base.data(),0,0,320,240,17);
 vl::fillOilPlanes(w,4,17);
 out=base; vl::applyOilPlanes(out.data(),r,0,N,4);
 size_t lit=0,changed=0; uint32_t hash=2166136261U;
 for(int l=0;l<4;++l)for(uint8_t b:mem[l]){lit+=__builtin_popcount((unsigned)b);hash=(hash^b)*16777619U;}
 for(size_t i=0;i<N;++i){changed+=(out[i]!=base[i]);hash=(hash^(out[i]&255U))*16777619U;hash=(hash^(out[i]>>8))*16777619U;}
 if(lit==0||changed==0||changed>=N){std::fprintf(stderr,"FAIL,lit=%zu,changed=%zu\n",lit,changed);return 1;}
 std::printf("PASS,oilslick,frame=17,planes=4,mask_bytes=%zu,set_bits=%zu,changed_pixels=%zu,hash=%08x\n",4U*vl::kMaskFrameBytes,lit,changed,hash);
 return 0;
}
