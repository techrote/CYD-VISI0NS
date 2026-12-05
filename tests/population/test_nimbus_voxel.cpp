#include "visions/app.h"
#include "visions/population/common.h"
#include "visions/population/nimbus_voxel.h"
#include "visions/display/native_rows.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <set>
#include <vector>
#include <algorithm>
using namespace visions;
using namespace visions::population;
namespace {
constexpr size_t Bytes=100864,Cells=4096,Cache=3840,CloudOffset=Cells*4,ImageOffset=CloudOffset+Cache*2;
void require(bool ok,const char* why){if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
struct Instance {
 std::vector<uint32_t> words;Arena arena;std::unique_ptr<Scene> scene;
 explicit Instance(unsigned i,size_t capacity=Bytes):words((capacity+3)/4+4,0xa5a5a5a5u),arena(words.data(),capacity),scene(createPopulationScene(i)){require(bool(scene),"factory");}
};
uint64_t render(const Scene& s,const Palette& palette,std::vector<uint16_t>& pixels){RenderContext rc{palette,{0.5f,0.5f}};for(int y=0;y<kHeight;++y)s.renderSpan(0,y,kWidth,pixels.data()+y*kWidth,rc);return hashBytes(pixels.data(),pixels.size()*sizeof(uint16_t));}
void cohort(unsigned index,unsigned p,display::NativeRows& worker){
 Instance a(index),b(index),short_arena(index,Bytes-1);const auto& meta=a.scene->info();
 require(!short_arena.scene->init(short_arena.arena,meta.default_seed,p)&&short_arena.arena.failed(),"short arena refusal");
 require(a.scene->init(a.arena,meta.default_seed,p)&&b.scene->init(b.arena,meta.default_seed,p),"init");require(a.arena.used()==Bytes&&b.arena.used()==Bytes,"arena budget");
 const auto* bytes=reinterpret_cast<const uint8_t*>(a.words.data());const auto* cloud=bytes+CloudOffset;const auto* image=bytes+ImageOffset;
 const auto immutable=hashBytes(bytes,CloudOffset);uint64_t prev_cloud=hashBytes(cloud,Cache*2);
 Palette palette{};makePalette(2,palette);std::vector<uint16_t> pa(kWidth*kHeight),pb(kWidth*kHeight);
 NimbusAudit prev{};require(inspectNimbus(*a.scene,prev),"route audit");
 int min_clearance=255,descent=0,ascent=0;unsigned seams=0,visible=0,low=0,high=0,fog=0,changes=0,peak=0;std::set<uint64_t> states,frames;
 for(unsigned n=1;n<=4096;++n){
  FrameContext f{};f.frame=n;f.params=n<=2500?Parameters{0.5f,0.5f}:n<=3300?Parameters{0,0}:Parameters{1,1};f.horizon_row=n>=3500?115:-1;
  a.scene->update(f);
  if(n<=192){f.compute=&worker;b.scene->update(f);require(a.scene->stateHash()==b.scene->stateHash(),"parallel state");render(*a.scene,palette,pa);render(*b.scene,palette,pb);require(pa==pb,"parallel RGB565");}
  NimbusAudit now{};require(inspectNimbus(*a.scene,now),"route audit");const int step=n<=2500?15:n<=3300?9:21;
  require(now.frame==n&&((now.x_q8-prev.x_q8)&32767)==step,"continuous forward motion");require(std::abs(now.y_q8-prev.y_q8)<=32&&std::abs(now.eye-prev.eye)<=2,"continuous lateral/vertical motion");
  const int clearance=now.eye-now.ground;require(clearance>8,"terrain clearance");min_clearance=std::min(min_clearance,clearance);
  if(now.x_q8<prev.x_q8)++seams;
  if(n<=2500){descent+=now.eye<prev.eye;ascent+=now.eye>prev.eye;}
  const auto cloud_hash=hashBytes(cloud,Cache*2);changes+=cloud_hash!=prev_cloud;prev_cloud=cloud_hash;
  if(n%64==0){require(now.valid,"cloud plane depth bounds");low+=now.layer0>0;high+=now.layer1>0;states.insert(cloud_hash);frames.insert(render(*a.scene,palette,pa));unsigned count=0,landfog=0;
   for(int i=0;i<kWidth*kHeight;++i){count+=image[i]>=193;landfog+=image[i]>32&&image[i]<=192;}visible+=count+landfog>0;fog+=landfog>0;peak=std::max(peak,count+landfog);require(hashBytes(bytes,CloudOffset)==immutable,"immutable terrain and density tiles");}
  require(a.arena.used()==Bytes,"frame arena");prev=now;
 }
 require(seams>=1&&frames.size()>=56,"seam and temporal variety");require(states.size()>=56&&changes>=256,"actual evolving projected cloud state");require(visible>=48&&low>=32&&high>=32&&peak>=512,"two cloud layers and visible clouds");
 if(index==NimbusExpeditionsIndex)require(descent>=30&&ascent>=30,"downhill and recovery");
 const auto before=prev;a.scene->setHorizonRow(32,{0.5f,0.5f});NimbusAudit after{};require(inspectNimbus(*a.scene,after)&&after.frame==before.frame&&after.x_q8==before.x_q8&&after.eye==before.eye,"view-only horizon");require(hashBytes(bytes,CloudOffset)==immutable,"view-only world unchanged");
 require(std::all_of(a.words.begin()+Bytes/4,a.words.end(),[](uint32_t v){return v==0xa5a5a5a5u;}),"arena guard");
 std::printf("%s preset %u: 4096 steps, %u seams, min clearance %d, %zu unique frames, %zu unique cloud samples, %u cloud changes, visible/low/high/fog frames %u/%u/%u/%u, peak %u cloud pixels, descent/ascent %d/%d, 192 parallel frames\n",meta.id,p,seams,min_clearance,frames.size(),states.size(),changes,visible,low,high,fog,peak,descent,ascent);
}
}
int main(int argc,char** argv){require(nimbusCloudOracle(),"plane/opacity/depth/reconstruction oracle");std::puts("PASS: plane, opacity, terrain occlusion and reconstruction comparisons");display::NativeRows worker;require(worker.begin(),"worker");if(argc==2){const unsigned n=unsigned(std::strtoul(argv[1],nullptr,10));require(n<9,"preset selector");cohort(NimbusSkiesIndex+n/3,n%3,worker);}else for(unsigned i=NimbusSkiesIndex;i<=NimbusExpeditionsIndex;++i)for(unsigned p=0;p<3;++p)cohort(i,p,worker);return 0;}
