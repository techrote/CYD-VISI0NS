#include "visions/app.h"
#include "visions/display/native_rows.h"
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

using namespace visions;
namespace {
constexpr size_t Pixels=static_cast<size_t>(kWidth)*kHeight;
uint64_t nowNs() {
  return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
    std::chrono::steady_clock::now().time_since_epoch()).count());
}
bool parseUnsigned(const char* text,unsigned low,unsigned high,unsigned& out) {
  if(!text||!*text||*text=='-')return false;
  char* end=nullptr;const unsigned long value=std::strtoul(text,&end,10);
  if(!end||*end||value<low||value>high)return false;
  out=static_cast<unsigned>(value);return true;
}
struct Observation {
  unsigned sample,step,compute,order;
  uint64_t update_ns,frame_hash,state_hash;
};
}

int main(int argc,char** argv) {
  unsigned frames=127,warmup=32;int selected_scene=-1;
  for(int arg=1;arg<argc;++arg) {
    if(arg+1>=argc)return 64;
    const char* key=argv[arg++];const char* value=argv[arg];
    if(!std::strcmp(key,"--frames")){if(!parseUnsigned(value,1,10000,frames))return 64;}
    else if(!std::strcmp(key,"--warmup")){if(!parseUnsigned(value,0,10000,warmup))return 64;}
    else if(!std::strcmp(key,"--scene")){selected_scene=findScene(value);if(selected_scene<0)return 64;}
    else return 64;
  }
  display::NativeRows worker;if(!worker.begin())return 1;
  std::array<std::vector<uint8_t>,2> memory={std::vector<uint8_t>(kSceneArenaCapacity),std::vector<uint8_t>(kSceneArenaCapacity)};
  App serial(memory[0].data(),memory[0].size()),shared(memory[1].data(),memory[1].size());
  const std::array<App*,2> apps={&serial,&shared};shared.setComputeExecutor(&worker);
  std::array<std::vector<uint16_t>,2> images={std::vector<uint16_t>(Pixels),std::vector<uint16_t>(Pixels)};
  std::vector<Observation> observations;observations.reserve(static_cast<size_t>(frames)*2);
  std::puts("evidence,scene,model,preset,seed,x,y,warmup,sample,simulation_step,compute,parallel_update_supported,order,update_ns,arena_bytes,frame_hash,state_hash,exact");
  for(size_t scene=0;scene<sceneCount();++scene) {
    if(selected_scene>=0&&scene!=static_cast<size_t>(selected_scene))continue;
    if(!serial.select(scene,0,sceneInfo(scene).default_seed))return 2;
    if(selected_scene<0&&!serial.scene()->supportsParallelUpdate())continue;
    // FLUID retains both corrected and first-order advection. Their arithmetic
    // differs, so each model receives its own exact serial/shared comparison.
    for(SceneModel model:{SceneModel::Default,SceneModel::FirstOrder}) {
      if(model==SceneModel::FirstOrder&&std::strcmp(sceneInfo(scene).id,"fluid"))continue;
      for(unsigned preset=0;preset<kPresetCount;++preset)for(float parameter:{0.0f,0.5f,1.0f}) {
      for(App* app:apps) {
        if(!app->select(scene,preset,sceneInfo(scene).default_seed,model))return 2;
        app->setParameters(parameter,parameter);app->setPalette(0);app->setHud(false);
      }
      observations.clear();
      for(unsigned sample=0;sample<warmup+frames;++sample) {
        uint64_t durations[2]={};unsigned order_by_mode[2]={};
        // Matched states advance once. Alternating which executor runs first
        // balances immediate ordering; validation and output are never timed.
        for(unsigned order=0;order<2;++order) {
          const unsigned mode=(sample+order)&1u;order_by_mode[mode]=order;
          const uint64_t began=nowNs();apps[mode]->step();durations[mode]=nowNs()-began;
        }
        if(serial.frame()!=shared.frame()||serial.arenaUsed()!=shared.arenaUsed()||
           std::memcmp(memory[0].data(),memory[1].data(),serial.arenaUsed()))return 3;
        const uint64_t state=serial.scene()->stateHash();
        if(shared.scene()->stateHash()!=state)return 3;
        for(unsigned mode=0;mode<2;++mode) {
          const auto context=apps[mode]->renderContext();
          for(int y=0;y<kHeight;++y)
            apps[mode]->scene()->renderSpan(0,y,kWidth,images[mode].data()+y*kWidth,context);
        }
        if(images[0]!=images[1])return 4;
        const uint64_t frame_hash=hashBytes(images[0].data(),Pixels*sizeof(uint16_t));
        if(sample>=warmup)for(unsigned mode=0;mode<2;++mode)
          observations.push_back({sample-warmup,serial.frame(),mode,order_by_mode[mode],durations[mode],frame_hash,state});
      }
      for(const auto& o:observations)
        std::printf("host-shared-worker-update,%s,%s,%u,%u,%.1f,%.1f,%u,%u,%u,%u,%u,%u,%llu,%zu,%016llx,%016llx,1\n",
          serial.scene()->info().id,serial.modelName(),preset,serial.seed(),double(parameter),double(parameter),warmup,o.sample,o.step,o.compute,
          serial.scene()->supportsParallelUpdate()?1u:0u,o.order,static_cast<unsigned long long>(o.update_ns),serial.arenaUsed(),
          static_cast<unsigned long long>(o.frame_hash),static_cast<unsigned long long>(o.state_hash));
      }
    }
  }
}
