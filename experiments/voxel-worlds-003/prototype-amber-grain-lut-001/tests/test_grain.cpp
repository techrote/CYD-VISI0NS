#include "grain.h"
#include "grain_selector.h"
#include "visions/app.h"
#include <algorithm>
#include <array>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
using namespace visions;
using namespace visions::grain;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL grain line %d: %s\n",__LINE__,#x);std::abort();}}while(0)

// Independent floor-modulo oracle, widened before subtraction.
unsigned oracle(int a,int b,int q){
  auto modulo=[](int64_t n,int64_t m){const auto r=n%m;return r<0?r+m:r;};
  return unsigned(modulo(int64_t(a)-q,16)<2)|(unsigned(modulo(int64_t(b)-q,32)<3)<<1);
}
void selectors(){
  uint64_t checked=0;
  const uint8_t shades[4]={1,17,240,255};
  for(int a=0;a<32;++a)for(int b=0;b<32;++b){
    uint8_t colors[32];makeColors(colors,shades,a,b);const auto masks=makeMasks(a,b);
    for(int q=-512;q<512;++q){const auto expected=oracle(a,b,q);
      CHECK(directIndex(a,b,q)==expected&&masks.index(q)==expected&&colors[uint32_t(q)&31u]==shades[expected]);++checked;}
  }
  const int edges[]={std::numeric_limits<int>::min(),-2147483617,-100001,-33,-32,-31,-1,0,1,31,32,33,100001,std::numeric_limits<int>::max()};
  for(int a:edges)for(int b:edges){uint8_t colors[32];makeColors(colors,shades,a,b);const auto masks=makeMasks(a,b);
    for(int q:edges){const auto expected=oracle(a,b,q);CHECK(directIndex(a,b,q)==expected&&masks.index(q)==expected&&colors[uint32_t(q)&31u]==shades[expected]);++checked;}}
  for(unsigned bit=0;bit<32;++bit)for(unsigned n=0;n<96;++n){
    const unsigned to=(bit+32u-(n&31u))&31u;CHECK(rotateRight(uint32_t(1u)<<bit,n)==(uint32_t(1u)<<to));++checked;}
  // A clamped shade plus rim is not equivalent to the original raw+rim.
  CHECK(std::clamp(-10+16,1,255)!=std::clamp(std::clamp(-10,1,255)+16,1,255));
  std::printf("PASS independent selector/rotation domains=%llu; zero shifts and signed extremes covered\n",(unsigned long long)checked);
}

