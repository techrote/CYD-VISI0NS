#include "visions/app.h"
#include "visions/population/common.h"
#include "visions/population/hydro_voxel.h"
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
constexpr size_t Bytes=93184,Cells=4096,ImageOffset=Cells*4;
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
 const auto* bytes=reinterpret_cast<const uint8_t*>(a.words.data());const auto* surface=bytes+Cells*2;const auto* image=bytes+ImageOffset;
 const auto bed_hash=hashBytes(bytes,Cells*2);uint64_t prev_surface=hashBytes(surface,Cells);
 Palette palette{};makePalette(2,palette);std::vector<uint16_t> pa(kWidth*kHeight),pb(kWidth*kHeight);
 HydroAudit prev{};require(inspectHydro(*a.scene,prev),"route audit");
 int min_clearance=255,descent=0,ascent=0;unsigned seams=0,water_frames=0,mirror_frames=0,shallow_frames=0,changes=0,max_mirror=0,max_shallow=0;std::set<uint64_t> states,frames;
 for(unsigned n=1;n<=4096;++n){
  FrameContext f{};f.frame=n;f.params=n<=2500?Parameters{0.5f,0.5f}:n<=3300?Parameters{0,0}:Parameters{1,1};f.horizon_row=n>=3500?115:-1;
  a.scene->update(f);
  if(n<=192){f.compute=&worker;b.scene->update(f);require(a.scene->stateHash()==b.scene->stateHash(),"parallel state");render(*a.scene,palette,pa);render(*b.scene,palette,pb);require(pa==pb,"parallel RGB565");}
  HydroAudit now{};require(inspectHydro(*a.scene,now),"route audit");const int step=n<=2500?15:n<=3300?9:21;
  require(now.frame==n&&((now.x_q8-prev.x_q8)&32767)==step,"continuous forward motion");require(std::abs(now.y_q8-prev.y_q8)<=32&&std::abs(now.eye-prev.eye)<=2,"continuous lateral/vertical motion");
  const int clearance=now.eye-now.surface;require(clearance>8,"surface clearance");min_clearance=std::min(min_clearance,clearance);
  if(now.x_q8<prev.x_q8)++seams;if(n<=2500){descent+=now.eye<prev.eye;ascent+=now.eye>prev.eye;}
  const auto wave_hash=hashBytes(surface,Cells);changes+=wave_hash!=prev_surface;prev_surface=wave_hash;
  if(n%64==0){require(now.valid&&now.wet>0&&now.shallow>0,"wet and dry surface bounds");states.insert(wave_hash);frames.insert(render(*a.scene,palette,pa));unsigned water=0,mirror=0,shallow=0;
   for(int i=0;i<kWidth*kHeight;++i){const auto c=image[i];require(c==0||(c>=1&&c<=124)||c>=128,"indexed bounds");water+=c>=128;mirror+=c>=224;shallow+=c>=128&&c<160;}
   water_frames+=water>0;mirror_frames+=mirror>0;shallow_frames+=shallow>0;max_mirror=std::max(max_mirror,mirror);max_shallow=std::max(max_shallow,shallow);require(hashBytes(bytes,Cells*2)==bed_hash,"immutable bathymetry");}
  require(a.arena.used()==Bytes,"frame arena");prev=now;
 }
 require(seams>=1&&frames.size()>=56,"seam and temporal variety");require(states.size()>=56&&changes>=256,"actual evolving surface geometry");require(water_frames==64&&shallow_frames>=32,"water and shallow visibility");require(mirror_frames>=8&&max_mirror>=32,"actual reflected land visibility");
 if(index==HydroRiversIndex)require(descent>=30&&ascent>=30,"downhill and recovery");
 const auto before=prev;a.scene->setHorizonRow(32,{0.5f,0.5f});HydroAudit after{};require(inspectHydro(*a.scene,after)&&after.frame==before.frame&&after.x_q8==before.x_q8&&after.eye==before.eye,"view-only horizon");require(hashBytes(surface,Cells)==prev_surface,"view-only surface unchanged");
 require(std::all_of(a.words.begin()+Bytes/4,a.words.end(),[](uint32_t v){return v==0xa5a5a5a5u;}),"arena guard");
 std::printf("%s preset %u: 4096 steps, %u seams, min clearance %d, %zu unique frames, %zu unique wave samples, %u surface changes, water/shallow/mirror frames %u/%u/%u, peak shallow/mirror pixels %u/%u, descent/ascent %d/%d, 192 parallel frames\n",meta.id,p,seams,min_clearance,frames.size(),states.size(),changes,water_frames,shallow_frames,mirror_frames,max_shallow,max_mirror,descent,ascent);
}
}
int main(int argc,char** argv){require(hydroReflectionOracle(),"scalar reflected span oracle");std::puts("PASS: 16384 independently checked reflected spans");display::NativeRows worker;require(worker.begin(),"worker");if(argc==2){const unsigned n=unsigned(std::strtoul(argv[1],nullptr,10));require(n<9,"preset selector");cohort(HydroMirrorIndex+n/3,n%3,worker);}else for(unsigned i=HydroMirrorIndex;i<=HydroRiversIndex;++i)for(unsigned p=0;p<3;++p)cohort(i,p,worker);return 0;}
