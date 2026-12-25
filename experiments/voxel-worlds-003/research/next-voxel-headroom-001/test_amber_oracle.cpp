// Independent exact-output oracle; no host timing is treated as target evidence.
#include "amber003.h"
#include "visions/app.h"
#include "visions/display/native_rows.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>
using namespace visions;
using namespace visions::population;
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"FAIL Amber oracle line%d: %s\n",__LINE__,#x);std::abort();}}while(0)
class Irregular final:public ComputeExecutor {
 public:
  unsigned calls=0;bool active=false;
  void forRows(unsigned n,Function f,void* context)override {
    CHECK(!active&&n==320&&f&&context);active=true;++calls;
    // Deliberately not column order; every bounded column still occurs once.
    f(context,160,320);f(context,3,159);f(context,0,3);f(context,159,160);active=false;
  }
};
class Worker final:public ComputeExecutor {
 public:
  display::NativeRows rows;unsigned calls=0;
  void forRows(unsigned n,Function f,void* context)override{++calls;rows.forRows(n,f,context);}
};
unsigned full_images=0,states=0;
void equal(const Scene& a,const Scene& b,const RenderContext& context) {
  const auto before=a.stateHash();CHECK(before==b.stateHash());
  std::array<uint16_t,kWidth+2> x{},y{};x.front()=y.front()=0xbeef;x.back()=y.back()=0xcafe;
  for(int row=0;row<kHeight;++row){
    a.renderSpan(0,row,kWidth,x.data()+1,context);b.renderSpan(0,row,kWidth,y.data()+1,context);
    CHECK(x==y&&x.front()==0xbeef&&x.back()==0xcafe);
    // Spot-check partial spans against the just-rendered full native row.
    for(int at:{0,3,159,319}){
      uint16_t p=0;a.renderSpan(at,row,1,&p,context);CHECK(p==x[size_t(at+1)]);
      b.renderSpan(at,row,1,&p,context);CHECK(p==y[size_t(at+1)]);
    }
  }
  CHECK(a.stateHash()==before&&b.stateHash()==before);++full_images;
}
void guard(const std::vector<uint8_t>& a){for(unsigned i=0;i<32;++i)CHECK(a[i]==0xa7&&a[a.size()-1-i]==0xa7);}
int main() {
  Worker warm,cold;CHECK(warm.rows.begin());Irregular irregular;
  CHECK(makeAmber003(3)==nullptr);unsigned cases=0;
  for(unsigned variant=0;variant<3;++variant)for(unsigned mode=0;mode<4;++mode)
    for(unsigned preset=0;preset<3;++preset)for(uint32_t seed:{0u,0x414d4252u,0xfedcba98u}){
      std::vector<uint8_t> ma(101376+64,0xa7),mb(ma.size(),0xa7);
      Arena aa(ma.data()+32,101376),ab(mb.data()+32,101376);
      std::unique_ptr<Scene> a(makeAmber003Reference()),b(makeAmber003(variant));
      CHECK(a&&b&&a->init(aa,seed,preset)&&b->init(ab,seed,preset));
      CHECK(aa.used()==101376&&ab.used()==101376&&b->info().state_bytes==101376);
      CHECK(b->info().default_seed==a->info().default_seed&&b->supportsParallelUpdate()==(variant==2));
      Amber003Resources resources;CHECK(readAmber003Resources(b.get(),resources));
      CHECK(resources.arena_bytes==101376&&resources.sky_cache_bytes==240&&resources.object_bytes<4096);
      CHECK(resources.worker_capable==(variant==2)&&resources.observational_counts_disabled);
      ComputeExecutor* executor=mode==0?nullptr:mode==1?static_cast<ComputeExecutor*>(&irregular):
        mode==2?static_cast<ComputeExecutor*>(&warm):static_cast<ComputeExecutor*>(&cold);
      Parameters parameters{};Palette palette;makePalette(1,palette);
      equal(*a,*b,{palette,parameters,-1});const auto initial=b->stateHash();
      b->updateBatch(nullptr,0);CHECK(b->stateHash()==initial);uint32_t frame=0;
      for(unsigned group=0;group<64;++group){
        const int16_t horizons[]={-1,32,80,144};
        if(group%9==0){
          const auto before=irregular.calls+warm.calls+cold.calls;
          a->setHorizonRow(horizons[group%4],parameters);b->setHorizonRow(horizons[group%4],parameters);
          CHECK(irregular.calls+warm.calls+cold.calls==before);
          equal(*a,*b,{palette,parameters,horizons[group%4]});
        }
        const unsigned count=1+group%4;std::array<FrameContext,4> f{};
        const float pace[]={0.f,.5f,1.f},eye[]={0.f,.5f,1.f,.25f};
        for(unsigned i=0;i<count;++i){
          f[i]={frame,uint32_t(uint64_t(frame)*1000/60),1.f/60.f,
            {pace[(group+i)%3],eye[(group+2*i)%4]},horizons[(group+i)%4],executor};++frame;
        }
        const auto calls=irregular.calls+warm.calls+cold.calls;
        for(unsigned i=0;i<count;++i)a->update(f[i]);b->updateBatch(f.data(),count);
        CHECK(irregular.calls+warm.calls+cold.calls-calls==(variant==2&&mode?1u:0u));
        CHECK(a->stateHash()==b->stateHash());++states;parameters=f[count-1].params;
        if(group%8==0)for(unsigned offset:{0u,3u}){
          makePalette((group/8+offset)%8,palette);equal(*a,*b,{palette,parameters,f[count-1].horizon_row});
        }
        guard(ma);guard(mb);
      }
      CHECK(frame==160);++cases;
    }
  for(unsigned variant=0;variant<3;++variant){
    std::vector<uint8_t> memory(101376+64,0xa7);Arena small(memory.data()+32,101375);
    std::unique_ptr<Scene> scene(makeAmber003(variant));CHECK(!scene->init(small,0,0));guard(memory);
  }
  std::printf("PASS Amber003 cases=%u state-groups=%u full-native-RGB565=%u; 3variants/4executors/3presets/3seeds; irregular/realthread/unavailable fallback; mixed1..4contexts; live horizons/palettes; guarded/short arenas; host correctness only, hardware NOT-RUN\n",cases,states,full_images);
}