class TwoLane final:public ComputeExecutor {
 public:
  TwoLane(){worker_=std::thread([this]{work();});}
  ~TwoLane(){{std::lock_guard<std::mutex> lock(mutex_);stopping_=true;}ready_.notify_one();worker_.join();}
  void forRows(unsigned rows,Function fn,void* context)override{
    const unsigned splits[]={1,160,319,129};const unsigned mid=rows==320?splits[calls%4]:rows/2;
    {std::lock_guard<std::mutex> lock(mutex_);CHECK(!pending_);fn_=fn;context_=context;begin_=mid;end_=rows;done_=false;pending_=true;}
    ready_.notify_one();fn(context,0,mid);std::unique_lock<std::mutex> lock(mutex_);finished_.wait(lock,[this]{return done_;});++calls;
  }
  uint64_t calls=0;
 private:
  void work(){for(;;){Function fn;void* context;unsigned begin,end;
    {std::unique_lock<std::mutex> lock(mutex_);ready_.wait(lock,[this]{return pending_||stopping_;});if(stopping_)return;
      fn=fn_;context=context_;begin=begin_;end=end_;pending_=false;}
    fn(context,begin,end);{std::lock_guard<std::mutex> lock(mutex_);done_=true;}finished_.notify_one();}}
  std::mutex mutex_;std::condition_variable ready_,finished_;std::thread worker_;
  bool pending_=false,done_=false,stopping_=false;Function fn_=nullptr;void* context_=nullptr;unsigned begin_=0,end_=0;
};
struct Instance {
  std::unique_ptr<Scene> scene;std::vector<uint8_t> bytes;
  Instance(Scene* s,uint32_t seed,unsigned preset):scene(s),bytes(101376+64,0xa5){CHECK(scene);Arena arena(bytes.data()+32,101376);CHECK(scene->init(arena,seed,preset)&&arena.used()==101376);guard();}
  void guard()const{CHECK(std::all_of(bytes.begin(),bytes.begin()+32,[](uint8_t v){return v==0xa5;}));CHECK(std::all_of(bytes.end()-32,bytes.end(),[](uint8_t v){return v==0xa5;}));}
};
std::vector<uint16_t> image(const Scene& scene,const RenderContext& rc,unsigned phase,TwoLane* worker){
  const auto before=scene.stateHash();std::vector<uint16_t> out(76800+32,0xcafe);
  struct Job{const Scene* scene;const RenderContext* rc;uint16_t* pixels;unsigned phase;}job{&scene,&rc,out.data()+16,phase};
  auto render=[](void* p,unsigned begin,unsigned end){auto& j=*static_cast<Job*>(p);for(unsigned y=begin;y<end;++y){
    for(int x=0;x<320;){const int n=std::min(320-x,1+int((y*37u+unsigned(x)*13u+j.phase)%53u));j.scene->renderSpan(x,int(y),n,j.pixels+y*320+x,*j.rc);x+=n;}}};
  if(worker)worker->forRows(240,render,&job);else render(&job,0,240);
  CHECK(scene.stateHash()==before);CHECK(std::all_of(out.begin(),out.begin()+16,[](uint16_t v){return v==0xcafe;}));CHECK(std::all_of(out.end()-16,out.end(),[](uint16_t v){return v==0xcafe;}));return out;
}
FrameContext context(unsigned step,TwoLane* worker){
  const float paces[]={0,.5f,1},eyes[]={0,1,.5f};const int horizons[]={-1,32,144,80};
  FrameContext f;f.frame=step;f.time_ms=uint32_t(uint64_t(step)*1000/60);f.params={paces[(step/31)%3],eyes[(step/47)%3]};
  f.horizon_row=int16_t(horizons[(step/61)%4]);f.compute=step%3?worker:nullptr;return f;
}
int main(){
  std::setvbuf(stdout,nullptr,_IONBF,0);selectors();TwoLane worker;
  uint64_t state_checks=0,images=0,groups=0,contexts=0;
  for(unsigned preset=0;preset<3;++preset)for(uint32_t seed:{0u,0x11223344u})for(bool use_worker:{false,true}){
    Instance ref(reference(use_worker),seed,preset);std::vector<std::unique_ptr<Instance>> peers;
    for(unsigned mode=0;mode<5;++mode){peers.emplace_back(new Instance(make(Mode(mode),use_worker),seed,preset));Resources r;
      CHECK(resources(peers.back()->scene.get(),r)&&r.arena_bytes==101376&&r.worker_capable==use_worker&&r.mode==Mode(mode));
      CHECK(peers.back()->scene->supportsParallelUpdate()==use_worker);}
    Palette palette;makePalette(1,palette);RenderContext rc{palette,{.5f,.5f},-1};
    auto compare=[&](unsigned step,bool full){const auto expected=ref.scene->stateHash();
      for(auto& p:peers){CHECK(p->scene->stateHash()==expected);p->guard();++state_checks;}ref.guard();
      if(full){const auto pixels=image(*ref.scene,rc,step,nullptr);for(auto& p:peers){CHECK(image(*p->scene,rc,step,use_worker?&worker:nullptr)==pixels);++images;}}};
    compare(0,true);unsigned step=0;
    for(unsigned group=0;group<128;++group){
      const unsigned count=group%4+1;FrameContext frames[4];for(unsigned i=0;i<count;++i)frames[i]=context(step+i,use_worker?&worker:nullptr);
      rc.params=frames[count-1].params;rc.horizon_row=frames[count-1].horizon_row;
      if(group%17==0){ref.scene->setHorizonRow(rc.horizon_row,rc.params);for(auto& p:peers)p->scene->setHorizonRow(rc.horizon_row,rc.params);compare(step,true);}
      const auto before=worker.calls;ref.scene->updateBatch(frames,count);for(auto& p:peers)p->scene->updateBatch(frames,count);
      CHECK(worker.calls-before==(frames[count-1].compute&&use_worker?6u:0u));step+=count;contexts+=count;++groups;
      makePalette((group/8)%8,palette);compare(step,group%8==0||group==127);
      const auto hash=ref.scene->stateHash();for(auto& p:peers){p->scene->updateBatch(nullptr,0);CHECK(p->scene->stateHash()==hash);}
    }
    std::printf("PASS route preset=%u seed=%08x worker=%u steps=%u\n",preset,seed,use_worker,step);
  }
  for(unsigned mode=0;mode<5;++mode){std::unique_ptr<Scene> p(make(Mode(mode)));std::vector<uint8_t> bytes(101375+64,0xa5);Arena arena(bytes.data()+32,101375);CHECK(!p->init(arena,0,0)&&arena.failed());CHECK(std::all_of(bytes.end()-32,bytes.end(),[](uint8_t v){return v==0xa5;}));}
  CHECK(make(Mode(5))==nullptr);std::unique_ptr<Scene> p(make(Mode::Masks));Resources r;CHECK(resources(p.get(),r));
  std::printf("RESOURCE host_object=%zu arena=%zu synchronous_job=%zu max_local_lut=%zu local_masks=%zu\n",r.object_bytes,r.arena_bytes,r.projection_job_bytes,r.maximum_local_color_lut_bytes,r.local_modifier_mask_bytes);
  std::printf("PASS groups=%llu supplied_contexts_per_strategy=%llu state_comparisons=%llu full_RGB565_comparisons=%llu; all5 modes, guarded arenas, presets, seeds, batch1..4, worker/fallback, horizons, controls, palettes, pure concurrent tiled render. Hardware NOT RUN\n",(unsigned long long)groups,(unsigned long long)contexts,(unsigned long long)state_checks,(unsigned long long)images);
}
