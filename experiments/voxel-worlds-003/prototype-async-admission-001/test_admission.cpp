#include "probe.h"
#include <array>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <string>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL line%d: %s\n",__LINE__,#x);std::abort();}}while(0)
using namespace visions;
namespace aa=visions::async_admission;
struct State {
  std::vector<aa::Stage> stages;void* back=nullptr;bool alloc_fail=false,drain_fail=false,restore_fail=false;
  int observe_fail=-1;unsigned allocs=0,frees=0,invalidations=0,graces=0;
  App* app=nullptr;
};
aa::Hooks hooks(State& s) {
  aa::Hooks h;h.context=&s;
  h.drain_display_and_uart=[](void* p){return !static_cast<State*>(p)->drain_fail;};
  h.allocate_back=[](void* p,size_t n)->void*{auto& s=*static_cast<State*>(p);CHECK(!s.app->scene());++s.allocs;CHECK(n==76800);return s.alloc_fail?nullptr:s.back=std::malloc(n);};
  h.free_back=[](void* p,void* memory){auto& s=*static_cast<State*>(p);CHECK(!s.app->scene());CHECK(memory==s.back);++s.frees;std::free(memory);s.back=nullptr;};
  h.observe=[](void* p,aa::Stage stage){auto& s=*static_cast<State*>(p);s.stages.push_back(stage);return int(stage)!=s.observe_fail;};
  h.idle_grace=[](void* p){++static_cast<State*>(p)->graces;};
  h.invalidate=[](void* p){++static_cast<State*>(p)->invalidations;};
  h.restore=[](void* p,App& app,const aa::Saved& saved){return !static_cast<State*>(p)->restore_fail&&aa::restore(app,saved,nullptr);};return h;
}
void sameFrame(const App& a,const App& b) {
  CHECK(a.scene()&&b.scene());CHECK(a.scene()->stateHash()==b.scene()->stateHash());
  std::array<uint16_t,320> x{},y{};auto ca=a.renderContext(),cb=b.renderContext();
  for(int row=0;row<240;++row){a.scene()->renderSpan(0,row,320,x.data(),ca);b.scene()->renderSpan(0,row,320,y.data(),cb);CHECK(x==y);}
}
void independentOracle(App& app,const aa::Saved& s){
  CHECK(app.setHorizonRow(-1));CHECK(app.select(s.index,s.preset,s.seed,s.model));
  app.setParameters(s.params.x,s.params.y);app.setPalette(s.palette);
  CHECK(app.setHorizonRow(s.horizon));app.scene()->setHorizonRow(s.horizon,app.parameters());
  app.setPaused(s.paused);app.setHud(s.hud);
}
struct Fake final:aa::Driver {
  std::string failure;bool live=false;unsigned calls=0;void* primary=nullptr;aa::EngineInfo job{};
  bool begin(void* p,void*)override{++calls;primary=p;std::memset(p,0xe5,aa::kPrimaryBytes);live=failure!="begin";return live;}
  bool submit()override{++calls;return failure!="submit";}
  bool wait()override{++calls;return failure!="wait";}
  bool promote()override{++calls;return failure!="promote";}
  bool drain()override{++calls;return failure!="drain";}
  bool stop()override{++calls;if(failure=="stop")return false;live=false;return true;}
  bool active()const override{return live;}
  aa::EngineInfo info()const override{return {1,1,3,1,1,3,0,0,false,true,false,false};}
  aa::Sizes sizes()const override{return {};}
};
void prepare(App& app,int index,unsigned preset,Parameters params,int horizon,unsigned palette) {
  CHECK(app.select(index,preset,0x1234u+preset));app.setParameters(params.x,params.y);CHECK(app.setHorizonRow(horizon));
  app.scene()->setHorizonRow(horizon,app.parameters());app.setPalette(palette);app.setPaused(false);app.stepBatch(3);
  app.setPaused(preset%2==0);app.setHud(preset%2!=0);
}
int main(){
  uint32_t req=77;bool recognized=false;
  for(const auto* text:{"asyncprobe 1","@0 asyncprobe 1","@4294967295 asyncprobe 1","\t@12\tasyncprobe 1 "}){CHECK(aa::parse(text,req,recognized)&&recognized);}
  for(const auto* text:{"asyncprobe 0","asyncprobe 2","asyncprobe 1 x","@4294967296 asyncprobe 1","@-1 asyncprobe 1","@ asyncprobe 1","asyncprobe","asyncprobe 1 x y z"}){CHECK(!aa::parse(text,req,recognized)&&recognized);}
  CHECK(!aa::parse("@2 status",req,recognized)&&!recognized);
  unsigned exact=0;
  for(const char* id:{"stormglass-v2l","stormglass-v2m","stormglass-v2n-interleaved","gate","amber003-cache","amber003-math","amber003-worker"}) {
    const int index=findScene(id);CHECK(index>=0);
    for(unsigned preset=0;preset<3;++preset)for(unsigned setting=0;setting<3;++setting){
      std::vector<uint8_t> storage(kSceneArenaCapacity),other(kSceneArenaCapacity);App app(storage.data(),storage.size()),oracle(other.data(),other.size());
      const Parameters params{setting==0?0.09f:setting==1?0.5f:0.93f,setting==0?0.88f:setting==1?0.5f:0.16f};
      const int horizon=setting==0?-1:setting==1?32:144;prepare(app,index,preset,params,horizon,(preset+setting)%8);
      State state;state.app=&app;auto h=hooks(state);auto result=aa::run(app,storage.data(),storage.size(),nullptr,aa::targetDriver(),h);
      CHECK(result.pass&&result.restored&&result.stopped&&!result.arena_owned&&result.saved.prior_step==3);
      CHECK(state.allocs==1&&state.frees==1&&!state.back&&state.invalidations==1&&state.graces==1&&state.stages.size()==9);
      independentOracle(oracle,result.saved);CHECK(app.frame()==0&&app.horizonRow()==horizon&&app.paused()==result.saved.paused&&app.hud()==result.saved.hud);
      CHECK(app.parameters().x==params.x&&app.parameters().y==params.y&&app.paletteIndex()==result.saved.palette);
      sameFrame(app,oracle);++exact;
    }
  }
  for(const char* id:{"morphogen","fluid"})for(int horizon:{-1,144}){
    std::vector<uint8_t> storage(kSceneArenaCapacity),other(kSceneArenaCapacity);App app(storage.data(),storage.size()),oracle(other.data(),other.size());
    const auto model=std::strcmp(id,"morphogen")==0?SceneModel::Float:SceneModel::FirstOrder;
    CHECK(app.select(findScene(id),1,0x12345678,model));app.setParameters(.17f,.83f);app.setPalette(6);CHECK(app.setHorizonRow(horizon));app.stepBatch(3);app.setPaused(true);app.setHud(true);
    State state;state.app=&app;auto result=aa::run(app,storage.data(),storage.size(),nullptr,aa::targetDriver(),hooks(state));
    CHECK(result.pass&&app.model()==model&&app.paused()&&app.hud());independentOracle(oracle,result.saved);sameFrame(app,oracle);++exact;
  }
  unsigned rejected=0;
  for(const char* failure:{"begin","submit","wait","promote","drain","back","initial","restore","observe-released","observe-started","stop"}) {
    std::vector<uint8_t> storage(kSceneArenaCapacity),other(kSceneArenaCapacity);App app(storage.data(),storage.size()),oracle(other.data(),other.size());
    prepare(app,findScene("stormglass-v2m"),2,{.17f,.83f},-1,7);const auto original=app.scene()->stateHash();
    State state;state.app=&app;Fake driver;driver.failure=failure;
    state.alloc_fail=driver.failure=="back";state.drain_fail=driver.failure=="initial";state.restore_fail=driver.failure=="restore";
    if(driver.failure=="observe-released")state.observe_fail=int(aa::Stage::Released);
    if(driver.failure=="observe-started")state.observe_fail=int(aa::Stage::EngineStarted);
    auto result=aa::run(app,storage.data(),storage.size(),nullptr,driver,hooks(state));CHECK(!result.pass);
    if(driver.failure=="initial"){CHECK(!result.released&&app.scene()->stateHash()==original&&state.allocs==0);}
    else if(driver.failure=="stop"){
      CHECK(result.arena_owned&&!result.restored&&!app.scene()&&state.back&&state.frees==0&&state.invalidations==0);
      driver.failure.clear();CHECK(driver.stop());std::free(state.back);state.back=nullptr;CHECK(aa::restore(app,result.saved,nullptr));
    }else if(driver.failure=="restore"){CHECK(!result.restored&&!app.scene()&&app.paused()&&state.frees==1&&state.invalidations==1);}
    else {CHECK(result.restored&&app.frame()==0&&state.frees==unsigned(result.back_allocated));independentOracle(oracle,result.saved);sameFrame(app,oracle);}
    CHECK(!state.back);++rejected;
  }
  std::printf("PASS real split Engine lifecycle + exact synchronous frame0 restore: %u full native frames; %u failure/cleanup branches; bounded parser; no hardware/FPS/admission claim\n",exact,rejected);
}
