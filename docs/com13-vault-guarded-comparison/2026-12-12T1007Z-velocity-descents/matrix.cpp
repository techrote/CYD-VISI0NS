#include "visions/app.h"
#include "visions/display/native_rows.h"
#include "visions/display/pipeline.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

using namespace visions;
using namespace visions::display;
namespace {
constexpr size_t Pixels=static_cast<size_t>(kWidth)*kHeight;
constexpr unsigned CaseCount=4;
struct Choice {unsigned rows;bool parallel;};
constexpr Choice Choices[CaseCount]={{8,false},{8,true},{16,false},{16,true}};
uint64_t micros(void*) {
  return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
      std::chrono::steady_clock::now().time_since_epoch()).count());
}
// Native storage copy, not an SPI or panel timing model. Consumption is delayed
// until wait(), preserving the same borrowed-buffer contract as the target.
class HostSink final:public Sink {
 public:
  std::vector<uint16_t> image=std::vector<uint16_t>(Pixels);
  bool beginFrame()override{return pending==nullptr;}
  bool submit(Rect r,uint16_t* p)override{
    if(pending)return false;
    rect=r;pending=p;return true;
  }
  bool wait()override{
    if(pending)for(int row=0;row<rect.height;++row)
      std::memcpy(image.data()+(rect.y+row)*kWidth+rect.x,pending+row*rect.width,
                  static_cast<size_t>(rect.width)*sizeof(uint16_t));
    pending=nullptr;return true;
  }
  void endFrame()override{if(pending)std::abort();}
 private:
  Rect rect{};
  const uint16_t* pending=nullptr;
};
struct Observation {
  unsigned sample,choice,order,step;
  uint64_t state_hash;
  uint64_t simulation_us,frame_hash;
  FrameStats stats;
};
bool parseUnsigned(const char* text,unsigned low,unsigned high,unsigned& out){
  if(!text||!*text||*text=='-')return false;
  char* end=nullptr;const unsigned long value=std::strtoul(text,&end,10);
  if(!end||*end||value<low||value>high)return false;
  out=static_cast<unsigned>(value);return true;
}
}

int main(int argc,char** argv){
  unsigned frames=48,warmup=30,compute=0;
  int selected_scene=-1;
  for(int arg=1;arg<argc;++arg){
    if(arg+1>=argc)return 64;
    const char* key=argv[arg++];const char* value=argv[arg];
    if(!std::strcmp(key,"--frames")){if(!parseUnsigned(value,1,10000,frames))return 64;}
    else if(!std::strcmp(key,"--warmup")){if(!parseUnsigned(value,0,10000,warmup))return 64;}
    else if(!std::strcmp(key,"--scene")){selected_scene=findScene(value);if(selected_scene<0)return 64;}
    else if(!std::strcmp(key,"--compute")){if(!parseUnsigned(value,0,1,compute))return 64;}
    else return 64;
  }
  std::vector<uint8_t> arena(kSceneArenaCapacity);
  App app(arena.data(),arena.size());
  NativeRows simulation;if(compute&&!simulation.begin())return 1;
  app.setComputeExecutor(compute?&simulation:nullptr);
  std::array<uint16_t,kWidth*16> first{},second{};
  std::vector<uint16_t> reference(Pixels);
  std::vector<Observation> observations;
  observations.reserve(static_cast<size_t>(frames)*CaseCount);
  NativeRows parallel;SerialRows serial;
  if(!parallel.begin())return 1;
  HostSink sink;Pipeline pipeline;
  std::puts("evidence,scene,preset,seed,palette,x,y,warmup,sample,simulation_step,rows,worker,order,compute,simulation_us,present_us,raster_us,main_us,worker_us,join_us,submit_us,wait_us,ownership_us,generated_pixels,transmitted_pixels,submissions,arena_bytes,scratch_bytes,state_hash,frame_hash,exact");
  for(size_t scene=0;scene<sceneCount();++scene){
    if(selected_scene>=0&&scene!=static_cast<size_t>(selected_scene))continue;
    for(unsigned preset=0;preset<1;++preset){
      if(!app.select(scene,preset,sceneInfo(scene).default_seed))return 2;
      app.setPalette(0);app.setParameters(0.5f,0.5f);app.setHud(false);
      observations.clear();
      for(unsigned sample=0;sample<warmup+frames;++sample){
        const uint64_t started=micros(nullptr);app.step();const uint64_t simulation_us=micros(nullptr)-started;
        const auto context=app.renderContext();
        for(int y=0;y<kHeight;++y)app.scene()->renderSpan(0,y,kWidth,reference.data()+y*kWidth,context);
        const uint64_t state=app.scene()->stateHash();
        const uint64_t frame_hash=hashBytes(reference.data(),reference.size()*sizeof(uint16_t));
        // Rotate which path runs first: every path sees the identical immutable
        // simulation state, and a fixed order does not favor one cache position.
        for(unsigned order=0;order<CaseCount;++order){
          const unsigned choice=(sample+order)%CaseCount;
          const Choice selected=Choices[choice];
          const Mode mode=selected.rows==1?Mode::Scanline:Mode::Strips;
          const size_t capacity=static_cast<size_t>(kWidth)*selected.rows;
          if(!pipeline.configure({mode,selected.rows,16,16},first.data(),selected.rows==1?nullptr:second.data(),capacity))return 3;
          RowExecutor& executor=selected.parallel?static_cast<RowExecutor&>(parallel):static_cast<RowExecutor&>(serial);
          FrameStats stats;
          if(!pipeline.present(*app.scene(),context,sink,executor,stats,{micros,nullptr}))return 4;
          if(sink.image!=reference||app.scene()->stateHash()!=state)return 5;
          if(sample>=warmup)observations.push_back({sample-warmup,choice,order,app.frame(),state,simulation_us,frame_hash,stats});
        }
      }
      // Serial output is outside every measured and interleaved work window.
      for(const auto& observation:observations){
        const auto choice=Choices[observation.choice];const auto& s=observation.stats;
        const size_t scratch=static_cast<size_t>(kWidth)*choice.rows*sizeof(uint16_t)*(choice.rows==1?1:2);
        std::printf("host-scene-memory-sink,%s,%u,%u,0,0.5,0.5,%u,%u,%u,%u,%s,%u,%u,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%u,%u,%u,%zu,%zu,%016llx,%016llx,1\n",
          app.scene()->info().id,preset,app.seed(),warmup,observation.sample,observation.step,choice.rows,
          choice.parallel?"two-host-threads":"serial",observation.order,compute,
          static_cast<unsigned long long>(observation.simulation_us),static_cast<unsigned long long>(s.present_us),
          static_cast<unsigned long long>(s.raster_us),static_cast<unsigned long long>(s.main_render_us),
          static_cast<unsigned long long>(s.worker_render_us),static_cast<unsigned long long>(s.worker_join_us),
          static_cast<unsigned long long>(s.submit_us),static_cast<unsigned long long>(s.wait_us),
          static_cast<unsigned long long>(s.transfer_ownership_us),s.generated_pixels,s.transmitted_pixels,s.submissions,
          app.arenaUsed(),scratch,static_cast<unsigned long long>(observation.state_hash),static_cast<unsigned long long>(observation.frame_hash));
      }
    }
  }
  return 0;
}
