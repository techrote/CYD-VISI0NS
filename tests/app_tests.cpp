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
void* operator new(std::size_t n) {++allocations;if(void* p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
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
}
}
int main() {
  try{arenas();lifecycle();input();std::cout<<"PASS app qualification checks="<<checks<<'\n';return 0;}
  catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
