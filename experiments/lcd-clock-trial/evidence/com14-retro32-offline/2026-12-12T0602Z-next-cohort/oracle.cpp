#include <vector>
#include <array>
#include <thread>
#include <cstdio>
#include <cstdint>
#include <algorithm>
#include "retro_showcase_dispatch.h"
constexpr int W=320,H=240;
uint32_t fnv(const std::vector<uint16_t>& p){uint32_t h=2166136261u;for(auto x:p){h=(h^(x&255u))*16777619u;h=(h^(x>>8))*16777619u;}return h;}
int main(){
 std::puts("id,tick,fnv32");
 for(unsigned scene:{110u,112u,113u,115u})
 for(uint32_t t:{0u,17u,127u,1023u,65535u,65536u,0xfffffff0u,0xffffffffu}){
  std::vector<uint16_t>a(W*H),b(W*H),c(W*H);
  for(int y=0;y<H;y+=4)vl::renderRetroShowcase(a.data()+y*W,0,y,W,4,t,scene);
  for(int y=0;y<H;y+=16)vl::renderRetroShowcase(b.data()+y*W,0,y,W,16,t,scene);
  std::thread worker([&]{for(int y=8;y<H;y+=16)vl::renderRetroShowcase(c.data()+y*W,0,y,W,8,t,scene);});
  for(int y=0;y<H;y+=16)vl::renderRetroShowcase(c.data()+y*W,0,y,W,8,t,scene);
  worker.join();
  if(a!=b||a!=c)return 1;
  c[399]^=1;if(a==c)return 2;
  const uint32_t h=fnv(a);
  if((scene==110&&t==17&&h!=0x53a5f76f)||(scene==112&&t==17&&h!=0xec1b24bf))return 3;
  std::printf("%u,%u,%08x\n", scene, t, h);
 }
}

