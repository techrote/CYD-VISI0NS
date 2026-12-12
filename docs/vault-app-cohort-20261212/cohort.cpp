#include "visions/app.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace visions;
using Clock=std::chrono::steady_clock;
static void require(bool pass){if(!pass)std::abort();}
static double ms(Clock::duration x){return std::chrono::duration<double,std::milli>(x).count();}
static uint64_t render(const App& app){
 std::array<uint16_t,kWidth> row{},pieces{};auto h=14695981039346656037ull;
 const auto c=app.renderContext();const auto before=app.scene()->stateHash();
 for(int y=0;y<kHeight;++y){
  app.scene()->renderSpan(0,y,kWidth,row.data(),c);
  for(int x=0;x<kWidth;x+=17)app.scene()->renderSpan(x,y,std::min(17,kWidth-x),pieces.data()+x,c);
  require(row==pieces);h=hashBytes(row.data(),row.size()*2,h);
 }
 require(app.scene()->stateHash()==before);return h;
}
int main(){
 std::setvbuf(stdout,nullptr,_IOLBF,0);
 std::vector<uint8_t> mem(kSceneArenaCapacity);App app(mem.data(),mem.size());
 for(const char* id:{"vault-depths","vault-relics","vault-expeditions","vault-kinetic-machina"}){
  int i=findScene(id);require(i>=0);Clock::duration drive{},draw{},select{};
  uint64_t result=0;const auto all=Clock::now();
  for(unsigned k=0;k<kPresetCount;++k){
   auto t=Clock::now();require(app.select(i,k,23063));select+=Clock::now()-t;
   require(app.arenaUsed()<=sceneInfo(i).state_bytes);
   t=Clock::now();for(int n=0;n<90;++n)app.step();drive+=Clock::now()-t;
   const auto s=app.scene()->stateHash();t=Clock::now();const auto img=render(app);draw+=Clock::now()-t;
   t=Clock::now();require(app.select(i,k,23063));select+=Clock::now()-t;
   t=Clock::now();for(int n=0;n<90;++n)app.step();drive+=Clock::now()-t;
   require(app.scene()->stateHash()==s);t=Clock::now();require(img==render(app));draw+=Clock::now()-t;
   for(auto v:{0.f,1.f}){
    t=Clock::now();app.setParameters(v,v);for(int n=0;n<4;++n)app.step();drive+=Clock::now()-t;
    t=Clock::now();result^=render(app);draw+=Clock::now()-t;
   }
   app.setPaused(true);const auto time=app.frame();const auto hash=app.scene()->stateHash();app.step();
   require(time==app.frame()&&hash==app.scene()->stateHash());app.setPaused(false);
   result=(result*1099511628211ull)^img^s;
  }
  std::printf("%s select_ms=%.2f step_ms=%.2f render_ms=%.2f total_ms=%.2f endpoint=%016llx\n",
    id,ms(select),ms(drive),ms(draw),ms(Clock::now()-all),(unsigned long long)result);
 }
}
