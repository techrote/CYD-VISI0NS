#include "visions/app.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <new>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

static std::atomic<size_t> allocations{0};
static std::atomic<bool> fail_next_allocation{false};
void* operator new(std::size_t n) {++allocations;if(fail_next_allocation.exchange(false))throw std::bad_alloc();if(void* p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void* operator new[](std::size_t n){return ::operator new(n);}
void* operator new(std::size_t n,const std::nothrow_t&)noexcept{try{return ::operator new(n);}catch(...){return nullptr;}}
void* operator new[](std::size_t n,const std::nothrow_t&)noexcept{try{return ::operator new[](n);}catch(...){return nullptr;}}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete[](void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}
void operator delete[](void* p,std::size_t)noexcept{std::free(p);}
void operator delete(void* p,const std::nothrow_t&)noexcept{std::free(p);}
void operator delete[](void* p,const std::nothrow_t&)noexcept{std::free(p);}

using namespace visions;
namespace {
size_t checks=0;
void require(bool condition,const char* what){++checks;if(!condition)throw std::runtime_error(what);}
uint64_t render(const App& app) {
  std::array<uint16_t,kWidth> row{},pieces{};uint64_t hash=14695981039346656037ull;
  const auto r=app.renderContext();const auto before=app.scene()->stateHash();
  for(int y=0;y<kHeight;++y) {
    app.scene()->renderSpan(0,y,kWidth,row.data(),r);
    for(int x=0;x<kWidth;x+=17)app.scene()->renderSpan(x,y,std::min(17,kWidth-x),pieces.data()+x,r);
    require(row==pieces,"span partition changes pixels");
    hash=hashBytes(row.data(),row.size()*2,hash);
  }
  require(before==app.scene()->stateHash(),"render mutates simulation");return hash;
}
void arenas() {
  std::array<uint8_t,128> bytes{};Arena a(bytes.data()+1,127);
  const auto* first=a.array<uint32_t>(7);require(first&&reinterpret_cast<uintptr_t>(first)%alignof(uint32_t)==0,"arena alignment");
  require(a.array<uint8_t>(1000)==nullptr&&a.failed(),"arena exhaustion");a.reset();
  require(a.used()==0&&!a.failed(),"arena reset");require(!a.allocate(1,3),"invalid alignment");a.reset();
  require(!a.array<uint64_t>(SIZE_MAX),"arena multiplication overflow");
  Arena empty(nullptr,0);require(!empty.array<int>(1),"null arena");
}
void lifecycle() {
  std::vector<uint8_t> memory(kSceneArenaCapacity);
  App app(memory.data(),memory.size());std::set<std::string> ids;std::set<uint64_t> images;
  require(sceneCount()>=12,"substantial scene portfolio");
  for(size_t i=0;i<sceneCount();++i) {
    const auto& meta=sceneInfo(i);require(ids.insert(meta.id).second,"duplicate scene ID");
    require(meta.state_bytes<=kSceneArenaCapacity,"budget too large");require(findScene(meta.id)==static_cast<int>(i),"scene lookup");
    if(app.scene()) {
      const auto* previous=app.scene();const auto state=previous->stateHash();const auto generation=app.generation();
      const auto used=app.arenaUsed();
      fail_next_allocation=true;
      require(!app.select(i),"failed scene object allocation accepted");
      require(!fail_next_allocation.load(),"factory allocation failure was exercised");
      require(app.scene()==previous&&app.generation()==generation&&app.arenaUsed()==used&&app.scene()->stateHash()==state,
              "object allocation failure damaged active scene");
    }
    for(unsigned p=0;p<kPresetCount;++p) {
      require(app.select(i,p,23063),"scene admission");require(app.arenaUsed()<=meta.state_bytes,"declared memory budget");
      const size_t start=allocations.load();for(unsigned n=0;n<90;++n)app.step();
      const uint64_t state=app.scene()->stateHash();const uint64_t pixels=render(app);
      require(allocations.load()==start,"per-frame allocation");images.insert(pixels);
      require(app.select(i,p,23063),"scene reinitialization");for(unsigned n=0;n<90;++n)app.step();
      require(state==app.scene()->stateHash(),"fixed-seed state replay");require(pixels==render(app),"fixed-seed frame replay");
      app.setParameters(0,0);for(unsigned n=0;n<4;++n)app.step();render(app);
      app.setParameters(1,1);for(unsigned n=0;n<4;++n)app.step();render(app);
      app.setPaused(true);const auto f=app.frame();const auto h=app.scene()->stateHash();app.step();
      require(f==app.frame()&&h==app.scene()->stateHash(),"pause changes simulation");app.setPaused(false);
    }
    std::cout<<"PASS "<<meta.id<<" presets=3 arena_budget="<<meta.state_bytes<<'\n';
  }
  require(images.size()>=sceneCount(),"portfolio lacks image diversity");
  const auto* previous=app.scene();require(!app.select(sceneCount()+1),"invalid scene accepted");require(app.scene()==previous,"invalid selection loses old scene");
  require(!app.select(0,kPresetCount),"invalid preset accepted");require(app.scene()==previous,"invalid preset loses old scene");
  app.setParameters(-10,2);require(app.parameters().x==0&&app.parameters().y==1,"parameter clipping");
  app.setParameters(std::numeric_limits<float>::quiet_NaN(),0);require(app.parameters().y==1,"nonfinite parameter accepted");
  std::array<uint8_t,1> tiny{};App limited(tiny.data(),tiny.size());
  for(size_t i=0;i<sceneCount();++i)if(sceneInfo(i).state_bytes>tiny.size())require(!limited.select(i),"over-budget scene accepted");
  // Exercise failure after admission: an exactly budgeted but deliberately
  // unaligned arena needs an extra byte for GATE's uint16_t planes. The old
  // scene must be released coherently; its reused storage cannot remain live.
  const int gate=findScene("gate");require(gate>=0,"gate registry for alignment-failure cohort");
  const auto gate_budget=sceneInfo(static_cast<size_t>(gate)).state_bytes;
  std::vector<uint8_t> unaligned(gate_budget+1);
  App failed_init(unaligned.data()+1,gate_budget);
  require(failed_init.select(0),"small scene admitted before init failure");
  require(!failed_init.select(static_cast<size_t>(gate))&&!failed_init.scene()&&failed_init.arenaUsed()==0,
          "init failure did not leave coherent empty scene");
  failed_init.step();require(failed_init.select(0),"scene recovery after initialization failure");
}
void input() {
  std::vector<uint8_t> memory(kSceneArenaCapacity);App app(memory.data(),memory.size());require(app.select(0),"input app init");
  app.input({true,true,100,100,10});app.input({false,false,0,0,40});require(!app.hud(),"invalid touch treated as release");
  app.input({true,false,100,100,100});require(app.hud(),"tap does not reveal HUD");
  const size_t before=app.index();app.input({true,true,300,15,200});app.input({true,false,300,15,250});require(app.index()==(before+1)%sceneCount(),"next button");
  app.input({true,true,100,100,300});app.input({true,true,250,160,400});app.input({true,false,250,160,450});
  require(app.parameters().x>0.7f&&app.parameters().y<0.4f,"drag parameter mapping");
  app.input({true,true,100,100,500});app.input({true,false,100,100,1200});require(app.paused(),"long press pause");
  app.setPalette(100);require(app.paletteIndex()<kPaletteCount,"palette bounds");
  app.setHud(true);std::array<uint16_t,320> row{};app.overlaySpan(0,0,320,row.data());require(row.front()!=0,"HUD rendering");
  auto tap=[&](int x,int y,int dx=0,int dy=0) {
    app.input({true,true,x,y,1300});
    app.input({true,true,x+dx,y+dy,1340});
    app.input({true,false,0,0,1390});
  };
  tap(63,43);require(app.index()==before,"expanded previous corner");
  tap(256,43);require(app.index()==before+1,"expanded next corner");
  tap(64,43);require(app.preset()==1,"preset left boundary");
  tap(255,43);require(app.preset()==2,"preset right boundary");
  const unsigned palette=app.paletteIndex();
  tap(79,196,8,6);require(app.paletteIndex()==(palette+1)%kPaletteCount,"wobbly palette tap");
  tap(35,180,0,20);require(app.paletteIndex()==(palette+2)%kPaletteCount,"raised palette and vertical drift");
  tap(35,180,0,21);require(app.paletteIndex()==(palette+2)%kPaletteCount,"vertical swipe cancelled");
  tap(35,179);require(!app.hud(),"viewport above footer");app.setHud(true);
  const bool paused=app.paused();
  tap(80,180);require(app.paused()!=paused,"expanded pause hit");
  const auto params=app.parameters();
  tap(159,232,15);require(app.paused()!=paused && app.parameters().x==params.x,"button swipe cancelled");
  tap(120,196,50);require(app.paused()!=paused && app.parameters().x>0.5f,"footer extension drag");
  tap(120,35,-50);require(app.preset()==2 && app.parameters().x<0.3f,"header extension drag");
  app.setPaused(false);app.step();tap(160,180);require(app.frame()==0,"expanded reset hit");
  tap(240,180);require(!app.hud(),"expanded hide hit");
  app.input({true,true,40,20,1500});app.input({true,true,50,20,1550});
  app.input({true,false,0,0,1600});require(!app.hud()&&app.parameters().x<0.2f,"hidden HUD drag");
  app.setHud(true);
  for(int y=0;y<kHeight;++y) {
    row.fill(0);app.overlaySpan(0,y,320,row.data());
    if(y<22 || y>=227) require(row.front()!=0,"thin HUD band");
    else for(auto pixel:row) require(pixel==0,"overlay overwrote scene in expanded tap area");
  }
}
void horizonControls() {
  require(findScene("voxel")>=0&&findScene("voxelworld")>=0&&findScene("tidelock")>=0&&
          findScene("squallglass")>=0&&findScene("canopy")>=0&&findScene("riftvoxel")>=0&&
          findScene("solarflux")>=0&&findScene("saltglass")>=0&&findScene("stormglass")>=0&&
          findScene("verdantsink")>=0&&findScene("citadelpass")>=0&&
          findScene("stormglass-v2a")>=0&&findScene("stormglass-v2b")>=0&&
          findScene("renaissance")>=0&&findScene("expedition")>=0,
          "all camera scenes registered");
  const char* const camera_scenes[]={"voxel","voxelworld","tidelock","squallglass","canopy","riftvoxel",
      "solarflux","saltglass","stormglass","verdantsink","citadelpass","stormglass-v2a","stormglass-v2b",
      "renaissance","expedition"};
  for(const char* id:camera_scenes) {
    std::vector<uint8_t> memory_a(kSceneArenaCapacity),memory_b(kSceneArenaCapacity);
    App low(memory_a.data(),memory_a.size()),high(memory_b.data(),memory_b.size());
    require(low.setHorizonRow(48)&&high.setHorizonRow(128),"valid horizon rows accepted before scene selection");
    require(!low.setHorizonRow(31)&&!high.setHorizonRow(145),"out-of-range horizon row rejected");
    require(low.horizonRow()==48&&high.horizonRow()==128,"invalid horizon setting leaves prior row unchanged");
    const size_t index=static_cast<size_t>(findScene(id));
    require(low.select(index,1,23063)&&high.select(index,1,23063),"camera scene admits with horizon preset");
    for(unsigned n=0;n<4;++n){low.step();high.step();}
    low.setPaused(true);high.setPaused(true);
    const uint32_t low_frame=low.frame(),high_frame=high.frame();
    const uint64_t before_low=render(low),before_high=render(high);
    require(before_low!=before_high,"live horizon changes camera scene framing");
    require(low.setHorizonRow(32)&&high.setHorizonRow(144),"paused horizon changes accepted");
    require(low.frame()==low_frame&&high.frame()==high_frame,"paused horizon update does not advance simulation");
    const uint64_t after_low=render(low),after_high=render(high);
    require(after_low!=before_low&&after_high!=before_high&&after_low!=after_high,
            "paused horizon update immediately reprojects view");
  }
  std::vector<uint8_t> memory_a(kSceneArenaCapacity),memory_b(kSceneArenaCapacity);
  App automatic(memory_a.data(),memory_a.size()),ignored(memory_b.data(),memory_b.size());
  require(automatic.select(static_cast<size_t>(findScene("gate")),0,23063)&&
          ignored.select(static_cast<size_t>(findScene("gate")),0,23063),"2D scene admission");
  for(unsigned n=0;n<4;++n){automatic.step();ignored.step();}
  require(ignored.setHorizonRow(32),"horizon command accepted on scene without a horizon");
  require(render(automatic)==render(ignored),"2D scene ignores horizon control");
}
void models() {
  std::vector<uint8_t> memory(kSceneArenaCapacity);App app(memory.data(),memory.size());
  const auto morph=static_cast<size_t>(findScene("morphogen"));
  for(unsigned preset=0;preset<kPresetCount;++preset) {
    require(app.select(morph,preset,23063,SceneModel::Float),"FP32 model admission");
    require(app.model()==SceneModel::Float&&std::strcmp(app.modelName(),"float")==0,"FP32 model identity");
    require(app.arenaUsed()==sceneInfo(morph).state_bytes&&!app.scene()->supportsParallelUpdate(),"FP32 model memory and serial contract");
    app.setParameters(.25f,.75f);for(unsigned step=0;step<80;++step)app.step();
    const auto state=app.scene()->stateHash();const auto pixels=render(app);
    const auto* previous=app.scene();
    require(!app.select(0,0,0,SceneModel::Float)&&app.scene()==previous&&state==app.scene()->stateHash(),"unsupported model damaged scene");
    require(!app.select(morph,preset,23063,static_cast<SceneModel>(255))&&app.scene()==previous,"invalid model accepted");
    require(app.action(Action::Reset)&&app.model()==SceneModel::Float,"reset lost model");
    app.setParameters(.25f,.75f);for(unsigned step=0;step<80;++step)app.step();
    require(state==app.scene()->stateHash()&&pixels==render(app),"FP32 App replay");
    require(app.action(Action::Preset)&&app.model()==SceneModel::Float,"preset lost model");
    app.setParameters(.25f,.75f);
    require(app.action(Action::Model)&&app.model()==SceneModel::Default&&app.scene()->supportsParallelUpdate(),"Q15 model toggle");
    require(app.parameters().x==.25f&&app.parameters().y==.75f,"model toggle lost coefficients");
    require(std::strcmp(app.modelName(),"q15")==0,"Q15 model identity");
    require(app.action(Action::Model)&&app.model()==SceneModel::Float,"FP32 model toggle");
    require(app.action(Action::Next)&&app.model()==SceneModel::Default&&std::strcmp(app.modelName(),"default")==0,"model leaked to next scene");
  }
  const auto fluid=static_cast<size_t>(findScene("fluid"));
  for(unsigned preset=0;preset<kPresetCount;++preset) {
    require(app.select(fluid,preset,23063,SceneModel::FirstOrder),"first-order fluid admission");
    require(app.model()==SceneModel::FirstOrder&&std::strcmp(app.modelName(),"first-order")==0,"first-order identity");
    require(app.arenaUsed()==79872,"fluid alternative memory budget");
    app.setParameters(.25f,.75f);for(unsigned step=0;step<80;++step)app.step();
    const auto state=app.scene()->stateHash();const auto pixels=render(app);const auto* previous=app.scene();
    require(!app.select(fluid,preset,23063,SceneModel::Float)&&app.scene()==previous,"chemical model admitted for fluid");
    require(!app.select(morph,preset,23063,SceneModel::FirstOrder)&&app.scene()==previous,"fluid model admitted for chemistry");
    require(app.action(Action::Reset)&&app.model()==SceneModel::FirstOrder,"fluid reset lost model");
    app.setParameters(.25f,.75f);for(unsigned step=0;step<80;++step)app.step();
    require(state==app.scene()->stateHash()&&pixels==render(app),"first-order App replay");
    require(app.action(Action::Preset)&&app.model()==SceneModel::FirstOrder,"fluid preset lost model");
    app.setParameters(.25f,.75f);
    require(app.action(Action::Model)&&app.model()==SceneModel::Default&&std::strcmp(app.modelName(),"maccormack")==0,"corrected dye toggle");
    require(app.parameters().x==.25f&&app.parameters().y==.75f,"fluid toggle lost controls");
    require(app.action(Action::Next)&&app.model()==SceneModel::Default&&std::strcmp(app.modelName(),"default")==0,"fluid model leaked to next scene");
  }
}
}
void lanternSteering() {
  const int index=findScene("stormglass-v2l");
  if(index<0)return;
  std::vector<uint8_t> memory(kSceneArenaCapacity);
  App app(memory.data(),memory.size());
  auto drive=[&](int dx,bool batch,bool cancel) {
    require(app.select(index),"lantern init");
    app.input({true,true,150,105,10});
    app.input({true,true,150+dx,106,90});
    auto advance=[&]() {
      for(int i=0;i<3;++i) {
        if(batch)app.stepBatch(4);
        else for(int j=0;j<4;++j)app.step();
      }
    };
    advance();
    require(app.parameters().x==.5f && app.parameters().y==.5f,"drag changed pace or eye");
    const auto held=render(app);
    if(cancel)app.cancelInput();
    else app.input({true,false,150+dx,106,120});
    advance();
    return std::make_pair(held,render(app));
  };
  const auto left=drive(-110,false,false),right=drive(110,true,false),center=drive(0,true,true);
  require(left.first!=right.first && left.first!=center.first && right.first!=center.first,"turn directions");
  require(left.second==center.second && right.second==center.second,"release to center");
  require(left==drive(-110,true,true),"batch and cancellation");
  require(center==drive(6,false,true),"wobble");
}
int main() {
  try{lanternSteering();arenas();lifecycle();input();horizonControls();models();std::cout<<"PASS app qualification checks="<<checks<<'\n';return 0;}
  catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
