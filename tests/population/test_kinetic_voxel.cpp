#include "visions/app.h"
#include "visions/population/common.h"
#include "visions/population/kinetic_voxel.h"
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
constexpr size_t Bytes=101376,Cells=4096,ImageOffset=24576;
void require(bool ok,const char* why){if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
struct Instance {
  std::vector<uint32_t> words;
  Arena arena;
  std::unique_ptr<Scene> scene;
  explicit Instance(unsigned i,size_t capacity=Bytes):words((capacity+3)/4+4,0xa5a5a5a5u),arena(words.data(),capacity),scene(createPopulationScene(i)){require(bool(scene),"factory");}
};
uint64_t render(const Scene& s,const Palette& palette,std::vector<uint16_t>& pixels){
  RenderContext rc{palette,{0.5f,0.5f}};
  for(int y=0;y<kHeight;++y)s.renderSpan(0,y,kWidth,pixels.data()+y*kWidth,rc);
  return hashBytes(pixels.data(),pixels.size()*sizeof(uint16_t));
}
void cohort(unsigned index,unsigned p,display::NativeRows& worker){
  Instance a(index),b(index),short_arena(index,Bytes-1);
  const auto& meta=a.scene->info();
  require(!short_arena.scene->init(short_arena.arena,meta.default_seed,p)&&short_arena.arena.failed(),"short arena refusal");
  require(a.scene->init(a.arena,meta.default_seed,p)&&b.scene->init(b.arena,meta.default_seed,p),"init");
  require(a.arena.used()==Bytes&&b.arena.used()==Bytes,"arena budget");
  const auto* bytes=reinterpret_cast<const uint8_t*>(a.words.data());const auto* ground=bytes+Cells*4;const auto* image=bytes+ImageOffset;
  const uint64_t ground_hash=hashBytes(ground,Cells);
  Palette palette{};makePalette(2,palette);std::vector<uint16_t> pa(kWidth*kHeight),pb(kWidth*kHeight);
  KineticAudit prev{};require(inspectKinetic(*a.scene,prev),"route audit");
  int min_clearance=255,descent=0,ascent=0;unsigned seams=0,visible=0,geometry_changes=0,peak_pixels=0;
  std::set<uint64_t> frames,geometry;uint64_t last_geometry=hashBytes(a.words.data(),Cells*4);
  for(unsigned n=1;n<=4096;++n){
    FrameContext f{};f.frame=n;f.params=n<=2500?Parameters{0.5f,0.5f}:n<=3300?Parameters{0,0}:Parameters{1,1};f.horizon_row=n>=3500?115:-1;
    a.scene->update(f);
    if(n<=192){f.compute=&worker;b.scene->update(f);require(a.scene->stateHash()==b.scene->stateHash(),"parallel state");render(*a.scene,palette,pa);render(*b.scene,palette,pb);require(pa==pb,"parallel RGB565");}
    KineticAudit now{};require(inspectKinetic(*a.scene,now),"route audit");const int step=n<=2500?15:n<=3300?9:21;
    require(now.frame==n&&((now.x_q8-prev.x_q8)&32767)==step,"continuous forward motion");
    require(std::abs(now.y_q8-prev.y_q8)<=32&&std::abs(now.eye-prev.eye)<=2,"continuous lateral/vertical motion");
    int clearance=now.eye-now.ground;
    for(int z=0;z<32;++z)if(now.occupied&(uint32_t(1)<<z)){const int d=now.eye<z*8?z*8-now.eye:now.eye>z*8+8?now.eye-(z*8+8):0;clearance=std::min(clearance,d);}
    require(clearance>8,"actual ground and moving voxel clearance");min_clearance=std::min(min_clearance,clearance);
    if(now.x_q8<prev.x_q8)++seams;
    if(n<=2500){descent+=now.eye<prev.eye;ascent+=now.eye>prev.eye;}
    const uint64_t current_geometry=hashBytes(a.words.data(),Cells*4);geometry_changes+=current_geometry!=last_geometry;last_geometry=current_geometry;
    if(n%64==0){frames.insert(render(*a.scene,palette,pa));geometry.insert(current_geometry);unsigned count=0;
      for(int i=0;i<kWidth*kHeight;++i){const unsigned code=image[i];require(code==0||(code>=1&&code<=124)||(code>=129&&code<=252),"indexed bounds");count+=code>=129;}
      visible+=count>0;peak_pixels=std::max(peak_pixels,count);require(hashBytes(ground,Cells)==ground_hash,"static terrain unchanged");}
    require(a.arena.used()==Bytes,"frame arena");prev=now;
  }
  require(seams>=1&&frames.size()>=56,"seam and temporal variety");
  require(geometry.size()>=56&&geometry_changes>=2048,"actual independently animated occupancy");
  require(visible>=56&&peak_pixels>=kWidth*kHeight/20,"moving geometry visibly projected");
  if(index==KineticMachinaIndex&&p==2)require(descent>=40&&ascent>=40,"downhill and recovery");
  const auto before=prev;a.scene->setHorizonRow(32,{0.5f,0.5f});KineticAudit after{};
  require(inspectKinetic(*a.scene,after)&&after.frame==before.frame&&after.x_q8==before.x_q8&&after.eye==before.eye,"view-only horizon");
  require(hashBytes(a.words.data(),Cells*4)==last_geometry,"view-only geometry unchanged");
  require(std::all_of(a.words.begin()+Bytes/4,a.words.end(),[](uint32_t v){return v==0xa5a5a5a5u;}),"arena guard");
  std::printf("%s preset %u: 4096 steps, %u seams, clearance %d, %zu unique RGB565 frames, %zu unique geometry samples, %u geometry changes, %u visible samples, peak %u moving pixels, descent/ascent %d/%d, 192 parallel frames\n",meta.id,p,seams,min_clearance,frames.size(),geometry.size(),geometry_changes,visible,peak_pixels,descent,ascent);std::fflush(stdout);
}
}
int main(int argc,char** argv){
  require(kineticCoverageOracle(),"nearest span scalar oracle");std::puts("PASS: 16384 independently checked coverage spans");
  display::NativeRows worker;require(worker.begin(),"worker");
  if(argc==2){const unsigned n=unsigned(std::strtoul(argv[1],nullptr,10));require(n<9,"preset selector");cohort(KineticCosmosIndex+n/3,n%3,worker);}
  else for(unsigned i=KineticCosmosIndex;i<=KineticMachinaIndex;++i)for(unsigned p=0;p<3;++p)cohort(i,p,worker);
  return 0;
}
