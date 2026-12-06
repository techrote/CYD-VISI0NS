#include "visions/app.h"
#include "visions/population/common.h"
#include "visions/population/volume_voxel.h"
#include "visions/population/vault_voxel.h"
#include "visions/display/native_rows.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>
#include <set>
#include <string>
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
  explicit Instance(unsigned index,size_t capacity=Bytes):words((capacity+3)/4+4,0xa5a5a5a5u),arena(words.data(),capacity),scene(createPopulationScene(index)){require(bool(scene),"factory");}
};
uint64_t render(const Scene& scene,const Palette& palette,std::vector<uint16_t>& pixels){
  RenderContext rc{palette,{0.5f,0.5f}};
  for(int y=0;y<kHeight;++y)scene.renderSpan(0,y,kWidth,pixels.data()+y*kWidth,rc);
  return hashBytes(pixels.data(),pixels.size()*sizeof(uint16_t));
}
void arithmetic(){
  unsigned cases=0;
  for(unsigned a=0;a<=32;++a)for(unsigned b=a;b<=32;++b){uint32_t oracle=0;for(unsigned z=a;z<b;++z)oracle|=uint32_t(1)<<z;require(volumeBand(a,b)==oracle,"band mask");++cases;}
  uint32_t rng=0x4d41534bu;
  for(unsigned i=0;i<100000;++i){const uint32_t source=random32(rng);uint32_t bits=source,restored=0;while(bits){const unsigned lo=volumeFirstBit(bits),hi=volumeRunEnd(bits,lo);require(lo<hi&&hi<=32,"run bounds");const uint32_t mask=volumeBand(lo,hi);require((mask&bits)==mask&&!(mask&restored),"disjoint runs");restored|=mask;bits&=~mask;}require(restored==source,"run reconstruction");}
  require(vaultCoverageOracle(),"actual coverage versus scalar nearest span oracle");
  std::printf("PASS %u masks, 100000 run reconstructions, 16384 scalar coverage spans\n",cases);
}
void cohort(unsigned index,unsigned p,display::NativeRows& worker,std::set<uint64_t>& catalogue){
  Instance a(index),b(index),short_arena(index,Bytes-1);
  const auto& meta=a.scene->info();
  require(!short_arena.scene->init(short_arena.arena,meta.default_seed,p)&&short_arena.arena.failed(),"short arena refusal");
  require(a.scene->init(a.arena,meta.default_seed,p)&&b.scene->init(b.arena,meta.default_seed,p),"init");
  require(a.arena.used()==Bytes&&b.arena.used()==Bytes,"arena budget");
  unsigned multi=0;
  for(unsigned i=0;i<Cells;++i){uint32_t bits=a.words[i];if(bits){const unsigned lo=volumeFirstBit(bits),hi=volumeRunEnd(bits,lo);if(bits&~volumeBand(lo,hi))++multi;}}
  require(multi>32,"actual separated occupied runs in map");
  const auto* bytes=reinterpret_cast<const uint8_t*>(a.words.data());
  const auto* image=bytes+ImageOffset;
  const auto immutable=hashBytes(bytes,ImageOffset);
  Palette palette{};makePalette(2,palette);std::vector<uint16_t> pa(kWidth*kHeight),pb(kWidth*kHeight);
  VaultAudit prev{};require(inspectVault(*a.scene,prev),"route audit");
  unsigned seams=0,suspended_frames=0,maximum_suspended=0,lit_frames=0,peak_lit=0,max_dynamic_columns=0;int descent=0,ascent=0,min_clearance=255;
  std::set<uint64_t> frames,dynamic_states;
  for(unsigned n=1;n<=4096;++n){
    FrameContext f{};f.frame=n;f.params=n<=2500?Parameters{0.5f,0.5f}:n<=3300?Parameters{0,0}:Parameters{1,1};f.horizon_row=n>=3500?115:-1;
    a.scene->update(f);
    if(n<=192){f.compute=&worker;b.scene->update(f);require(a.scene->stateHash()==b.scene->stateHash(),"parallel state");render(*a.scene,palette,pa);render(*b.scene,palette,pb);require(pa==pb,"parallel RGB565");}
    VaultAudit now{};require(inspectVault(*a.scene,now),"route audit");const int step=n<=2500?15:n<=3300?9:21;
    require(now.frame==n&&((now.x_q8-prev.x_q8)&32767)==step,"continuous forward motion");
    require(std::abs(now.y_q8-prev.y_q8)<=32&&std::abs(now.eye-prev.eye)<=2,"continuous lateral/vertical motion");
    require(now.column<Cells,"audit column bounds");
    require((now.occupied&a.words[now.column])==a.words[now.column],"effective occupancy preserves backing solids");
    if(index<VaultKineticMachinaIndex)require(now.occupied==a.words[now.column],"static occupancy unchanged");
    for(int z=0;z<32;++z)if(now.occupied&(uint32_t(1)<<z)){const int clearance=now.eye<z*8?z*8-now.eye:now.eye>z*8+8?now.eye-(z*8+8):0;min_clearance=std::min(min_clearance,clearance);require(clearance>8,"effective static and moving voxel clearance");}
    if(now.x_q8<prev.x_q8)++seams;
    if(n<=2500){descent+=now.eye<prev.eye;ascent+=now.eye>prev.eye;}
    if(index>=VaultKineticMachinaIndex&&n%17==0&&now.dynamic_hash){require(now.dynamic_columns,"procedural moving solid probe");dynamic_states.insert(now.dynamic_hash);max_dynamic_columns=std::max(max_dynamic_columns,now.dynamic_columns);}
    else if(index<VaultKineticMachinaIndex)require(now.dynamic_hash==0&&!now.dynamic_columns,"static Vault dynamic audit");
    if(n%64==0){frames.insert(render(*a.scene,palette,pa));unsigned count=0,lit=0;for(int i=0;i<kWidth*kHeight;++i){const unsigned code=image[i];require(code==0||(code>=1&&code<=124)||(code>=129&&code<=252),"indexed bounds");count+=code>=129;lit+=code&&((unsigned(code&127u)-1u)/31u)==3u;}suspended_frames+=count>0;maximum_suspended=std::max(maximum_suspended,count);lit_frames+=lit>0;peak_lit=std::max(peak_lit,lit);require(hashBytes(bytes,ImageOffset)==immutable,"immutable volume and materials");}
    if(n==240)catalogue.insert(render(*a.scene,palette,pa));
    require(a.arena.used()==Bytes,"frame arena");prev=now;
  }
  require(seams>=1&&frames.size()>=56,"seam and temporal variety");
  require(suspended_frames>=32&&maximum_suspended>=256,"visible separated volumes");
  require(lit_frames>=8&&peak_lit>=16,"visible emissive structures");
  if(index==VaultExpeditionsIndex||index==VaultDeepwaysIndex||(index==VaultSkylinesIndex&&p==2)||(index==VaultInfrastructureIndex&&p==1)||(index==VaultXenoIndex&&p==2)||index==VaultDynamicExpeditionsIndex||index==VaultVelocityDescentsIndex)require(descent>=40&&ascent>=40,"downhill and recovery");
  if(index>=VaultKineticMachinaIndex)require(dynamic_states.size()>=4&&max_dynamic_columns>0,"procedural moving solid states");
  const auto before=prev;a.scene->setHorizonRow(32,{0.5f,0.5f});VaultAudit after{};require(inspectVault(*a.scene,after)&&after.frame==before.frame&&after.x_q8==before.x_q8&&after.eye==before.eye,"view-only horizon");
  require(std::all_of(a.words.begin()+Bytes/4,a.words.end(),[](uint32_t v){return v==0xa5a5a5a5u;}),"arena guard");
  std::printf("%s preset %u: 4096 steps, %u seams, min clearance %d, %u multi-run columns, %zu distinct frames, suspended frames %u max pixels %u, descent/ascent %d/%d, 192 exact parallel frames, emissive frames %u peak %u, dynamic states %zu sampled columns %u\n",meta.id,p,seams,min_clearance,multi,frames.size(),suspended_frames,maximum_suspended,descent,ascent,lit_frames,peak_lit,dynamic_states.size(),max_dynamic_columns);std::fflush(stdout);
}
}
int main(int argc,char** argv){
  arithmetic();display::NativeRows worker;require(worker.begin(),"worker");
  std::set<uint64_t> catalogue;
  if(argc==2&&std::string(argv[1])=="catalogue"){
    Palette palette{};makePalette(2,palette);std::vector<uint16_t> pixels(kWidth*kHeight);
    for(unsigned i=VaultDepthsIndex;i<=VaultVelocityDescentsIndex;++i)for(unsigned p=0;p<3;++p){
      Instance a(i);require(a.scene->init(a.arena,a.scene->info().default_seed,p),"catalogue init");
      for(unsigned n=1;n<=240;++n){FrameContext f{};f.frame=n;f.params={0.5f,0.5f};a.scene->update(f);}
      catalogue.insert(render(*a.scene,palette,pixels));
    }
    require(catalogue.size()==57,"distinct preset outputs");return 0;
  }
  const unsigned n=argc==2?unsigned(std::strtoul(argv[1],nullptr,10)):99;
  require(n<57,"preset selector");cohort(VaultDepthsIndex+n/3,n%3,worker,catalogue);return 0;
}
