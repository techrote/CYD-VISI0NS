#include "visions/app.h"
#include "visions/population/common.h"
#include "visions/population/atlas_voxel.h"
#include "visions/display/native_rows.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>
#include <set>
#include <algorithm>
using namespace visions;
using namespace visions::population;
namespace {
constexpr size_t Bytes=101376;
void require(bool ok,const char* why){if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
struct Instance {
  std::vector<uint8_t> bytes;
  Arena arena;
  std::unique_ptr<Scene> scene;
  explicit Instance(unsigned index,size_t capacity=Bytes):bytes(capacity+16,0xa5),arena(bytes.data(),capacity),scene(createPopulationScene(index)){require(bool(scene),"factory");}
};
uint64_t render(const Scene& scene,const Palette& palette,std::vector<uint16_t>& pixels) {
  RenderContext rc{palette,{0.5f,0.5f}};
  for(int y=0;y<kHeight;++y)scene.renderSpan(0,y,kWidth,pixels.data()+y*kWidth,rc);
  return hashBytes(pixels.data(),pixels.size()*sizeof(uint16_t));
}
void cohort(unsigned index,unsigned p,display::NativeRows& worker,std::set<uint64_t>& catalogue) {
  Instance a(index),b(index),short_arena(index,Bytes-1);
  const auto& meta=a.scene->info();
  require(!short_arena.scene->init(short_arena.arena,meta.default_seed,p)&&short_arena.arena.failed(),"short arena refusal");
  require(a.scene->init(a.arena,meta.default_seed,p)&&b.scene->init(b.arena,meta.default_seed,p),"init");
  require(a.arena.used()==Bytes&&b.arena.used()==Bytes,"arena budget");
  Palette palette{};makePalette(2,palette);
  std::vector<uint16_t> pa(kWidth*kHeight),pb(kWidth*kHeight);
  AtlasRouteAudit previous{};
  require(inspectAtlasRoute(*a.scene,previous),"route audit");
  int min_clearance=255, descent=0, ascent=0; unsigned seams=0;
  std::set<uint64_t> frames;
  // The primary witness holds default speed/altitude for an entire circuit;
  // later portions exercise extreme input changes and custom horizon.
  for(unsigned n=1;n<=4096;++n) {
    FrameContext f{};f.frame=n;
    f.params=n<=2500?Parameters{0.5f,0.5f}:n<=3300?Parameters{0,0}:Parameters{1,1};
    f.horizon_row=n>=3500?115:-1;
    a.scene->update(f);
    if(n<=192){f.compute=&worker;b.scene->update(f);require(a.scene->stateHash()==b.scene->stateHash(),"parallel exact state");
      render(*a.scene,palette,pa);render(*b.scene,palette,pb);require(pa==pb,"parallel exact RGB565");}
    AtlasRouteAudit now{};require(inspectAtlasRoute(*a.scene,now),"route audit");
    const int step=n<=2500?15:n<=3300?9:21;
    require(now.frame==n&&((now.x_q8-previous.x_q8)&32767)==step,"continuous forward motion");
    require(std::abs(now.y_q8-previous.y_q8)<=32,"continuous lateral motion");
    require(std::abs(now.eye-previous.eye)<=2,"eye slew");
    require(now.eye-now.ground>8,"terrain/water clearance");
    min_clearance=std::min(min_clearance,now.eye-now.ground);
    if(now.x_q8<previous.x_q8)++seams;
    if(n<=2500){descent+=now.eye<previous.eye;ascent+=now.eye>previous.eye;}
    if(n%64==0)frames.insert(render(*a.scene,palette,pa));
    if(n==240)catalogue.insert(render(*a.scene,palette,pa));
    require(a.arena.used()==Bytes,"frame arena");
    previous=now;
  }
  require(seams>=1&&frames.size()>=56,"seam and temporal variety");
  if(index==AtlasVoyagerIndex&&p!=1)require(descent>=25&&ascent>=25,"long downhill and recovery");
  const auto before=previous;
  a.scene->setHorizonRow(32,{0.5f,0.5f});
  AtlasRouteAudit after{};require(inspectAtlasRoute(*a.scene,after)&&after.frame==before.frame&&after.x_q8==before.x_q8&&after.eye==before.eye,"view-only horizon");
  require(std::all_of(a.bytes.begin()+Bytes,a.bytes.end(),[](uint8_t v){return v==0xa5;}),"arena guard");
  std::printf("%s preset %u: 4096 steps, %u seams, minimum clearance %d, %zu distinct frames, descent/ascent %d/%d, 192 exact parallel frames\n",meta.id,p,seams,min_clearance,frames.size(),descent,ascent);
}
}
int main(){
  display::NativeRows worker;require(worker.begin(),"worker");
  std::set<uint64_t> catalogue;
  for(unsigned i=AtlasCelestialIndex;i<=AtlasVoyagerIndex;++i)for(unsigned p=0;p<3;++p)cohort(i,p,worker,catalogue);
  require(catalogue.size()==9,"distinct preset outputs");
  std::puts("PASS: nine native Atlas effects, 36864 route steps, 1728 exact parallel frames");
}
