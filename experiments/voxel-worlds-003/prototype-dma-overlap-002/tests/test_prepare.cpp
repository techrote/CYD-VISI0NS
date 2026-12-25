#include "visions/display/esp32.h"
#include "visions/display/byte_order.h"
#include "mock_control.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <algorithm>

using namespace visions;
using namespace visions::display;
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"FAIL prepare line %d: %s\n",__LINE__,#x);std::abort();}}while(0)
namespace {
class Pattern final:public Scene {
 public:
  unsigned phase=0;
  const SceneInfo& info()const override {static const SceneInfo i{};return i;}
  bool init(Arena&,uint32_t,unsigned)override{return true;}
  void update(const FrameContext& f)override{phase=f.frame;}
  uint16_t pixel(int x,int y)const{return static_cast<uint16_t>(x*317+y*911+phase);}
  void renderSpan(int x,int y,int n,uint16_t* d,const RenderContext&)const override {for(int i=0;i<n;++i)d[i]=pixel(x+i,y);}
  uint64_t stateHash()const override{return phase;}
};
class Border final:public SpanCompositor {
 public:void compose(int x,int y,int n,uint16_t* p)const override{for(int i=0;i<n;++i)if(y==3||x+i==7)p[i]=0xf81f;}
};
template<class T> class Observe final:public Sink {
 public:
  explicit Observe(lgfx::LGFX_Device& l):lcd(l),target(l){}
  lgfx::LGFX_Device& lcd;T target;unsigned overlapped=0,prepares=0,fail_prepare=0,fail_wait=0,waits=0;
  bool beginFrame()override{return target.beginFrame();}
  bool prepare(Rect r,uint16_t* p)override{
    if(++prepares==fail_prepare)return false;
    if(lcd.pending)++overlapped;
    return target.prepare(r,p);
  }
  bool submit(Rect r,uint16_t* p)override{return target.submit(r,p);}
  bool wait()override{const bool result=target.wait();return ++waits==fail_wait?false:result;}
  void endFrame()override{target.endFrame();}
};
void pixelsEqual(const lgfx::LGFX_Device& lcd,const Pattern& scene,bool border){
  for(int y=0;y<kHeight;++y)for(int x=0;x<kWidth;++x){
    uint16_t expected=scene.pixel(x,y);if(border&&(y==3||x==7))expected=0xf81f;
    CHECK(lcd.image[y*kWidth+x]==expected);
  }
}
template<class T>void adapterOwnership(){
  lgfx::LGFX_Device lcd;T sink(lcd);
  alignas(4) std::array<uint16_t,320> a{},b{};
  a.fill(0xf800);b.fill(0x07e0);
  CHECK(!sink.prepare({0,0,320,1},a.data()));
  CHECK(sink.beginFrame());CHECK(sink.submit({0,0,320,1},a.data()));
  CHECK(!sink.prepare({0,1,320,1},a.data()));
  CHECK(!sink.prepare({0,1,318,1},a.data()+2)); // overlapping borrow, word aligned.
  mock::dma_capable=false;CHECK(!sink.prepare({0,1,320,1},b.data()));mock::dma_capable=true;
  CHECK(!sink.prepare({0,1,3,1},b.data()+1));
  const uint64_t inFlight=lcd.pending_hash;
  CHECK(sink.prepare({0,1,320,1},b.data()));
  CHECK(lcd.pending && lcd.pending_hash==inFlight && b[0]==0xe007);
  CHECK(!sink.prepare({0,1,320,1},b.data()));
  CHECK(sink.wait());CHECK(!sink.submit({0,2,320,1},b.data()));
  CHECK(sink.submit({0,1,320,1},b.data()));CHECK(sink.wait());sink.endFrame();
  for(unsigned x=0;x<320;++x)CHECK(lcd.image[x]==0xf800&&lcd.image[320+x]==0x07e0);
  // A prepared-but-unsubmitted free buffer is discarded at endFrame().
  b.fill(0x001f);CHECK(sink.beginFrame());CHECK(sink.prepare({0,0,320,1},b.data()));sink.endFrame();
  a.fill(0xffff);CHECK(sink.beginFrame());CHECK(sink.submit({0,0,320,1},a.data()));sink.endFrame();CHECK(lcd.image[0]==0xffff);
}
template<class T>void frames(){
  lgfx::LGFX_Device lcd;Observe<T> sink(lcd);SerialRows rows;Pattern scene;Border border;Palette palette{};RenderContext ctx{palette,{}};
  alignas(4) std::array<uint16_t,320*32> a{},b{};Pipeline pipe;FrameStats stats;
  for(bool prep:{false,true})for(unsigned strip:{1u,4u,7u,8u,16u,32u})for(unsigned f=0;f<5;++f){
    Config cfg{strip==1?Mode::Scanline:Mode::Strips,strip,16,16};cfg.prepare_before_wait=prep;
    CHECK(pipe.configure(cfg,a.data(),strip==1?nullptr:b.data(),a.size()));scene.phase=strip*127+f;
    CHECK(pipe.present(scene,ctx,sink,rows,stats,{esp32Micros,nullptr},&border));pixelsEqual(lcd,scene,true);
    CHECK(stats.completed&&stats.generated_pixels==76800&&stats.transmitted_pixels==76800);
    CHECK(!lcd.active&&!lcd.pending&&lcd.submissions==lcd.completions);
  }
  CHECK(sink.overlapped>0);
}
void dirtyAndFailures(){
  lgfx::LGFX_Device lcd;Observe<LovyanSink> sink(lcd);SerialRows rows;Pattern scene;Border border;Palette palette{};RenderContext ctx{palette,{}};
  alignas(4) std::array<uint16_t,320*32> a{},b{};std::vector<uint16_t> cache(76800);Pipeline pipe;FrameStats stats;
  Config cfg{Mode::DirtyTiles,8,31,19};cfg.prepare_before_wait=true;
  CHECK(pipe.configure(cfg,a.data(),b.data(),a.size(),cache.data(),cache.size()));
  for(unsigned f=0;f<3;++f){scene.phase=f;CHECK(pipe.present(scene,ctx,sink,rows,stats,{},&border));pixelsEqual(lcd,scene,true);}
  const unsigned prepares=sink.prepares;
  CHECK(pipe.present(scene,ctx,sink,rows,stats,{},&border));CHECK(stats.submissions==0&&stats.skipped_tiles>0&&sink.prepares==prepares);
  cfg.mode=Mode::Strips;cfg.strip_rows=16;CHECK(pipe.configure(cfg,a.data(),b.data(),a.size()));
  sink.fail_prepare=sink.prepares+2;CHECK(!pipe.present(scene,ctx,sink,rows,stats));CHECK(!lcd.active&&!lcd.pending);
  sink.fail_prepare=0;sink.fail_wait=sink.waits+1;CHECK(!pipe.present(scene,ctx,sink,rows,stats));CHECK(!lcd.active&&!lcd.pending);
  sink.fail_wait=0;CHECK(pipe.present(scene,ctx,sink,rows,stats));pixelsEqual(lcd,scene,false);
  cfg.mode=Mode::Damage;CHECK(pipe.configure(cfg,a.data(),b.data(),a.size()));scene.phase=0;
  Rect area{0,0,320,240};CHECK(pipe.present(scene,ctx,sink,rows,stats,{},&border,{},&area,1));pixelsEqual(lcd,scene,true);
}
// A deterministic timing model, not a target measurement. DMA consumes its
// deadline asynchronously as the CPU runs. prepare has equal CPU cost in both
// paths; only its placement differs. No host wall time is used.
struct ModelClock {uint64_t now=0;static uint64_t read(void* p){return static_cast<ModelClock*>(p)->now;}};
class ModelRows final:public RowExecutor{
 public:ModelClock& c;explicit ModelRows(ModelClock& v):c(v){}
  RenderTimes render(const Scene& s,const RenderContext& ctx,Rect r,uint16_t* p,Clock)override{
    SerialRows serial;auto times=serial.render(s,ctx,r,p,{});c.now+=270;return times;
  }
};
class ModelSink final:public Sink{
 public:ModelClock& c;bool active=false,pending=false,prepared=false;uint64_t end=0;unsigned beforeWait=0;
  explicit ModelSink(ModelClock& v):c(v){}
  bool beginFrame()override{CHECK(!active&&!pending);active=true;return true;}
  bool prepare(Rect,uint16_t*)override{CHECK(active&&!prepared);if(pending)++beforeWait;c.now+=200;prepared=true;return true;}
  bool submit(Rect,uint16_t*)override{CHECK(active&&!pending);if(!prepared)c.now+=200;prepared=false;c.now+=10;pending=true;end=c.now+2048;return true;}
  bool wait()override{CHECK(pending);c.now=std::max(c.now,end);pending=false;return true;}
  void endFrame()override{CHECK(active&&!pending);active=false;prepared=false;}
};
uint64_t model(bool prep){
  ModelClock c;ModelRows rows(c);ModelSink sink(c);Pipeline pipe;FrameStats stats;Pattern scene;Palette palette{};RenderContext ctx{palette,{}};
  alignas(4)std::array<uint16_t,320*16>a{},b{};Config cfg;cfg.strip_rows=16;cfg.prepare_before_wait=prep;CHECK(pipe.configure(cfg,a.data(),b.data(),a.size()));
  CHECK(pipe.present(scene,ctx,sink,rows,stats,{ModelClock::read,&c}));CHECK(sink.beforeWait==(prep?14u:0u));
  if(prep)CHECK(stats.prepare_us==3000&&stats.submit_us==150);else CHECK(stats.prepare_us==0&&stats.submit_us==3150);
  return c.now;
}
}
int main(){
  adapterOwnership<LovyanSink>();adapterOwnership<LovyanStreamSink>();
  frames<LovyanSink>();frames<LovyanStreamSink>();dirtyAndFailures();
  const auto before=model(false),after=model(true);CHECK(before-after==2800);
  std::printf("PASS: 120 exact native frames with compositor; both adapters; 1/4/7/8/16/32-row strips; pending-buffer guards; dirty cache/skip; damage; prepare/wait failures and recovery.\n");
  std::printf("SIMULATED ONLY: 15-strip fixed model legacy=%llu prepared=%llu saved=%llu us; equal conversion CPU work; hardware NOT-RUN.\n",(unsigned long long)before,(unsigned long long)after,(unsigned long long)(before-after));
}
