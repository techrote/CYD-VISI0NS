// Independent public-API oracle. Both sides use candidate scene code; only
// the reference calls ordinary sequential App::step(). No scheduler is copied.
#include "visions/app.h"
#include "visions/display/native_rows.h"
#include <array>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <vector>
namespace visions::population {
uint64_t gBatchProjectionCallsL=0,gBatchProjectionCallsM=0,gBatchProjectionCallsN=0;
}
using namespace visions;
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"FAIL all-scene batch line %d: %s\n",__LINE__,#x);std::abort();} } while(0)
void equal(const App& a,const App& b) {
  CHECK(a.frame()==b.frame() && a.arenaUsed()==b.arenaUsed());
  const auto sa=a.scene()->stateHash(),sb=b.scene()->stateHash();CHECK(sa==sb);
  std::array<uint16_t,kWidth> pa{},pb{};
  const auto ca=a.renderContext(),cb=b.renderContext();
  for(int y=0;y<kHeight;++y){
    a.scene()->renderSpan(0,y,kWidth,pa.data(),ca);
    b.scene()->renderSpan(0,y,kWidth,pb.data(),cb);CHECK(pa==pb);
  }
  CHECK(a.scene()->stateHash()==sa && b.scene()->stateHash()==sb);
}
class ContextProbe final:public Scene {
 public:
  std::array<FrameContext,4> observed{};unsigned count=0;
  const SceneInfo& info()const override{static const SceneInfo value{};return value;}
  bool init(Arena&,uint32_t,unsigned)override{return true;}
  void update(const FrameContext& f)override{CHECK(count<observed.size());observed[count++]=f;}
  void renderSpan(int,int,int,uint16_t*,const RenderContext&)const override{}
  uint64_t stateHash()const override{return count;}
};
void contextContract(display::NativeRows& worker) {
  std::array<FrameContext,4> f{};
  for(unsigned i=0;i<4;++i)f[i]={uint32_t(UINT_MAX-1u+i),17u*i,.01f+.02f*i,
    {float(i)/3.f,float(3-i)/3.f},int16_t(i?int(i)*32:-1),i%2?&worker:nullptr};
  ContextProbe probe;probe.updateBatch(nullptr,0);CHECK(probe.count==0);
  probe.updateBatch(f.data(),4);CHECK(probe.count==4);
  for(unsigned i=0;i<4;++i){const auto& a=f[i];const auto& b=probe.observed[i];
    CHECK(a.frame==b.frame&&a.time_ms==b.time_ms&&a.dt==b.dt&&a.params.x==b.params.x&&
      a.params.y==b.params.y&&a.horizon_row==b.horizon_row&&a.compute==b.compute);}
}
int main() {
  App empty(nullptr,0);CHECK(empty.stepBatch(0)==0&&empty.stepBatch(4)==0);
  display::NativeRows worker;CHECK(worker.begin());contextContract(worker);
  unsigned comparisons=0;
  for(size_t i=0;i<sceneCount();++i){
    std::vector<uint8_t> ma(kSceneArenaCapacity+64,0xa7),mb(ma.size(),0xa7);
    App reference(ma.data()+32,kSceneArenaCapacity),candidate(mb.data()+32,kSceneArenaCapacity);
    CHECK(reference.select(i,0)&&candidate.select(i,0));
    reference.setParameters(.27f,.83f);candidate.setParameters(.27f,.83f);
    reference.setHud(false);candidate.setHud(false);equal(reference,candidate);++comparisons;
    const auto hash=candidate.scene()->stateHash();
    CHECK(candidate.stepBatch(0)==0&&candidate.stepBatch(5)==0&&candidate.stepBatch(UINT_MAX)==0);
    CHECK(candidate.frame()==0&&candidate.scene()->stateHash()==hash);
    for(unsigned count:{1u,3u,2u,4u}){
      for(unsigned j=0;j<count;++j)reference.step();CHECK(candidate.stepBatch(count)==count);
      equal(reference,candidate);++comparisons;
    }
    reference.setPaused(true);candidate.setPaused(true);reference.step();
    CHECK(candidate.stepBatch(4)==0);equal(reference,candidate);++comparisons;
    for(unsigned j=0;j<32;++j)CHECK(ma[j]==0xa7&&mb[j]==0xa7&&ma[ma.size()-1-j]==0xa7&&mb[mb.size()-1-j]==0xa7);
    std::printf("PASS all-scene id=%s frame=%u full-image/state/context/default-fallback\n",sceneInfo(i).id,candidate.frame());
    candidate.release();CHECK(candidate.stepBatch(1)==0);
  }
  std::printf("PASS scenes=%zu full-image/state comparisons=%u; source software only; hardware NOT-RUN\n",sceneCount(),comparisons);
}
