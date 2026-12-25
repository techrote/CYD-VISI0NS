#include "visions/scene.h"
#include "visions/app.h"
#include "visions/population/common.h"
#include "visions/display/native_rows.h"
#include <array>
#include <vector>
#include <memory>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <cstring>
using namespace visions;
namespace visions { namespace population {
Scene* makeAtlasCelestialReference();Scene* makeAtlasBiomesReference();Scene* makeAtlasVoyagerReference();
Scene* makeStrataDepthsReference();Scene* makeStrataSkyworksReference();Scene* makeStrataFrontierReference();
Scene* makeVolumeRelicsReference();Scene* makeVolumeLifeReference();Scene* makeVolumeHorizonsReference();
}}
using namespace visions::population;
using Factory=Scene*(*)();
void require(bool v,const char* why){if(!v){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
struct Instance {
 std::vector<uint32_t> mem;Arena arena;std::unique_ptr<Scene> scene;
 explicit Instance(Factory f):mem(101376/4+16,0xa5a5a5a5u),arena(mem.data(),101376),scene(f()){require(bool(scene),"factory");}
 void guard()const{for(unsigned i=101376/4;i<mem.size();++i)require(mem[i]==0xa5a5a5a5u,"arena guard");require(arena.used()==101376,"no frame allocation");}
};
unsigned image_pairs=0,state_pairs=0,contexts=0;
void images(Scene& a,Scene& b,Palette& palette,display::NativeRows& worker){
 std::vector<uint16_t> pa(kWidth*kHeight+32,0xa55a),pb(pa);
 RenderContext rc{palette,{0.23f,0.81f}};
 for(int y=0;y<kHeight;++y) {
  int x=0;while(x<kWidth){int count=std::min(1+(x*7+y*11)%47,kWidth-x);a.renderSpan(x,y,count,pa.data()+16+y*kWidth+x,rc);x+=count;}
 }
 worker.render(b,rc,{0,0,kWidth,kHeight},pb.data()+16,{});
 for(unsigned i=0;i<16;++i)require(pa[i]==0xa55a&&pb[i]==0xa55a&&pa[pa.size()-1-i]==0xa55a&&pb[pb.size()-1-i]==0xa55a,"RGB565 output guards");
 require(pa==pb,"complete RGB565/pure tiled and parallel rows");++image_pairs;
}
void compare(Instance& a,Instance& b){require(a.scene->stateHash()==b.scene->stateHash(),"maps/cache/camera/frame/horizon exact");a.guard();b.guard();++state_pairs;}
int main(){
 Factory ref[]={makeAtlasCelestialReference,makeAtlasBiomesReference,makeAtlasVoyagerReference,makeStrataDepthsReference,makeStrataSkyworksReference,makeStrataFrontierReference,makeVolumeRelicsReference,makeVolumeLifeReference,makeVolumeHorizonsReference};
 Factory fast[]={makeAtlasCelestial,makeAtlasBiomes,makeAtlasVoyager,makeStrataDepths,makeStrataSkyworks,makeStrataFrontier,makeVolumeRelics,makeVolumeLife,makeVolumeHorizons};
 display::NativeRows worker;require(worker.begin(),"joined worker");Palette palette{};makePalette(2,palette);
 for(unsigned family=0;family<9;++family)for(unsigned preset=0;preset<3;++preset)for(unsigned seed: {0u,0x1234abcdu,0xffffffffu}) {
  Instance a(ref[family]),b(fast[family]);require(a.scene->init(a.arena,seed,preset)&&b.scene->init(b.arena,seed,preset),"init");compare(a,b);images(*a.scene,*b.scene,palette,worker);
  FrameContext fs[4]{};uint32_t frame=0;
  for(unsigned group=0;group<64;++group){unsigned count=group%5;
   if(count){std::memset(reinterpret_cast<uint8_t*>(a.mem.data())+24576,0x3c,76800);std::memset(reinterpret_cast<uint8_t*>(b.mem.data())+24576,0xc3,76800);}
   for(unsigned j=0;j<count;++j){auto& f=fs[j];f.frame=++frame;f.time_ms=frame*17;f.params={(frame%9)/8.0f,((frame*7)%9)/8.0f};
    if(frame%17==0)f.params.x=std::numeric_limits<float>::quiet_NaN();if(frame%19==0)f.params.y=std::numeric_limits<float>::infinity();
    f.horizon_row=frame%7==0?32:frame%11==0?144:frame%5==0?115:-1;f.compute=frame&1?&worker:nullptr;a.scene->update(f);++contexts;}
   b.scene->updateBatch(count?fs:nullptr,count);compare(a,b);images(*a.scene,*b.scene,palette,worker);
   if(group%13==0){int row=group%26?144:32;a.scene->setHorizonRow(row,{});b.scene->setHorizonRow(row,{});compare(a,b);images(*a.scene,*b.scene,palette,worker);}
  }
 }
 for(unsigned family:{2u,5u,8u}){Instance a(ref[family]),b(fast[family]);require(a.scene->init(a.arena,0,2)&&b.scene->init(b.arena,0,2),"wrap init");FrameContext fs[4]{};
  for(unsigned group=0;group<1024;++group){std::memset(reinterpret_cast<uint8_t*>(a.mem.data())+24576,0x3c,76800);std::memset(reinterpret_cast<uint8_t*>(b.mem.data())+24576,0xc3,76800);for(unsigned j=0;j<4;++j){auto& f=fs[j];f.frame=group*4+j;f.params={0.5f,0.5f};f.compute=j&1?&worker:nullptr;a.scene->update(f);++contexts;}b.scene->updateBatch(fs,4);compare(a,b);if(group%64==0)images(*a.scene,*b.scene,palette,worker);}
 }
 std::printf("PASS exact optional batch: %u full RGB565 pairs, %u state/cache pairs, %u preserved contexts; count 0..4, mixed controls/executors, finite fallback, horizons, wraps, guards\n",image_pairs,state_pairs,contexts);
}
