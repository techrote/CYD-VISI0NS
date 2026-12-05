#include "visions/app.h"
#include "visions/display/native_rows.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>
using namespace visions;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL Amber integration line%d: %s\n",__LINE__,#x);std::abort();}}while(0)
namespace {
#if defined(VISIONS_PR_SCENES_028_036)
constexpr size_t additional_pr_scenes=24;
#else
constexpr size_t additional_pr_scenes=0;
#endif
const char* ids[]={"amber003-cache","amber003-math","amber003-worker"};
constexpr size_t arena_bytes=101376;
std::vector<uint16_t> render(const Scene& scene,const RenderContext& context){
  std::vector<uint16_t> image(76800);std::array<uint16_t,322> pieces{};const auto state=scene.stateHash();
  for(int y=0;y<240;++y){scene.renderSpan(0,y,320,image.data()+y*320,context);pieces.front()=pieces.back()=0xa55a;
    for(int x=0;x<320;x+=37)scene.renderSpan(x,y,std::min(37,320-x),pieces.data()+x+1,context);
    CHECK(pieces.front()==0xa55a&&pieces.back()==0xa55a);CHECK(std::equal(pieces.begin()+1,pieces.end()-1,image.begin()+y*320));}
  CHECK(scene.stateHash()==state);return image;
}
#if defined(VISIONS_AMBER003_EXPERIMENT)
class TrackedCompute final:public ComputeExecutor {
 public:
  display::NativeRows worker;unsigned jobs=0;
  TrackedCompute(){CHECK(worker.begin()&&worker.ready());}
  void forRows(unsigned count,Function fn,void* context)override{++jobs;worker.forRows(count,fn,context);}
};
void metadata(const SceneInfo& registry,const SceneInfo& scene){
  CHECK(!std::strcmp(registry.id,scene.id)&&!std::strcmp(registry.name,scene.name));
  CHECK(!std::strcmp(registry.family,scene.family)&&!std::strcmp(registry.description,scene.description));
  CHECK(!std::strcmp(registry.param_x,scene.param_x)&&!std::strcmp(registry.param_y,scene.param_y));
  for(unsigned p=0;p<3;++p)CHECK(!std::strcmp(registry.presets[p],scene.presets[p]));
  CHECK(registry.state_bytes==scene.state_bytes&&registry.default_seed==scene.default_seed);
}
void guard(const std::vector<uint8_t>& memory){for(unsigned i=0;i<32;++i)CHECK(memory[i]==0xa7&&memory[memory.size()-1-i]==0xa7);}
void integration(){
  CHECK(sceneCount()==42+additional_pr_scenes);const int baseline_index=findScene("stormglass-v2m");CHECK(baseline_index>=0);
  TrackedCompute executor;unsigned comparisons=0;
  for(unsigned alias=0;alias<3;++alias){const int index=findScene(ids[alias]);CHECK(index>=0);
    std::vector<uint8_t> short_memory(arena_bytes-1);App short_app(short_memory.data(),short_memory.size());CHECK(!short_app.select(size_t(index)));
    for(unsigned preset=0;preset<3;++preset)for(uint32_t seed:{0u,0x11223344u})for(bool compute:{false,true})for(unsigned n=1;n<=4;++n){
      std::vector<uint8_t> a(arena_bytes+64,0xa7),b(arena_bytes+64,0xa7);App reference(a.data()+32,arena_bytes),candidate(b.data()+32,arena_bytes);
      CHECK(reference.select(size_t(baseline_index),preset,seed)&&candidate.select(size_t(index),preset,seed));
      metadata(sceneInfo(size_t(index)),candidate.scene()->info());CHECK(candidate.seed()==(seed?seed:0x414d4252u));
      CHECK(candidate.scene()->supportsParallelUpdate()==(alias==2));CHECK(!reference.scene()->supportsParallelUpdate());
      reference.setHud(false);candidate.setHud(false);reference.setComputeExecutor(compute?&executor:nullptr);candidate.setComputeExecutor(compute?&executor:nullptr);
      for(unsigned group=0;group<16;++group){const int horizons[]={-1,32,80,144};const Parameters params{float(group%3)/2.0f,float((group+1)%3)/2.0f};
        reference.setParameters(params.x,params.y);candidate.setParameters(params.x,params.y);
        CHECK(reference.setHorizonRow(horizons[group%4])&&candidate.setHorizonRow(horizons[group%4]));
        reference.setPalette(group%8);candidate.setPalette(group%8);
        const auto before=executor.jobs;const bool paused=group==7;reference.setPaused(paused);candidate.setPaused(paused);
        for(unsigned s=0;s<n;++s)reference.step();CHECK(candidate.stepBatch(n)==(paused?0u:n));
        CHECK(executor.jobs-before==((alias==2&&compute&&!paused)?1u:0u));
        CHECK(reference.frame()==candidate.frame()&&reference.scene()->stateHash()==candidate.scene()->stateHash());
        CHECK(render(*reference.scene(),reference.renderContext())==render(*candidate.scene(),candidate.renderContext()));
        CHECK(candidate.arenaUsed()==arena_bytes&&candidate.healthy());guard(a);guard(b);++comparisons;
      }
      const auto frame=candidate.frame(),before=executor.jobs;candidate.setPaused(false);
      CHECK(candidate.stepBatch(0)==0&&candidate.stepBatch(5)==0&&candidate.frame()==frame&&executor.jobs==before);
    }
  }
  std::printf("PASS Amber registry/App metadata, seeds, capability, arena, pause, controls, pure partial spans and%u exact batch/state/RGB565 groups\n",comparisons);
}
#endif
}
int main(){
#if defined(VISIONS_AMBER003_EXPERIMENT)
  integration();
#else
#if defined(VISIONS_STORMGLASS_LMN_EXPERIMENT)
  CHECK(sceneCount()==39+additional_pr_scenes);
#else
  CHECK(sceneCount()==32+additional_pr_scenes);
#endif
  for(const char* id:ids)CHECK(findScene(id)<0);
  std::puts("PASS Amber aliases excluded; normal/LMN baseline roster unchanged");
#endif
}
