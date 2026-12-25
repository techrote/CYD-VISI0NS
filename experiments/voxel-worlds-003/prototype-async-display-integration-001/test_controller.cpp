#include "controller.h"
#include "async_display_kernel/app.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>
using namespace visions;namespace ad=visions::async_display;namespace kernel=ad::kernel;
namespace async_display_kernel::population {Scene* makeDoubleIndexReferenceSlowInternal();}
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL controller line%d: %s\n",__LINE__,#x);std::abort();}}while(0)
namespace visions::async_display {struct TestProbe {static uint64_t hash(Session& s){return s.engine_.frontInfo(true).state_hash;}};}
struct Sink final:display::Sink {
 uint16_t* pending=nullptr;display::Rect r{};std::vector<uint16_t> pixels=std::vector<uint16_t>(76800),copy;
 bool active=false;unsigned submissions=0,waits=0,fail_wait=0;
 bool beginFrame()override{CHECK(!pending&&!active);active=true;return true;}
 bool prepare(display::Rect,uint16_t* p)override{CHECK(p!=pending);if(pending)CHECK(std::equal(copy.begin(),copy.end(),pending));return true;}
 bool submit(display::Rect rect,uint16_t* p)override{CHECK(active&&!pending);r=rect;pending=p;copy.assign(p,p+r.width*r.height);++submissions;return true;}
 bool wait()override{CHECK(active&&pending);CHECK(std::equal(copy.begin(),copy.end(),pending));for(int y=0;y<r.height;++y)std::copy(pending+y*r.width,pending+(y+1)*r.width,pixels.begin()+(r.y+y)*320+r.x);pending=nullptr;return ++waits!=fail_wait;}
 void endFrame()override{CHECK(active&&!pending);active=false;}
};
std::vector<uint16_t> image(const Scene& scene,const RenderContext& rc){std::vector<uint16_t> pixels(76800);for(int y=0;y<240;++y)scene.renderSpan(0,y,320,pixels.data()+y*320,rc);return pixels;}
struct Fixture {
 std::vector<uint8_t> primary=std::vector<uint8_t>(101376),oracle_memory=std::vector<uint8_t>(101376),private_memory=std::vector<uint8_t>(101376);
 std::vector<uint16_t> first=std::vector<uint16_t>(5120),second=std::vector<uint16_t>(5120);App app{primary.data(),primary.size()},oracle{oracle_memory.data(),oracle_memory.size()};
 ad::Session session;Sink sink;ad::Hooks hooks;std::unique_ptr<kernel::Scene> reference;kernel::Palette colors{};kernel::Parameters params{};int horizon=-1;unsigned steps=1,observed=0,free_count=0;uint64_t clock=0;
 void* back=nullptr;int fault=0;bool match=true;ad::Saved saved{};std::vector<ad::Stage> phases;
 Fixture(unsigned preset,unsigned n,int h,const char* scene="stormglass-v2m",SceneModel model=SceneModel::Default):steps(n),horizon(h){
  CHECK(app.select(findScene(scene),preset,0x11223344,model));app.setParameters(.13f,.87f);app.setPalette(7);CHECK(app.setHorizonRow(h));app.scene()->setHorizonRow(h,app.parameters());app.stepBatch(3);app.setPaused(true);app.setHud(false);
  saved.index=app.index();saved.preset=preset;saved.seed=app.seed();saved.model=model;saved.palette=7;saved.params=app.parameters();saved.horizon=int16_t(h);saved.paused=true;saved.hud=false;std::snprintf(saved.scene,sizeof(saved.scene),"%s",scene);
  CHECK(oracle.select(saved.index,preset,saved.seed,model));oracle.setParameters(.13f,.87f);oracle.setPalette(7);CHECK(oracle.setHorizonRow(h));oracle.scene()->setHorizonRow(h,oracle.parameters());
  reference.reset(kernel::population::makeDoubleIndexReferenceSlowInternal());kernel::Arena arena(private_memory.data(),private_memory.size());CHECK(reference->init(arena,0x414d4252,preset));params={.13f,.87f};reference->setHorizonRow(int16_t(h),params);std::copy(std::begin(app.palette().colors),std::end(app.palette().colors),colors.colors);
  hooks.context=this;
  hooks.drain=[](void* p){return static_cast<Fixture*>(p)->fault!=1;};
  hooks.allocate_back=[](void* p,size_t n)->void*{auto& f=*static_cast<Fixture*>(p);if(f.fault==2)return nullptr;return f.back=std::malloc(n);};
  hooks.free_back=[](void* p,void* memory){auto& f=*static_cast<Fixture*>(p);CHECK(!f.session.active());CHECK(memory==f.back);std::free(memory);f.back=nullptr;++f.free_count;};
  hooks.observe=[](void* p,ad::Stage s){auto& f=*static_cast<Fixture*>(p);f.phases.push_back(s);return !(f.fault==3&&s==ad::Stage::Released)&&!(f.fault==4&&s==ad::Stage::EngineStarted);};
  hooks.sample=[](void* p,unsigned i,const ad::Metric& m){auto& f=*static_cast<Fixture*>(p);CHECK(!f.app.scene());CHECK(i==f.observed);++f.observed;
   if(f.fault==5)return false;
   CHECK(m.frame.completed&&m.frame.promoted&&m.frame.presented_sequence==i&&m.frame.presented_scene_frame==i*f.steps&&m.frame.prepared_scene_frame==(i+1)*f.steps);
   CHECK(m.owner_cycle_us>=m.frame.pipeline.present_us&&m.advance_outside_present_us<=m.owner_cycle_us);CHECK((i==0)==(m.display_interval_us==0));
   if(f.match){std::vector<uint16_t> expected(76800);kernel::RenderContext rc{f.colors,f.params,int16_t(f.horizon)};for(int y=0;y<240;++y)f.reference->renderSpan(0,y,320,expected.data()+y*320,rc);CHECK(expected==f.sink.pixels);
    for(unsigned n=0;n<f.steps;++n){kernel::FrameContext frame;frame.params=f.params;frame.horizon_row=int16_t(f.horizon);f.reference->update(frame);}CHECK(ad::TestProbe::hash(f.session)==f.reference->stateHash());}
   return true;
  };
  hooks.yield_frame=[](void*){};hooks.idle_grace=[](void*){};hooks.invalidate=[](void*){};
  hooks.restore=[](void* p,App& app,const ad::Saved& saved){auto& f=*static_cast<Fixture*>(p);return f.fault!=6&&ad::restore(app,saved,nullptr);};
  hooks.stop_session=[](void* p,ad::Session& session){return static_cast<Fixture*>(p)->fault!=7&&session.stop();};
 }
 ad::Result run(unsigned count=8){ad::Request req{17,count,steps};return ad::run(app,primary.data(),primary.size(),nullptr,session,sink,first.data(),second.data(),first.size(),req,hooks,{[](void* p){return ++static_cast<Fixture*>(p)->clock;},this});}
 void restored(){CHECK(app.healthy()&&app.frame()==0&&app.paused()&&!app.hud());CHECK(app.parameters().x==.13f&&app.parameters().y==.87f&&app.paletteIndex()==7&&app.model()==saved.model&&app.horizonRow()==saved.horizon);CHECK(app.scene()->stateHash()==oracle.scene()->stateHash());CHECK(image(*app.scene(),app.renderContext())==image(*oracle.scene(),oracle.renderContext()));}
};
int main(){
 std::setvbuf(stdout,nullptr,_IONBF,0);unsigned cases=0,frames=0;
 for(unsigned preset=0;preset<3;++preset)for(unsigned steps:{1u,4u})for(int horizon:{-1,144})for(unsigned count:{1u,8u}){Fixture f(preset,steps,horizon);const auto r=f.run(count);CHECK(r.pass&&r.stopped&&r.restored&&!r.arena_quarantined);CHECK(r.last_displayed_frame==(count-1)*steps&&r.final_prepared_frame==count*steps);CHECK(r.actor.completed_contexts==count*steps&&f.free_count==1&&!f.back);f.restored();++cases;frames+=count;}
 for(const auto model:{SceneModel::Default,SceneModel::Float}){Fixture f(0,1,-1,"morphogen",model);CHECK(f.run(1).pass);f.restored();++cases;++frames;}
 {Fixture f(0,1,80,"fluid",SceneModel::FirstOrder);CHECK(f.run(1).pass);f.restored();++cases;++frames;}
 for(int fault=1;fault<=7;++fault){Fixture f(0,1,-1);f.fault=fault;const auto generation=f.app.generation();const auto r=f.run(2);CHECK(!r.pass);
  if(fault==1){CHECK(!r.released&&f.app.generation()==generation&&f.app.frame()==3);}
  else if(fault==6){CHECK(r.stopped&&!r.restored&&!f.app.scene()&&!f.back);}
  else if(fault==7){CHECK(r.arena_quarantined&&!r.restored&&!r.stopped&&f.session.active()&&f.back&&f.free_count==0&&!f.app.scene());CHECK(f.session.stop());std::free(f.back);f.back=nullptr;CHECK(ad::restore(f.app,r.saved,nullptr));f.restored();}
  else {CHECK(r.restored&&r.stopped&&!r.arena_quarantined);f.restored();}
 }
 {Fixture f(0,1,-1);f.sink.fail_wait=15;f.match=false;const auto r=f.run(2);CHECK(!r.pass&&r.restored&&r.stopped&&r.outcome==std::string_view("present-or-advance"));f.restored();}
 ad::Request out;bool recognized=false;for(auto text:{"@7 asyncdisplay 1 1","@4294967295 asyncdisplay 128 4","asyncdisplay 16 1"})CHECK(ad::parse(text,out,recognized)&&recognized);
 for(auto text:{"@7 asyncdisplay 0 1","@7 asyncdisplay 129 1","@7 asyncdisplay 1 2","@4294967296 asyncdisplay 1 1","@7 asyncdisplay 1 1 extra","@7 asyncdisplay 99999999999999999999999 4"})CHECK(!ad::parse(text,out,recognized)&&recognized);
 CHECK(!ad::parse("@7 status",out,recognized)&&!recognized);
 std::printf("PASS portable finite controller cases=%u exact_display_frames=%u restored_native_frames=%u;3presets/N1,4/horizonsauto,144/modelrestores/8failurebranches/parserbounds/quarantine-retention. Hardware NOT RUN\n",cases,frames,cases);
}
