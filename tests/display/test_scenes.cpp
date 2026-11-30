#include "visions/app.h"
#include "visions/display/pipeline.h"
#include "visions/display/native_rows.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>

using namespace visions;
using namespace visions::display;
namespace {
constexpr size_t FramePixels=static_cast<size_t>(kWidth)*kHeight;
constexpr size_t Capacity=kWidth*16;
constexpr uint16_t Guard=0xa751;
const char* current_scene="none";
unsigned current_preset=0;
size_t comparisons=0,purity_checks=0,fault_recoveries=0;
#define CHECK(x) do { if(!(x)) { std::fprintf(stderr,"FAIL %s preset=%u at line %d: %s\n",current_scene,current_preset,__LINE__,#x);std::abort(); } } while(0)

class BorrowedSink final:public Sink {
 public:
  std::vector<uint16_t> image=std::vector<uint16_t>(FramePixels);
  uint16_t* borrowed=nullptr;
  Rect rect;
  uint64_t digest=0;
  int reject_after=-1;
  int accepted=0;
  bool active=false;
  bool beginFrame()override{CHECK(!active&&!borrowed);active=true;return true;}
  bool submit(Rect r,uint16_t* p)override {
    CHECK(active&&!borrowed);
    if(accepted==reject_after)return false;
    ++accepted;rect=r;borrowed=p;
    // A destructive adapter with delayed consumption catches both premature
    // buffer reuse and accidental comparison against wire-endian pixels.
    for(int i=0;i<r.width*r.height;++i)p[i]=static_cast<uint16_t>((p[i]<<8)|(p[i]>>8));
    digest=hashBytes(p,static_cast<size_t>(r.width)*r.height*2);
    return true;
  }
  bool wait()override {
    CHECK(active&&borrowed);
    CHECK(hashBytes(borrowed,static_cast<size_t>(rect.width)*rect.height*2)==digest);
    for(int row=0;row<rect.height;++row)for(int x=0;x<rect.width;++x) {
      const uint16_t p=borrowed[row*rect.width+x];
      image[(rect.y+row)*kWidth+rect.x+x]=static_cast<uint16_t>((p<<8)|(p>>8));
    }
    borrowed=nullptr;return true;
  }
  void endFrame()override{CHECK(active&&!borrowed);active=false;}
};
class AppOverlay final:public SpanCompositor {
 public:
  explicit AppOverlay(const App& a):app(a){}
  void compose(int x,int y,int n,uint16_t* p)const override{app.overlaySpan(x,y,n,p);}
 private:const App& app;
};
struct GuardedBuffers {
  std::array<uint16_t,Capacity+8> a,b;
  GuardedBuffers(){a.fill(Guard);b.fill(Guard);}
  uint16_t* first(){return a.data()+4;}
  uint16_t* second(){return b.data()+4;}
  void check()const{
    for(unsigned i=0;i<4;++i)CHECK(a[i]==Guard&&b[i]==Guard&&a[Capacity+4+i]==Guard&&b[Capacity+4+i]==Guard);
  }
};
void reference(const App& app,std::vector<uint16_t>& pixels) {
  const auto context=app.renderContext();
  for(int y=0;y<kHeight;++y){
    app.scene()->renderSpan(0,y,kWidth,pixels.data()+y*kWidth,context);
    app.overlaySpan(0,y,kWidth,pixels.data()+y*kWidth);
  }
}
void requirePure(const App& app,const uint8_t* arena,uint64_t state,uint64_t memory) {
  CHECK(app.scene()->stateHash()==state);
  CHECK(hashBytes(arena,app.arenaUsed())==memory);
  ++purity_checks;
}
void replayTo37(App& app) {
  app.setParameters(0,0);
  app.setParameters(0.5f,0.5f);app.step();
  app.setParameters(1,1);for(unsigned n=1;n<37;++n)app.step();
}
}
int main() {
  std::vector<uint8_t> storage(kSceneArenaCapacity+32,0xd9);
  uint8_t* arena=storage.data()+16;
  App app(arena,kSceneArenaCapacity);AppOverlay overlay(app);
  GuardedBuffers buffers;std::vector<uint16_t> cache(FramePixels),expected(FramePixels);
  BorrowedSink sink;Pipeline pipeline;SerialRows serial;NativeRows parallel;
  CHECK(parallel.begin());
  CHECK(sceneCount()>=12);
  const Config modes[]={
    {Mode::Scanline,1,16,16},{Mode::Strips,4,16,16},{Mode::Strips,8,16,16},
    {Mode::Strips,7,16,16},{Mode::Strips,16,16,16},{Mode::DirtyTiles,8,31,19}
  };
  for(size_t scene=0;scene<sceneCount();++scene)for(unsigned preset=0;preset<kPresetCount;++preset) {
    current_scene=sceneInfo(scene).id;current_preset=preset;
    const uint32_t seed=preset==0?sceneInfo(scene).default_seed:preset==1?0x89abcdefu:0xffffffffu;
    CHECK(app.select(scene,preset,seed));
    CHECK(app.arenaUsed()<=sceneInfo(scene).state_bytes);
    for(unsigned stage=0;stage<3;++stage) {
      const float parameter=stage*0.5f;
      app.setParameters(parameter,parameter);
      const unsigned target=stage==0?0:stage==1?1:37;
      while(app.frame()<target)app.step();
      app.setPalette((preset*2+stage)%kPaletteCount);
      app.setHud(stage==1);
      const uint64_t state=app.scene()->stateHash(),memory=hashBytes(arena,app.arenaUsed());
      reference(app,expected);requirePure(app,arena,state,memory);
      for(unsigned mode_index=0;mode_index<6;++mode_index) {
        const Config config=modes[mode_index];
        const bool dirty=config.mode==Mode::DirtyTiles;
        CHECK(pipeline.configure(config,buffers.first(),config.mode==Mode::Scanline?nullptr:buffers.second(),Capacity,
                                 dirty?cache.data():nullptr,dirty?cache.size():0));
        RowExecutor& executor=mode_index<2?static_cast<RowExecutor&>(serial):static_cast<RowExecutor&>(parallel);
        FrameStats stats;
        CHECK(pipeline.present(*app.scene(),app.renderContext(),sink,executor,stats,{},&overlay));
        CHECK(stats.completed&&stats.transmitted_pixels==FramePixels&&!sink.borrowed&&!sink.active);
        CHECK(sink.image==expected);++comparisons;
        requirePure(app,arena,state,memory);buffers.check();
        if(dirty) {
          CHECK(pipeline.present(*app.scene(),app.renderContext(),sink,executor,stats,{},&overlay));
          CHECK(stats.generated_pixels==FramePixels&&stats.transmitted_pixels==0&&stats.submissions==0);
          CHECK(sink.image==expected);++comparisons;requirePure(app,arena,state,memory);
        }
      }
      for(unsigned i=0;i<16;++i)CHECK(storage[i]==0xd9&&storage[kSceneArenaCapacity+16+i]==0xd9);
    }
    const uint64_t final_state=app.scene()->stateHash();
    const uint64_t final_image=hashBytes(expected.data(),expected.size()*2);
    CHECK(pipeline.configure({},buffers.first(),buffers.second(),Capacity));
    sink.reject_after=sink.accepted+3;FrameStats stats;
    CHECK(!pipeline.present(*app.scene(),app.renderContext(),sink,parallel,stats,{},&overlay));
    CHECK(!sink.borrowed&&!sink.active&&!stats.completed);
    sink.reject_after=-1;
    // A failure must not leave a writer/transfer using this arena when a new
    // scene is selected immediately. Then deterministic replay must recover.
    CHECK(app.select((scene+1)%sceneCount(),(preset+1)%kPresetCount,23063));
    CHECK(app.select(scene,preset,seed));replayTo37(app);
    app.setPalette((preset*2+2)%kPaletteCount);app.setHud(false);
    CHECK(app.scene()->stateHash()==final_state);
    CHECK(pipeline.present(*app.scene(),app.renderContext(),sink,parallel,stats,{},&overlay));
    CHECK(hashBytes(sink.image.data(),sink.image.size()*2)==final_image);++comparisons;++fault_recoveries;
    const auto* retained=app.scene();CHECK(!app.select(sceneCount()+9,preset));CHECK(app.scene()==retained);
    if(preset==2){parallel.end();CHECK(parallel.begin());}
    std::printf("PASS display-scene %s preset=%u seed=%u\n",current_scene,preset,seed);
  }
  parallel.end();
  std::printf("PASS actual-scene display qualification scenes=%zu presets=%zu exact_frames=%zu purity_checks=%zu fault_recoveries=%zu\n",
              sceneCount(),sceneCount()*kPresetCount,comparisons,purity_checks,fault_recoveries);
}
