#include "visions/app.h"
#include "visions/population/common.h"
#include "visions/population/prism_voxel.h"
#include "visions/display/native_rows.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <set>
#include <vector>
using namespace visions;
using namespace visions::population;
namespace {
constexpr size_t Bytes=98400,ImageOffset=12000,GlowOffset=ImageOffset+76800;
constexpr unsigned Loop=512*256;
void require(bool v,const char* why){if(!v){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
struct Instance {
 std::vector<uint32_t> storage;Arena arena;std::unique_ptr<Scene> scene;
 Instance(unsigned id,size_t capacity=Bytes):storage((capacity+3)/4+4,0xa5a5a5a5u),arena(storage.data(),capacity),scene(createPopulationScene(id)){require(bool(scene),"factory");}
};
uint64_t render(const Scene& s,const Palette& p,std::vector<uint16_t>& image){RenderContext r{p,{0.5f,0.5f}};for(int y=0;y<kHeight;++y)s.renderSpan(0,y,kWidth,image.data()+y*kWidth,r);return hashBytes(image.data(),image.size()*2);}
void cohort(unsigned id,unsigned p){
 require(prismOracle(),"arithmetic and clipping oracle");
 Instance a(id),b(id),shortArena(id,Bytes-1);const auto& meta=a.scene->info();
 require(!shortArena.scene->init(shortArena.arena,meta.default_seed,p)&&shortArena.arena.failed(),"short arena refusal");
 require(a.scene->init(a.arena,meta.default_seed,p)&&b.scene->init(b.arena,meta.default_seed,p),"init");
 require(a.arena.used()==Bytes&&b.arena.used()==Bytes,"arena budget");
 const auto* bytes=reinterpret_cast<const uint8_t*>(a.storage.data());const auto* core=bytes+ImageOffset;const auto* glow=bytes+GlowOffset;
 Palette palette{};makePalette(2,palette);std::vector<uint16_t> pa(kWidth*kHeight),pb(kWidth*kHeight);
 display::NativeRows worker;require(worker.begin(),"worker");PrismAudit prev{};require(inspectPrism(*a.scene,prev),"audit");
 unsigned seams=0,down=0,up=0,peak=0,peakSegments=0,minGlow=4800;std::set<uint64_t> frames,cores;
 for(unsigned n=1;n<=4096;++n){FrameContext f{};f.frame=n;f.params=n<=2500?Parameters{0.5f,0.5f}:n<=3300?Parameters{0,0}:Parameters{1,1};f.horizon_row=n>=3500?112:-1;
  a.scene->update(f);if(n<=192){f.compute=&worker;b.scene->update(f);require(a.scene->stateHash()==b.scene->stateHash(),"parallel state");render(*a.scene,palette,pa);render(*b.scene,palette,pb);require(pa==pb,"parallel RGB565");}
  PrismAudit now{};require(inspectPrism(*a.scene,now),"audit");const unsigned step=n<=2500?64:n<=3300?40:88;
  require(now.frame==n&&(now.travel+Loop-prev.travel)%Loop==step,"continuous travel");require(std::abs(now.eye-prev.eye)<=1,"vertical continuity");
  require(now.segments>0&&now.segments<=1200&&!now.discarded,"bounded visible segment admission");peakSegments=std::max(peakSegments,now.segments);
  seams+=now.travel<prev.travel;down+=now.eye<prev.eye;up+=now.eye>prev.eye;
  if(n%64==0){frames.insert(render(*a.scene,palette,pa));cores.insert(hashBytes(core,76800));unsigned lit=0,g=0,dual=0;for(int i=0;i<76800;++i){lit+=core[i]!=0;dual+=(core[i]>>4)&&(core[i]&15u);}for(int i=0;i<4800;++i)g+=glow[i]!=0;require(lit>=100&&dual>0&&g>0,"visible geometry and bloom");peak=std::max(peak,lit);minGlow=std::min(minGlow,g);
   const auto state=a.scene->stateHash();RenderContext r{palette,{0.5f,0.5f}};for(int y:{0,17,119,239})for(int x=0;x<kWidth;x+=13){const int len=std::min(13,kWidth-x);uint16_t buf[15]={};buf[0]=buf[len+1]=0x55aa;a.scene->renderSpan(x,y,len,buf+1,r);require(buf[0]==0x55aa&&buf[len+1]==0x55aa,"span guards");for(int j=0;j<len;++j)require(buf[j+1]==pa[y*kWidth+x+j],"span partition parity");}require(state==a.scene->stateHash(),"render purity");}
  require(a.arena.used()==Bytes,"arena stable");prev=now;
 }
 require(seams>=1&&frames.size()>=56&&cores.size()>=56,"temporal diversity and seamless loop");if((id==PrismExpeditionsIndex||id==PrismVoyagesIndex||id==PrismGravityIndex||id==PrismInfinityIndex||id==PrismDeepflightIndex)&&p==2)require(down>=64&&up>=64,"descent and recovery");
 if((id==PrismTunnelWarsIndex&&p==0)||(id==PrismArcadeFluxIndex&&p==2))require(down>=100&&up>=100,"arcade descent and recovery");
 if(id==PrismBattlezoneHorizonsIndex)require(!down&&!up,"stable battlefield horizon datum");
 if(id==PrismPlanetaryIndex&&p!=1)require(down>=120&&up>=120,"planetary descent and recovery");
 if(id==PrismVectorRacingIndex&&p==2)require(down>=30&&up>=30,"rolling track altitude");
 a.scene->setHorizonRow(32,{0.5f,0.5f});PrismAudit after{};require(inspectPrism(*a.scene,after)&&after.travel==prev.travel&&after.frame==prev.frame&&after.eye==prev.eye,"view-only horizon");
 require(std::all_of(a.storage.begin()+Bytes/4,a.storage.end(),[](uint32_t x){return x==0xa5a5a5a5u;}),"arena guards");
 std::printf("%s %u: 4096 steps, %u seams, %zu unique RGB565 samples, %zu distinct cores, max %u segments, max %u core pixels, min %u glow cells, descent/ascent %u/%u, 192 exact parallel frames\n",meta.id,p,seams,frames.size(),cores.size(),peakSegments,peak,minGlow,down,up);
}
}
int main(int argc,char** argv){const unsigned n=argc==2?unsigned(std::strtoul(argv[1],nullptr,10)):99;require(n<81,"preset selector");cohort(PrismGatesIndex+n/3,n%3);return 0;}
