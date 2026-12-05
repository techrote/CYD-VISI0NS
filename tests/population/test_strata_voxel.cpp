#include "visions/app.h"
#include "visions/population/common.h"
#include "visions/population/strata_voxel.h"
#include "visions/population/voxel_projection.h"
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
constexpr size_t Bytes=101376,MapCells=16384,RoofCells=4096,ImageOffset=24576;
void require(bool ok,const char* why){if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
struct Instance {
  std::vector<uint8_t> bytes;
  Arena arena;
  std::unique_ptr<Scene> scene;
  explicit Instance(unsigned index,size_t capacity=Bytes):bytes(capacity+16,0xa5),arena(bytes.data(),capacity),scene(createPopulationScene(index)){require(bool(scene),"factory");}
};
uint64_t render(const Scene& scene,const Palette& palette,std::vector<uint16_t>& pixels){
  RenderContext rc{palette,{0.5f,0.5f}};
  for(int y=0;y<kHeight;++y)scene.renderSpan(0,y,kWidth,pixels.data()+y*kWidth,rc);
  return hashBytes(pixels.data(),pixels.size()*sizeof(uint16_t));
}
void cohort(unsigned index,unsigned p,display::NativeRows& worker,std::set<uint64_t>& catalogue){
  Instance a(index),b(index),short_arena(index,Bytes-1);
  const auto& meta=a.scene->info();
  require(!short_arena.scene->init(short_arena.arena,meta.default_seed,p)&&short_arena.arena.failed(),"short arena refusal");
  require(a.scene->init(a.arena,meta.default_seed,p)&&b.scene->init(b.arena,meta.default_seed,p),"init");
  require(a.arena.used()==Bytes&&b.arena.used()==Bytes,"arena budget");
  const auto* floor=a.bytes.data();const auto* roof=floor+MapCells;const auto* image=floor+ImageOffset;
  unsigned roof_cells=0;for(unsigned i=0;i<RoofCells;++i)roof_cells+=roof[i]!=0;
  require(index==StrataDepthsIndex?roof_cells==RoofCells:index==StrataFrontierIndex?roof_cells==0:roof_cells>0&&roof_cells<RoofCells,"roof topology");
  for(unsigned y=0;y<128;++y)for(unsigned x=0;x<128;++x){const unsigned r=roof[(y>>1)*64+(x>>1)];require(!r||r>=unsigned(floor[y*128+x])+8,"floor/roof map separation");}
  Palette palette{};makePalette(2,palette);std::vector<uint16_t> pa(kWidth*kHeight),pb(kWidth*kHeight);
  StrataAudit previous{};require(inspectStrata(*a.scene,previous),"route audit");
  int min_floor=255,min_roof=255,descent=0,ascent=0;unsigned seams=0,roof_frames=0,roof_max=0;std::set<uint64_t> frames;
  for(unsigned n=1;n<=4096;++n){
    FrameContext f{};f.frame=n;f.params=n<=2500?Parameters{0.5f,0.5f}:n<=3300?Parameters{0,0}:Parameters{1,1};f.horizon_row=n>=3500?115:-1;
    a.scene->update(f);
    if(n<=192){f.compute=&worker;b.scene->update(f);require(a.scene->stateHash()==b.scene->stateHash(),"parallel state");render(*a.scene,palette,pa);render(*b.scene,palette,pb);require(pa==pb,"parallel RGB565");}
    StrataAudit now{};require(inspectStrata(*a.scene,now),"route audit");const int step=n<=2500?15:n<=3300?9:21;
    require(now.frame==n&&((now.x_q8-previous.x_q8)&32767)==step,"continuous forward motion");
    require(std::abs(now.y_q8-previous.y_q8)<=32&&std::abs(now.eye-previous.eye)<=2,"continuous lateral/vertical motion");
    require(now.eye-now.floor>8&&(!now.roof||now.roof-now.eye>8),"floor and overhead clearance");
    min_floor=std::min(min_floor,now.eye-now.floor);if(now.roof)min_roof=std::min(min_roof,now.roof-now.eye);
    if(now.x_q8<previous.x_q8)++seams;
    if(n<=2500){descent+=now.eye<previous.eye;ascent+=now.eye>previous.eye;}
    if(n%64==0){frames.insert(render(*a.scene,palette,pa));unsigned count=0;for(int i=0;i<kWidth*kHeight;++i){require(image[i]==0||(image[i]>=32&&image[i]<224),"indexed bounds");count+=image[i]>=160;}
      roof_frames+=count>0;roof_max=std::max(roof_max,count);}
    if(n==240)catalogue.insert(render(*a.scene,palette,pa));
    require(a.arena.used()==Bytes,"frame arena");previous=now;
  }
  require(seams>=1&&frames.size()>=56,"seam and temporal variety");
  require(index==StrataFrontierIndex?roof_max==0:roof_frames>=32&&roof_max>=kWidth*kHeight/10,"visible overhead coverage");
  if(index==StrataFrontierIndex&&p==2)require(descent>=40&&ascent>=40,"downhill and recovery");
  const auto before=previous;a.scene->setHorizonRow(32,{0.5f,0.5f});StrataAudit after{};
  require(inspectStrata(*a.scene,after)&&after.frame==before.frame&&after.x_q8==before.x_q8&&after.eye==before.eye,"view-only horizon");
  require(std::all_of(a.bytes.begin()+Bytes,a.bytes.end(),[](uint8_t v){return v==0xa5;}),"arena guard");
  std::printf("%s preset %u: 4096 steps, %u seams, floor clearance %d, roof clearance %d, %zu unique frames, roof frames %u max pixels %u, descent/ascent %d/%d, 192 parallel frames\n",meta.id,p,seams,min_floor,min_roof==255?-1:min_roof,frames.size(),roof_frames,roof_max,descent,ascent);
}
}
int main(){
  unsigned cases=0;for(int diff=-255;diff<=255;++diff)for(int focal:{68,72,74,80,84,88})for(int z=2;z<=168;++z){int n=diff*focal;int q=n/z;for(int limit:{q-1,q,q+1}){require(voxelVisible(n,z,limit)==(q<limit),"mirrored visibility");++cases;}}
  std::printf("roof visibility: %u boundary comparisons\n",cases);
  display::NativeRows worker;require(worker.begin(),"worker");std::set<uint64_t> catalogue;
  for(unsigned i=StrataDepthsIndex;i<=StrataFrontierIndex;++i)for(unsigned p=0;p<3;++p)cohort(i,p,worker,catalogue);
  require(catalogue.size()==9,"distinct preset outputs");std::puts("PASS: nine Strata effects, 36864 route steps, 1728 exact parallel frames");
}
