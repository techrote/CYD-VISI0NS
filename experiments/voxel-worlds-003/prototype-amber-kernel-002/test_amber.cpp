#include "include/amber002.h"
#include "frozen/stormglass_v2m.h"
#include "visions/app.h"
#include "visions/population/signed_quotient_stepper.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>
using namespace visions;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);std::abort();}}while(0)
using Timer=std::chrono::steady_clock;
long long ns(Timer::time_point s){return std::chrono::duration_cast<std::chrono::nanoseconds>(Timer::now()-s).count();}
struct Instance {
  std::unique_ptr<Scene> scene;
  std::vector<uint8_t> memory;
  Instance(int variant,uint32_t seed,unsigned preset) : scene(variant<0?population::makeStormglassV2m():population::makeAmber002(unsigned(variant))),memory(scene->info().state_bytes) {
    Arena a(memory.data(),memory.size()); CHECK(scene->init(a,seed,preset)); CHECK(a.used()==memory.size());
  }
};
void quotientOracle(){
  unsigned cases=0;
  for(unsigned depth=4;depth<=168;depth+=4)for(int bottom=-144;bottom<=207;++bottom){
    int q=bottom*int(depth)/224,r=bottom*int(depth)-q*224;
    population::detail::SignedQuotientStepper original(bottom,depth,224);
    for(int d=bottom;d>=-144;--d){
      CHECK(q==d*int(depth)/224);CHECK(100-original.atEye(100)==q);++cases;
      r-=int(depth);if(r<0&&(q>0||r<=-224)){r+=224;--q;}
      original.descend();
    }
  }
  std::printf("specialized signed stepper exact quotient cases=%u PASS\n",cases);
}
int main(){
  quotientOracle();
  const uint32_t seeds[3]={0u,0x414d4252u,0x11223344u};
  unsigned full=0,states=0;long long updates[4]{},renders[4]{};
  for(unsigned preset=0;preset<3;++preset)for(uint32_t seed:seeds){
    Instance baseline(-1,seed,preset),sky(0,seed,preset),fast(1,seed,preset),lut(2,seed,preset);
    Instance* scenes[4]={&baseline,&sky,&fast,&lut};
    CHECK(sky.memory.size()==101376u&&fast.memory.size()==101376u&&lut.memory.size()==110112u);
    Palette palette{};makePalette(1,palette);
    std::array<std::vector<uint16_t>,4> image;for(auto& pixels:image)pixels.resize(76800);
    for(unsigned frame=0;frame<=640;++frame){
      const int horizons[4]={-1,32,144,80};
      const float paces[3]={0,.5f,1},eyes[3]={0,1,.5f};
      FrameContext f{};f.frame=frame;f.params={paces[(frame/31)%3],eyes[(frame/47)%3]};f.horizon_row=int16_t(horizons[(frame/61)%4]);
      if(frame){for(unsigned mode=0;mode<4;++mode){auto start=Timer::now();scenes[mode]->scene->update(f);updates[mode]+=ns(start);}}
      if(frame%61==0){for(auto* instance:scenes)instance->scene->setHorizonRow(f.horizon_row,f.params);}
      const auto state=baseline.scene->stateHash();
      for(unsigned mode=1;mode<4;++mode){CHECK(scenes[mode]->scene->stateHash()==state);++states;}
      if(frame%8==0||frame==639){
        makePalette((frame/8)%8,palette);RenderContext rc{palette,f.params,f.horizon_row};
        for(unsigned mode=0;mode<4;++mode){
          auto start=Timer::now();
          for(int y=0;y<240;++y){int x=0;while(x<320){int n=std::min(320-x,1+int((unsigned(y)*37u+unsigned(x)*13u+frame)%53u));scenes[mode]->scene->renderSpan(x,y,n,image[mode].data()+y*320+x,rc);x+=n;}}
          renders[mode]+=ns(start);
        }
        for(unsigned mode=1;mode<4;++mode)CHECK(image[mode]==image[0]);
        ++full;
        if(frame==640){
          population::AmberCost c{};CHECK(population::readAmber002Cost(fast.scene.get(),c));
          std::printf("preset=%u seed=%08x route=%u state=%llu rgb565=%llu full_exact=PASS sky_pixels=%u sky_divides=%u->240 sky_sine_calls=%u->1 shaded_pixels=%u clamps=%u->%u spans=%u\n",preset,seed,frame,(unsigned long long)state,(unsigned long long)hashBytes(image[0].data(),153600),c.sky_pixels,c.sky_pixels,c.sky_pixels,c.shaded_pixels,c.shaded_pixels,c.row_clamps,c.span_count);
        }
      }
    }
  }
  for(unsigned mode=0;mode<3;++mode){std::unique_ptr<Scene>s(population::makeAmber002(mode));std::vector<uint8_t> shortArena(s->info().state_bytes-1);Arena a(shortArena.data(),shortArena.size());CHECK(!s->init(a,0,0));}
  for(unsigned preset=0;preset<3;++preset){
    Instance base(-1,0,preset),sky(0,0,preset),fast(1,0,preset),lut(2,0,preset);
    Instance* scenes[4]={&base,&sky,&fast,&lut};FrameContext f{};f.params={.5f,.5f};
    for(unsigned i=0;i<64;++i){f.frame=i;for(auto* s:scenes)s->scene->update(f);}
    Palette palette{};makePalette(1,palette);RenderContext rc{palette,f.params,-1};
    std::vector<uint16_t> expected(76800),actual(76800);
    for(unsigned mode=0;mode<4;++mode){
      for(int y=0;y<240;++y)scenes[mode]->scene->renderSpan(0,y,320,actual.data()+y*320,rc);
      if(mode==0)expected=actual;else CHECK(actual==expected);
      CHECK(scenes[mode]->scene->stateHash()==base.scene->stateHash());
    }
    population::AmberCost c{};CHECK(population::readAmber002Cost(fast.scene.get(),c));
    std::printf("DEFAULT64 preset=%u auto params=.5,.5 sky_pixels=%u sky_divides=%u->240 sky_sines=%u->1 shaded=%u clamps=%u->%u spans=%u full_exact=PASS\n",preset,c.sky_pixels,c.sky_pixels,c.sky_pixels,c.shaded_pixels,c.shaded_pixels,c.row_clamps,c.span_count);
    ++full;
  }
  for(unsigned mode=0;mode<4;++mode)std::printf("HOST_ONLY mode=%u cumulative_update_ns=%lld cumulative_raster_ns=%lld\n",mode,updates[mode],renders[mode]);
  std::printf("PASS: %u complete native tiled RGB565 frames x3 candidates; %u per-update state comparisons; three presets/seeds, eight palettes, pace/eye endpoints, horizons auto/32/144/80, route640; short arenas refused. hardware NOT-RUN\n",full,states);
}
