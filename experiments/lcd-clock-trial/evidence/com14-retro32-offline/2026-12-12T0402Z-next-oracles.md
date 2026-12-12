# COM14 Retro32 · next physical cohort oracles and wrap cases

04:02 UTC software helper; no hardware access. Exact worker `e17f005369fea167f882cbb3eb4d90b88bc69881`; catalog source directory compared unchanged. [Physical #108](https://github.com/techrote/CYD-VISI0NS/blob/9f5d70cb87d1372b1c95000308cc8cb24f6119ad/experiments/lcd-clock-trial/evidence/com14-retro32-worker-20261212/2026-12-12T0347Z-bitplane-loom.md) verified and removed from the queue. Historical full 001 benchmark (target 32, stream/16/PIPE1, p95 descending then ID ascending) still selects **#109 Cobalt Stair Raster**, then #110 Acid Honeycomb, #112 Aqua Interference (all 30,774 µs historical p95). Exclude #17, #104, #105, #108, #133, #135. Do not switch to the narrower repeat report.

| FX | Expected frame 17 FNV-32 |
|---|---|
| #108 (physical positive control) | `9efcf09c` |
| #109 | `a618a3c0` |
| #110 | `53a5f76f` |
| #112 | `ec1b24bf` |

32 frames across these four exact kernels, including 65,535→65,536 and the end of uint32 time. Byte-equivalent native RGB565 for 4-row oracle, 16-row serial and concurrent 8+8 split: **4,915,200 word equality checks**, 32 deliberate one-pixel perturbations detected. Host threads check pixels, not ESP32 worker scheduling; not optical, touch, clock or physical performance data. Next physical :47 cohort should use existing CORE0 40→80→40 pipeline and current boot qualification, verify the new oracle alongside the on-firmware oracle, keep an anomaly separate from promotion, and restore 40 MHz/standard demo. No new flash or probe.

Reproduce at exact checkout with GCC 14.2.0:
```sh
d=experiments/physical-envelope-001
g++ -O2 -std=c++17 -pthread -DVLAB_RETRO_CATALOG -I"$d/src" -Iinclude oracle.cpp "$d/src"/retro{18_pack,24_fields,24_masks,26_pack,30_pack,32_pack,_showcase_dispatch}.cpp -o oracle
./oracle
```

<details><summary>Oracle source and measured hashes</summary>

```cpp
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
 for(unsigned scene:{108u,109u,110u,112u})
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
  if(scene==108&&t==17&&h!=0x9efcf09c)return 3;
  std::printf("%u,%u,%08x\n", scene, t, h);
 }
}

```

```csv
id,tick,fnv32
108,0,6535c872
108,17,9efcf09c
108,127,c873e4d5
108,1023,e1356129
108,65535,e1356129
108,65536,6535c872
108,4294967280,003ea17e
108,4294967295,e1356129
109,0,50c6ba19
109,17,a618a3c0
109,127,cd0df1e8
109,1023,7ee00804
109,65535,7ee00804
109,65536,50c6ba19
109,4294967280,0a0c6b6d
109,4294967295,7ee00804
110,0,69365982
110,17,53a5f76f
110,127,8683a7a6
110,1023,2e682fd0
110,65535,2e682fd0
110,65536,69365982
110,4294967280,2ef0508b
110,4294967295,2e682fd0
112,0,9e2a5fd7
112,17,ec1b24bf
112,127,5cddc1e2
112,1023,701636fd
112,65535,701636fd
112,65536,9e2a5fd7
112,4294967280,cd151db3
112,4294967295,701636fd

```

</details>
