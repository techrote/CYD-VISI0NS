#include "visions/app.h"
#include "visions/population/common.h"
#include "visions/population/aether_voxel.h"
#include "visions/display/native_rows.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <set>
#include <vector>
using namespace visions;
using namespace visions::population;
namespace {
constexpr size_t Bytes=98560,Cells=4096,ParticleBytes=6144,ParticleOffset=8192,ImageOffset=21760;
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
 const auto* bytes=reinterpret_cast<const uint8_t*>(a.words.data());const auto* particles=bytes+ParticleOffset;const auto* image=bytes+ImageOffset;
 const auto terrain_hash=hashBytes(bytes,Cells*2);uint64_t prev_particles=hashBytes(particles,ParticleBytes);
 Palette palette{};makePalette(2,palette);std::vector<uint16_t> pa(kWidth*kHeight),pb(kWidth*kHeight);
 AetherAudit prev{};require(inspectAether(*a.scene,prev),"route audit");
 int min_clearance=255,descent=0,ascent=0;unsigned seams=0,visible=0,changes=0,min_projected=512,peak=0;std::set<uint64_t> states,frames;
 for(unsigned n=1;n<=4096;++n){
  FrameContext f{};f.frame=n;f.params=n<=2500?Parameters{0.5f,0.5f}:n<=3300?Parameters{0,0}:Parameters{1,1};f.horizon_row=n>=3500?115:-1;
  a.scene->update(f);
  if(n<=192){f.compute=&worker;b.scene->update(f);require(a.scene->stateHash()==b.scene->stateHash(),"parallel state");render(*a.scene,palette,pa);render(*b.scene,palette,pb);require(pa==pb,"parallel RGB565");}
  AetherAudit now{};require(inspectAether(*a.scene,now),"route audit");const int step=n<=2500?15:n<=3300?9:21;
  require(now.frame==n&&((now.x_q8-prev.x_q8)&32767)==step,"continuous forward motion");require(std::abs(now.y_q8-prev.y_q8)<=32&&std::abs(now.eye-prev.eye)<=2,"continuous lateral/vertical motion");
  const int clearance=now.eye-now.ground;require(clearance>8,"terrain clearance");min_clearance=std::min(min_clearance,clearance);
  if(now.x_q8<prev.x_q8)++seams;if(n<=2500){descent+=now.eye<prev.eye;ascent+=now.eye>prev.eye;}
  const auto particle_hash=hashBytes(particles,ParticleBytes);changes+=particle_hash!=prev_particles;prev_particles=particle_hash;
  if(n%64==0){require(now.live==512&&now.bins_valid&&now.projected>0,"persistent particle and tile-bin bounds");min_projected=std::min(min_projected,now.projected);
   states.insert(particle_hash);frames.insert(render(*a.scene,palette,pa));unsigned count=0;for(int i=0;i<kWidth*kHeight;++i){require(image[i]==0||(image[i]>=1&&image[i]<=124)||image[i]>=128,"indexed bounds");count+=image[i]>=128;}visible+=count>0;peak=std::max(peak,count);require(hashBytes(bytes,Cells*2)==terrain_hash,"immutable terrain");}
  require(a.arena.used()==Bytes,"frame arena");prev=now;
 }
 require(seams>=1&&frames.size()>=56,"seam and temporal variety");require(states.size()==64&&changes==4096,"actual evolving particle state");require(visible==64&&peak>=20,"particle visibility");
 if(index==AetherCosmosIndex&&p==2)require(descent>=40&&ascent>=40,"downhill and recovery");
 const auto before=prev;a.scene->setHorizonRow(32,{0.5f,0.5f});AetherAudit after{};require(inspectAether(*a.scene,after)&&after.frame==before.frame&&after.x_q8==before.x_q8&&after.eye==before.eye,"view-only horizon");require(hashBytes(particles,ParticleBytes)==prev_particles,"view-only particle state unchanged");
 require(std::all_of(a.words.begin()+Bytes/4,a.words.end(),[](uint32_t v){return v==0xa5a5a5a5u;}),"arena guard");
 std::printf("%s preset %u: 4096 steps, %u seams, min clearance %d, %zu unique RGB565 frames, %zu unique particle samples, %u state changes, %u visible samples, min projected %u, peak %u particle pixels, descent/ascent %d/%d, 192 parallel frames\n",meta.id,p,seams,min_clearance,frames.size(),states.size(),changes,visible,min_projected,peak,descent,ascent);
}
}
int main(int argc,char** argv){require(aetherDepthOracle(),"scalar depth comparison");std::puts("PASS: 16384 independently checked particle hits plus terrain layers and tie cases");display::NativeRows worker;require(worker.begin(),"worker");if(argc==2){const unsigned n=unsigned(std::strtoul(argv[1],nullptr,10));require(n<9,"preset selector");cohort(AetherStormIndex+n/3,n%3,worker);}else for(unsigned i=AetherStormIndex;i<=AetherCosmosIndex;++i)for(unsigned p=0;p<3;++p)cohort(i,p,worker);return 0;}
