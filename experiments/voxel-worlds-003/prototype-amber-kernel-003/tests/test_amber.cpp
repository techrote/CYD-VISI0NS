#include "amber003.h"
#include "visions/app.h"
#include "visions/population/signed_quotient_stepper.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
using namespace visions;
using namespace visions::population;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL amber003 line %d: %s\n",__LINE__,#x);std::abort();}}while(0)

// One persistent worker plus caller, matching the synchronous executor contract.
// Skewed splits stress callback ownership; no thread is created per frame.
class TwoLane final:public ComputeExecutor {
 public:
  TwoLane(){worker_=std::thread([this]{work();});}
  ~TwoLane(){ {std::lock_guard<std::mutex> lock(mutex_);stopping_=true;}ready_.notify_one();worker_.join(); }
  void forRows(unsigned rows,Function fn,void* context) override {
    CHECK(rows>0);unsigned mid=rows/2;
    if(rows==320){const unsigned splits[]={1,160,319,129};mid=splits[calls%4];}
    {
      std::lock_guard<std::mutex> lock(mutex_);CHECK(!pending_);fn_=fn;context_=context;begin_=mid;end_=rows;done_=false;pending_=true;
    }
    ready_.notify_one();fn(context,0,mid);
    std::unique_lock<std::mutex> lock(mutex_);finished_.wait(lock,[this]{return done_;});++calls;
  }
  uint64_t calls=0;
 private:
  void work(){for(;;){Function fn;void* context;unsigned begin,end;
      {std::unique_lock<std::mutex> lock(mutex_);ready_.wait(lock,[this]{return pending_||stopping_;});if(stopping_)return;
        fn=fn_;context=context_;begin=begin_;end=end_;pending_=false;}
      fn(context,begin,end);
      {std::lock_guard<std::mutex> lock(mutex_);done_=true;}finished_.notify_one();
    }}
  std::mutex mutex_;std::condition_variable ready_,finished_;std::thread worker_;
  bool pending_=false,done_=false,stopping_=false;Function fn_=nullptr;void* context_=nullptr;unsigned begin_=0,end_=0;
};
struct Instance {
  std::unique_ptr<Scene> scene;
  std::vector<uint8_t> memory;
  Instance(int variant,uint32_t seed,unsigned preset):scene(variant<0?makeAmber003Reference():makeAmber003(unsigned(variant))),memory(101376+64,0xa5){
    CHECK(scene&&scene->info().state_bytes==101376&&scene->info().default_seed==0x414d4252u);
    Arena arena(memory.data()+32,101376);CHECK(scene->init(arena,seed,preset)&&arena.used()==101376);guard();
  }
  void guard()const{CHECK(std::all_of(memory.begin(),memory.begin()+32,[](uint8_t v){return v==0xa5;}));
    CHECK(std::all_of(memory.end()-32,memory.end(),[](uint8_t v){return v==0xa5;}));}
};
std::vector<uint16_t> render(const Scene& scene,const RenderContext& rc,unsigned phase,TwoLane* executor=nullptr){
  std::vector<uint16_t> image(76800);const auto before=scene.stateHash();
  struct Work {const Scene* scene;const RenderContext* rc;uint16_t* dst;unsigned phase;} work{&scene,&rc,image.data(),phase};
  auto rows=[](void* opaque,unsigned begin,unsigned end){auto& w=*static_cast<Work*>(opaque);
    for(unsigned y=begin;y<end;++y){int x=0;while(x<320){const int n=std::min(320-x,1+int((y*37u+unsigned(x)*13u+w.phase)%53u));
        w.scene->renderSpan(x,int(y),n,w.dst+y*320+x,*w.rc);x+=n;}}};
  if(executor)executor->forRows(240,rows,&work);else rows(&work,0,240);
  CHECK(scene.stateHash()==before);return image;
}
void quotientOracle(){
  unsigned cases=0;for(unsigned depth=4;depth<=168;depth+=4)for(int bottom=-144;bottom<=207;++bottom){
    int q=bottom*int(depth)/224,r=bottom*int(depth)-q*224;population::detail::SignedQuotientStepper original(bottom,depth,224);
    for(int d=bottom;d>=-144;--d){CHECK(q==d*int(depth)/224&&100-original.atEye(100)==q);++cases;
      r-=int(depth);if(r<0&&(q>0||r<=-224)){r+=224;--q;}original.descend();}}
  std::printf("PASS specialized quotient cases=%u\n",cases);
}
FrameContext context(unsigned step,bool compute,TwoLane& worker){
  const float paces[]={0,.5f,1},eyes[]={0,1,.5f};const int horizons[]={-1,32,144,80};
  FrameContext f;f.frame=step;f.time_ms=uint32_t(uint64_t(step)*1000/60);f.params={paces[(step/31)%3],eyes[(step/47)%3]};
  f.horizon_row=int16_t(horizons[(step/61)%4]);f.compute=compute&&step%3?&worker:nullptr;return f;
}
int main(){
  CHECK(std::setvbuf(stdout,nullptr,_IONBF,0)==0);quotientOracle();TwoLane worker;
  const uint32_t seeds[]={0u,0x414d4252u,0x11223344u,0xffffffffu};
  unsigned state_checks=0,image_checks=0,groups=0,step_count=0;
  for(unsigned preset=0;preset<3;++preset)for(uint32_t seed:seeds)for(bool compute:{false,true}){
    Instance baseline(-1,seed,preset),ref_batch(-1,seed,preset),cache(0,seed,preset),math(1,seed,preset),parallel(2,seed,preset);
    Instance* peers[]={&ref_batch,&cache,&math,&parallel};
    for(unsigned v=0;v<3;++v){Amber003Resources resource{};CHECK(readAmber003Resources(peers[v+1]->scene.get(),resource));
      CHECK(resource.arena_bytes==101376&&resource.sky_cache_bytes==240&&resource.worker_capable==(v==2)&&resource.observational_counts_disabled);
      CHECK(peers[v+1]->scene->supportsParallelUpdate()==(v==2));}
    CHECK(!baseline.scene->supportsParallelUpdate());
    Palette palette{};makePalette(1,palette);RenderContext rc{palette,{.5f,.5f},-1};
    auto compare=[&](unsigned phase,bool full){const auto state=baseline.scene->stateHash();
      for(auto* p:peers){CHECK(p->scene->stateHash()==state);p->guard();++state_checks;}
      baseline.guard();if(full){const auto expected=render(*baseline.scene,rc,phase);
        for(auto* p:peers){CHECK(render(*p->scene,rc,phase,compute?&worker:nullptr)==expected);++image_checks;}}};
    compare(0,true);unsigned step=0;
    for(unsigned group=0;group<256;++group){
      const unsigned count=group%4+1;FrameContext frames[4];for(unsigned i=0;i<count;++i)frames[i]=context(step+i,compute,worker);
      rc.params=frames[count-1].params;rc.horizon_row=frames[count-1].horizon_row;
      if(group%17==0){for(auto* p:peers)p->scene->setHorizonRow(rc.horizon_row,rc.params);
        baseline.scene->setHorizonRow(rc.horizon_row,rc.params);compare(step,true);}
      const auto calls=worker.calls;
      for(unsigned i=0;i<count;++i)baseline.scene->update(frames[i]);
      for(auto* p:peers)p->scene->updateBatch(frames,count);
      CHECK(worker.calls-calls==(frames[count-1].compute?1u:0u));
      step+=count;step_count+=count;++groups;
      makePalette((group/8)%8,palette);compare(step,group%8==0||group==255);
      const auto state=baseline.scene->stateHash();const auto before=worker.calls;
      for(auto* p:peers)p->scene->updateBatch(nullptr,0);
      CHECK(worker.calls==before);for(auto* p:peers)CHECK(p->scene->stateHash()==state);
    }
    std::printf("PASS route preset=%u seed=%08x compute=%u fixed_steps=%u state=%016llx\n",preset,seed,compute,step,(unsigned long long)baseline.scene->stateHash());
  }
  for(int variant=-1;variant<3;++variant){std::unique_ptr<Scene> scene(variant<0?makeAmber003Reference():makeAmber003(unsigned(variant)));
    std::vector<uint8_t> bytes(101375+64,0xa5);Arena arena(bytes.data()+32,101375);CHECK(!scene->init(arena,0,0)&&arena.failed());
    CHECK(std::all_of(bytes.begin(),bytes.begin()+32,[](uint8_t v){return v==0xa5;}));
    CHECK(std::all_of(bytes.end()-32,bytes.end(),[](uint8_t v){return v==0xa5;}));}
  CHECK(makeAmber003(3)==nullptr);
  std::unique_ptr<Scene> scene(makeAmber003Worker());Amber003Resources resource{};CHECK(readAmber003Resources(scene.get(),resource));
  std::printf("RESOURCE host_reference_object=%zu candidate_object=%zu job=%zu arena=%zu sky=%zu\n",amber003ReferenceObjectBytes(),resource.object_bytes,resource.projection_job_bytes,resource.arena_bytes,resource.sky_cache_bytes);
  std::printf("PASS groups=%u supplied_steps=%u state_comparisons=%u full_native_image_comparisons=%u; threepresets/fourseeds/compute0,1/batch1..4/horizonsauto,32,144,80/eightpalettes/immediatecontrols/concurrentpuretilerender/guardedarena/shortrefusal. Hardware NOT-RUN\n",groups,step_count,state_checks,image_checks);
}
