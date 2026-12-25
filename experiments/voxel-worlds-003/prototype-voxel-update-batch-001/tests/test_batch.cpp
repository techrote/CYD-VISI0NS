#include "visions/app.h"
#include "visions/display/native_rows.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>
namespace visions { namespace population {
uint64_t gBatchProjectionCallsL=0,gBatchProjectionCallsM=0,gBatchProjectionCallsN=0;
}}
using namespace visions;
void require(bool ok,const char* message){if(!ok){std::fprintf(stderr,"FAIL %s\n",message);std::abort();}}
uint64_t projects(){using namespace population;return gBatchProjectionCallsL+gBatchProjectionCallsM+gBatchProjectionCallsN;}
std::vector<uint16_t> render(const App& app){
  std::vector<uint16_t> image(kWidth*kHeight);
  const auto state=app.scene()->stateHash();const auto ctx=app.renderContext();
  for(int y=0;y<kHeight;++y)app.scene()->renderSpan(0,y,kWidth,image.data()+y*kWidth,ctx);
  require(app.scene()->stateHash()==state,"pure render");return image;
}
void equal(const App& reference,const App& candidate){
  require(reference.frame()==candidate.frame(),"App frame equality");
  require(reference.scene()->stateHash()==candidate.scene()->stateHash(),"exact state equality");
  require(render(reference)==render(candidate),"full native RGB565 equality");
  require(reference.arenaUsed()==candidate.arenaUsed(),"arena equality");
}
class ContextProbe final:public Scene {
 public:
  uint64_t hash=14695981039346656037ull;unsigned calls=0;
  const SceneInfo& info()const override{static const SceneInfo value{};return value;}
  bool init(Arena&,uint32_t,unsigned)override{return true;}
  void update(const FrameContext& frame)override{
    hash=hashBytes(&frame.frame,sizeof(frame.frame),hash);hash=hashBytes(&frame.time_ms,sizeof(frame.time_ms),hash);
    hash=hashBytes(&frame.dt,sizeof(frame.dt),hash);hash=hashBytes(&frame.params.x,sizeof(frame.params.x),hash);
    hash=hashBytes(&frame.params.y,sizeof(frame.params.y),hash);hash=hashBytes(&frame.horizon_row,sizeof(frame.horizon_row),hash);++calls;
  }
  void renderSpan(int,int,int,uint16_t*,const RenderContext&)const override{}
  uint64_t stateHash()const override{return hash;}
};
void contextContract(display::NativeRows& worker){
  std::array<FrameContext,4> contexts{};
  for(unsigned i=0;i<4;++i)contexts[i]={uint32_t(0xfffffffeu+i),uint32_t(17u*i),.01f+float(i)*.02f,
    {float(i)/3.f,float(3u-i)/3.f},int16_t(i==0?-1:32+int(i)*32),i%2?&worker:nullptr};
  ContextProbe reference,candidate;candidate.updateBatch(nullptr,0);
  for(const auto& context:contexts)reference.update(context);
  candidate.updateBatch(contexts.data(),4);
  require(reference.calls==4&&candidate.calls==4&&reference.hash==candidate.hash,"default batch retains exact frame/time/dt/parameters/horizon contexts");
}
int main(){
  const char* ids[]={"stormglass-v2l","stormglass-v2l-reference","stormglass-v2l-visibility",
    "stormglass-v2m","stormglass-v2n","stormglass-v2n-interleaved","stormglass-v2n-grouped4","gate"};
  display::NativeRows worker;require(worker.begin(),"worker ready");
  contextContract(worker);
  unsigned comparisons=0;uint64_t ref_projects=0,batch_projects=0,steps=0;
  for(const char* id:ids)for(unsigned preset=0;preset<3;++preset)for(bool compute:{false,true}){
    std::vector<uint8_t> ma(kSceneArenaCapacity+64,0xa7),mb(ma.size(),0xa7);
    App reference(ma.data()+32,kSceneArenaCapacity),candidate(mb.data()+32,kSceneArenaCapacity);
    const int index=findScene(id);require(index>=0,"scene registered");
    require(reference.select(index,preset)&&candidate.select(index,preset),"App select");
    reference.setComputeExecutor(compute?&worker:nullptr);candidate.setComputeExecutor(compute?&worker:nullptr);
    equal(reference,candidate);
    const auto before=candidate.frame();const auto state=candidate.scene()->stateHash();
    require(candidate.stepBatch(0)==0&&candidate.stepBatch(5)==0,"zero/invalid batch refusal");
    require(candidate.frame()==before&&candidate.scene()->stateHash()==state,"refusal is no-op");
    for(unsigned group=0;group<64;++group){
      const unsigned count=1u+group%4u;const int horizon=group%3u==0?-1:group%3u==1?32:144;
      const float pace=group%3u==0?.5f:group%3u==1?0.f:1.f;
      const float eye=group%4u==0?.5f:group%4u==1?0.f:group%4u==2?1.f:.25f;
      reference.setParameters(pace,eye);candidate.setParameters(pace,eye);
      reference.setHorizonRow(horizon);candidate.setHorizonRow(horizon);
      if(group%11u==0){
        reference.setPaused(true);candidate.setPaused(true);reference.step();
        const auto n=projects();require(candidate.stepBatch(count)==0,"paused batch no steps");
        require(projects()==n,"paused batch no projection");equal(reference,candidate);
        reference.setPaused(false);candidate.setPaused(false);
      }
      const auto first=projects();for(unsigned i=0;i<count;++i)reference.step();const auto second=projects();
      require(candidate.stepBatch(count)==count,"batch consumes all requested steps");const auto third=projects();
      const bool voxel=std::strcmp(id,"gate")!=0;
      require(second-first==(voxel?count:0u),"reference projection count");
      require(third-second==(voxel?1u:0u),"one projection per nonempty voxel batch");
      ref_projects+=second-first;batch_projects+=third-second;steps+=count;
      equal(reference,candidate);++comparisons;
      for(unsigned i=0;i<32;++i)require(ma[i]==0xa7&&mb[i]==0xa7&&ma[ma.size()-1-i]==0xa7&&mb[mb.size()-1-i]==0xa7,"guarded arena");
    }
    std::printf("PASS scene=%s preset=%u compute=%u steps=%u batch_calls=64\n",id,preset,compute?1u:0u,reference.frame());
  }
  std::printf("PASS comparisons=%u total_fixed_steps=%llu projection_calls_reference=%llu batched=%llu; native software only, hardware NOT-RUN\n",comparisons,(unsigned long long)steps,(unsigned long long)ref_projects,(unsigned long long)batch_projects);
}
