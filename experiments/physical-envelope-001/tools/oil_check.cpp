#include "../src/oil_kernels.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

static uint16_t op(uint16_t p,unsigned n){
 unsigned r=(p>>11)&31U,g=(p>>5)&63U,b=p&31U;
 auto pack=[](unsigned R,unsigned G,unsigned B){return (uint16_t)(((R&31U)<<11)|((G&63U)<<5)|(B&31U));};
 switch(n){case 0:return pack(std::min(r+2U,31U),std::min(g+10U,63U),std::min(b+5U,31U));
 case 1:return pack(b,std::min(r*2U,63U),g>>1); case 2:return (uint16_t)(p^0x8010U);
 default:return pack((r*3U)>>2,(g*3U)>>2,(b*3U)>>2);}
}
static bool bit(const uint8_t* p,size_t i){return (p[i>>3]&(1U<<(i&7U)))!=0;}
static uint32_t fnv(const uint16_t* p,size_t n){uint32_t h=2166136261U;for(size_t i=0;i<n;++i){h=(h^(p[i]&255U))*16777619U;h=(h^(p[i]>>8))*16777619U;}return h;}
static void ppm(const std::string& path,const std::vector<uint16_t>& v){
 std::ofstream o(path,std::ios::binary);o<<"P6\n320 240\n255\n";
 for(uint16_t p:v){unsigned r=(p>>11)&31U,g=(p>>5)&63U,b=p&31U;char q[3]={(char)((r*255U+15U)/31U),(char)((g*255U+31U)/63U),(char)((b*255U+15U)/31U)};o.write(q,3);}
}
int main(int argc,char**argv){
 constexpr size_t N=(size_t)vl::kOilWidth*vl::kOilHeight;
 std::vector<uint16_t> full(N),tiled(N),base(N);
 std::vector<uint8_t> mem[4];uint8_t*w[4]={};const uint8_t*r[4]={};
 for(int i=0;i<4;++i){mem[i].resize(vl::kOilPlaneBytes);w[i]=mem[i].data();r[i]=w[i];}
 for(int layers: {1,2,4}){
  vl::fillOilPlanes(w,layers,17);vl::renderOilBase(base.data(),0,0,320,240,17);
  full=base;vl::applyOilPlanes(full.data(),r,0,N,layers);
  for(int y=0;y<240;y+=8){vl::renderOilBase(tiled.data()+(size_t)y*320,0,y,320,8,17);vl::applyOilPlanes(tiled.data()+(size_t)y*320,r,(size_t)y*320,8U*320,layers);}
  if(full!=tiled){std::fprintf(stderr,"FAIL,tiled,layers=%d\n",layers);return 1;}
  std::vector<uint16_t> oracle=base;for(size_t i=0;i<N;++i)for(int l=0;l<layers;++l)if(bit(r[l],i))oracle[i]=op(oracle[i],(unsigned)l);
  if(full!=oracle){std::fprintf(stderr,"FAIL,oracle,layers=%d\n",layers);return 2;}
  std::vector<uint8_t> zero[4];const uint8_t*z[4]={};for(int i=0;i<layers;++i){zero[i].assign(vl::kOilPlaneBytes,0);z[i]=zero[i].data();}
  std::vector<uint16_t> unchanged=base;vl::applyOilPlanes(unchanged.data(),z,0,N,layers);if(unchanged!=base)return 3;
  size_t set=0;for(int l=0;l<layers;++l)for(uint8_t b:mem[l])set+=(size_t)__builtin_popcount((unsigned)b);
  std::printf("PASS,oilslick,layers=%d,set_bits=%zu,hash=%08x,tiled=exact,oracle=exact,zero=noop\n",layers,set,fnv(full.data(),N));
  if(argc==3&&std::string(argv[1])=="--preview"){ppm(std::string(argv[2])+"-"+std::to_string(layers)+".ppm",full);std::ofstream raw(std::string(argv[2])+"-"+std::to_string(layers)+".rgb565le",std::ios::binary);raw.write((char*)full.data(),N*2);}
 }
 uint16_t sentinel=0x1234;const uint8_t*none[4]={};vl::applyOilPlanes(&sentinel,none,N,1,4);if(sentinel!=0x1234)return 4;
 std::puts("PASS,all-oil-checks");return 0;
}
