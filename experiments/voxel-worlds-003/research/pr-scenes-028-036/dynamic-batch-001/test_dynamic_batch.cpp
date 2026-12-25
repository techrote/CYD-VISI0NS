#include "visions/scene.h"
#include "visions/display/native_rows.h"
#include "visions/population/kinetic_voxel.h"
#include "visions/population/aether_voxel.h"
#include "visions/population/hydro_voxel.h"
#include "visions/population/nimbus_voxel.h"
#include "visions/population/radiance_voxel.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace visions { namespace population {
Scene* makeKineticCosmos(); Scene* makeKineticLife(); Scene* makeKineticMachina();
Scene* makeKineticCosmosReference(); Scene* makeKineticLifeReference(); Scene* makeKineticMachinaReference();
Scene* makeAetherStorm(); Scene* makeAetherEcology(); Scene* makeAetherCosmos();
Scene* makeAetherStormReference(); Scene* makeAetherEcologyReference(); Scene* makeAetherCosmosReference();
Scene* makeHydroMirror(); Scene* makeHydroShoals(); Scene* makeHydroRivers();
Scene* makeHydroMirrorReference(); Scene* makeHydroShoalsReference(); Scene* makeHydroRiversReference();
Scene* makeNimbusSkies(); Scene* makeNimbusClimes(); Scene* makeNimbusExpeditions();
Scene* makeNimbusSkiesReference(); Scene* makeNimbusClimesReference(); Scene* makeNimbusExpeditionsReference();
Scene* makeRadiancePolar(); Scene* makeRadianceNebula(); Scene* makeRadianceExpeditions();
Scene* makeRadiancePolarReference(); Scene* makeRadianceNebulaReference(); Scene* makeRadianceExpeditionsReference();
bool inspectKineticReference(const Scene&,KineticAudit&);
bool inspectAetherReference(const Scene&,AetherAudit&);
bool inspectHydroReference(const Scene&,HydroAudit&);
bool inspectNimbusReference(const Scene&,NimbusAudit&);
bool inspectRadianceReference(const Scene&,RadianceAudit&);
}}
using namespace visions;
using namespace visions::population;
using Factory=Scene*(*)();
struct Snapshot { int x=0,y=0,eye=0,terrain=0; uint32_t frame=0,a=0,b=0; bool valid=true; };
using Inspector=bool(*)(const Scene&,Snapshot&);
struct Entry {
  const char* pack; const char* scene;
  Factory candidate,original;
  Inspector candidate_inspect,original_inspect;
  std::vector<std::pair<size_t,size_t>> poison_ranges;
};
void require(bool ok,const char* why){if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(2);}}
bool inspectK(const Scene&s,Snapshot&o){KineticAudit a{};if(!inspectKinetic(s,a))return false;o={a.x_q8,a.y_q8,a.eye,a.ground,a.frame,a.occupied,0,true};return true;}
bool inspectKR(const Scene&s,Snapshot&o){KineticAudit a{};if(!inspectKineticReference(s,a))return false;o={a.x_q8,a.y_q8,a.eye,a.ground,a.frame,a.occupied,0,true};return true;}
bool inspectA(const Scene&s,Snapshot&o){AetherAudit a{};if(!inspectAether(s,a))return false;o={a.x_q8,a.y_q8,a.eye,a.ground,a.frame,a.live,a.projected,a.bins_valid};return true;}
bool inspectAR(const Scene&s,Snapshot&o){AetherAudit a{};if(!inspectAetherReference(s,a))return false;o={a.x_q8,a.y_q8,a.eye,a.ground,a.frame,a.live,a.projected,a.bins_valid};return true;}
bool inspectH(const Scene&s,Snapshot&o){HydroAudit a{};if(!inspectHydro(s,a))return false;o={a.x_q8,a.y_q8,a.eye,a.surface,a.frame,a.wet,a.shallow,a.valid};return true;}
bool inspectHR(const Scene&s,Snapshot&o){HydroAudit a{};if(!inspectHydroReference(s,a))return false;o={a.x_q8,a.y_q8,a.eye,a.surface,a.frame,a.wet,a.shallow,a.valid};return true;}
bool inspectN(const Scene&s,Snapshot&o){NimbusAudit a{};if(!inspectNimbus(s,a))return false;o={a.x_q8,a.y_q8,a.eye,a.ground,a.frame,a.layer0,a.layer1,a.valid};return true;}
bool inspectNR(const Scene&s,Snapshot&o){NimbusAudit a{};if(!inspectNimbusReference(s,a))return false;o={a.x_q8,a.y_q8,a.eye,a.ground,a.frame,a.layer0,a.layer1,a.valid};return true;}
bool inspectR(const Scene&s,Snapshot&o){RadianceAudit a{};if(!inspectRadiance(s,a))return false;o={a.x_q8,a.y_q8,a.eye,a.ground,a.frame,a.active,a.dual,a.valid};return true;}
bool inspectRR(const Scene&s,Snapshot&o){RadianceAudit a{};if(!inspectRadianceReference(s,a))return false;o={a.x_q8,a.y_q8,a.eye,a.ground,a.frame,a.active,a.dual,a.valid};return true;}
struct Instance {
  static constexpr uint32_t Guard=0xa5a5a5a5u;
  std::unique_ptr<Scene> scene; const size_t budget;
  std::vector<uint32_t> words; Arena arena;
  Instance(Factory f,uint32_t seed,unsigned preset)
   :scene(f()),budget(scene?scene->info().state_bytes:0),words((budget+32u)/4u,Guard),arena(words.data(),budget){
    require(bool(scene),"factory allocation");require(budget%4u==0,"arena alignment");
    require(scene->init(arena,seed,preset),"scene init");require(arena.used()==budget,"full arena use");guard();
  }
  uint8_t* bytes(){return reinterpret_cast<uint8_t*>(words.data());}
  void guard()const{for(size_t i=budget/4u;i<words.size();++i)require(words[i]==Guard,"scene arena guard");}
  void poison(const Entry&e,uint8_t v){for(auto r:e.poison_ranges){require(r.first+r.second<=budget,"cache poison range");std::memset(bytes()+r.first,v,r.second);}}
};
class CountedCompute final:public ComputeExecutor{
 public: explicit CountedCompute(display::NativeRows&r):rows(r){}
  unsigned calls=0; void forRows(unsigned n,Function f,void*p)override{++calls;rows.forRows(n,f,p);}
 private: display::NativeRows& rows;
};
std::ofstream inputs,outputs;uint64_t inputOrdinal=0,outputOrdinal=0;
std::string inputTag,checkpoint;
uint32_t bits(float f){uint32_t v=0;std::memcpy(&v,&f,4);return v;}
void logInit(const Entry&e,unsigned preset,uint32_t seed){
 inputs<<inputOrdinal++<<','<<e.pack<<','<<e.scene<<",init,-1,-1,"<<preset<<','<<seed<<",0,0,0,0,-1,0\n";
}
void logBatch(const Entry&e,const char*phase,uint64_t group,unsigned count,const FrameContext*fs){
 inputs<<inputOrdinal++<<','<<e.pack<<','<<e.scene<<','<<phase<<"-batch,"<<group<<",-1,"<<count<<",0,0,0,0,0,0,0\n";
 for(unsigned j=0;j<count;++j){const auto&f=fs[j];inputs<<inputOrdinal++<<','<<e.pack<<','<<e.scene<<','<<phase<<"-context,"<<group<<','<<j<<','<<count<<','<<f.frame<<','<<f.time_ms<<','<<bits(f.dt)<<','<<bits(f.params.x)<<','<<bits(f.params.y)<<','<<f.horizon_row<<','<<(f.compute?1:0)<<'\n';}
}
void logView(const Entry&e,unsigned row,uint32_t frame){
 inputs<<inputOrdinal++<<','<<e.pack<<','<<e.scene<<",view,-1,-1,"<<row<<','<<frame<<",0,0,0,0,"<<row<<",0\n";
}
Palette makePaletteForTest(){Palette p{};for(unsigned i=0;i<256;++i)p.colors[i]=rgb565((i*73u+29u)&255u,(i*151u+61u)&255u,(i*199u+7u)&255u);return p;}
void checkOutputGuards(const std::vector<uint16_t>&p){
 require(p.size()==size_t(kWidth*kHeight+32),"output allocation");for(unsigned i=0;i<16;++i)require(p[i]==0xa55a&&p[p.size()-1-i]==0xa55a,"RGB565 output guards");
}
uint64_t renderPair(const Scene&a,const Scene&b,const Palette&pal,display::NativeRows&rows){
 constexpr size_t Pixels=size_t(kWidth)*kHeight;std::vector<uint16_t>x(Pixels+32,0xa55a),y(Pixels+32,0xa55a);RenderContext rc{pal,{0.2375f,0.8125f}};
 for(int row=0;row<kHeight;++row){int col=0;while(col<kWidth){int n=std::min(1+(col*7+row*11)%47,kWidth-col);a.renderSpan(col,row,n,x.data()+16+row*kWidth+col,rc);col+=n;}}
 rows.render(b,rc,{0,0,kWidth,kHeight},y.data()+16,{});checkOutputGuards(x);checkOutputGuards(y);
 require(std::equal(x.begin()+16,x.begin()+16+Pixels,y.begin()+16),"full native RGB565 equality");return hashBytes(y.data()+16,Pixels*sizeof(uint16_t));
}
struct Counts{uint64_t states=0,contexts=0,poisonRanges=0,images=0,zeroBatches=0;};
void compareState(const Entry&e,Instance&a,Instance&b,uint32_t expected,Counts&s){
 require(a.scene->stateHash()==b.scene->stateHash(),"complete state/cache hash");Snapshot x{},y{};
 require(e.original_inspect(*a.scene,x)&&e.candidate_inspect(*b.scene,y),"scene audit");
 require(x.x==y.x&&x.y==y.y&&x.eye==y.eye&&x.terrain==y.terrain&&x.frame==y.frame&&x.a==y.a&&x.b==y.b&&x.valid==y.valid,"simulation/cache audit");
 require(x.frame==expected,"all contexts advanced once");a.guard();b.guard();++s.states;
}
void fullPair(const Entry&e,Instance&a,Instance&b,const Palette&p,display::NativeRows&r,Counts&s){
 uint64_t h=renderPair(*a.scene,*b.scene,p,r);
 outputs<<outputOrdinal++<<','<<e.pack<<','<<e.scene<<','<<checkpoint<<",0x"<<std::hex<<std::setw(16)<<std::setfill('0')<<h<<",0x"<<std::setw(16)<<b.scene->stateHash()<<std::dec<<std::setfill(' ')<<'\n';
 ++s.images;
}
float parameter(unsigned n){switch(n%13u){case 0:return 0;case 1:return 1;case 2:return -.25f;case 3:return 1.25f;case 4:return std::numeric_limits<float>::quiet_NaN();case 5:return std::numeric_limits<float>::infinity();case 6:return -std::numeric_limits<float>::infinity();case 7:return .13f;case 8:return .37f;case 9:return .5f;case 10:return .72f;case 11:return .91f;default:return .999f;}}
int16_t horizon(unsigned n){static const int16_t x[]={-1,31,32,33,64,97,111,143,144,145};return x[n%10u];}
void applyGroup(const Entry&e,Instance&a,Instance&b,unsigned count,uint32_t&idx,CountedCompute&compute,uint64_t group,Counts&s){
 FrameContext f[4]{};uint32_t before=idx;
 for(unsigned j=0;j<count;++j){unsigned n=idx++;f[j].frame=0xfffff000u+n*3u+unsigned(group);f[j].time_ms=0xfffffff0u+n*117u;f[j].dt=n%4u==0?.001f:n%4u==1?1.0f/60.0f:n%4u==2?.25f:1.0f;
  f[j].params={parameter(n*7u+unsigned(group)),parameter(n*11u+unsigned(group*3u))};f[j].horizon_row=horizon(n*5u+unsigned(group));f[j].compute=((n+unsigned(group))%3u==1u)?nullptr:&compute;}
 logBatch(e,inputTag.c_str(),group,count,f);
 if(!count){uint64_t x=a.scene->stateHash(),y=b.scene->stateHash();require(x==y,"zero batch precondition");b.scene->updateBatch(nullptr,0);require(a.scene->stateHash()==x&&b.scene->stateHash()==y,"zero batch no-op");++s.zeroBatches;}
 else{a.poison(e,0x3c);b.poison(e,0xc3);s.poisonRanges+=e.poison_ranges.size();for(unsigned j=0;j<count;++j)a.scene->update(f[j]);Scene*virtualScene=b.scene.get();virtualScene->updateBatch(f,count);s.contexts+=count;}
 compareState(e,a,b,before+count,s);
}
void controls(const Entry&e,Instance&a,Instance&b,unsigned row,uint32_t frame,const Palette&p,display::NativeRows&r,Counts&s){
 a.scene->setHorizonRow(int16_t(row),{});b.scene->setHorizonRow(int16_t(row),{});compareState(e,a,b,frame,s);
 checkpoint=inputTag+";view-row="+std::to_string(row)+";frame="+std::to_string(frame);logView(e,row,frame);fullPair(e,a,b,p,r,s);
}
void conformance(const Entry&e,const Palette&p,display::NativeRows&r,Counts&s){
 const uint32_t seeds[]={0u,0x1234abcdu,0xffffffffu};
 for(unsigned preset=0;preset<3;++preset)for(unsigned si=0;si<3;++si){Instance a(e.original,seeds[si],preset),b(e.candidate,seeds[si],preset);compareState(e,a,b,0,s);
  inputTag="preset="+std::to_string(preset)+";seed="+std::to_string(seeds[si]);logInit(e,preset,seeds[si]);checkpoint=inputTag+";init";fullPair(e,a,b,p,r,s);
  uint32_t idx=0;CountedCompute compute(r);
  for(unsigned g=0;g<10;++g){applyGroup(e,a,b,g%5u,idx,compute,g,s);checkpoint=inputTag+";group="+std::to_string(g)+";count="+std::to_string(g%5u);fullPair(e,a,b,p,r,s);
   if(g==2||g==6||g==9){const unsigned rows[]={32,144,31};controls(e,a,b,rows[g==2?0:g==6?1:2],idx,p,r,s);}}
  require(compute.calls>0,"joined compute callback");a.guard();b.guard();
 }
}
void route(const Entry&e,const Palette&p,display::NativeRows&r,Counts&s){
 Instance a(e.original,0x89abcdefu,2),b(e.candidate,0x89abcdefu,2);compareState(e,a,b,0,s);
 inputTag="route;seed=2309737967;preset=2";logInit(e,2,0x89abcdefu);checkpoint=inputTag+";init";fullPair(e,a,b,p,r,s);
 Snapshot snap{};require(e.candidate_inspect(*b.scene,snap),"route start audit");int x=snap.x;unsigned wraps=0;uint32_t idx=0;CountedCompute compute(r);
 for(unsigned g=0;g<1024&&!wraps;++g){FrameContext f[4]{};for(unsigned j=0;j<4;++j){unsigned n=idx++;f[j].frame=n;f[j].time_ms=n*17u;f[j].dt=1.0f/60.0f;f[j].params={1,1};f[j].horizon_row=(j&1u)?144:-1;f[j].compute=(j==3||j==1)?&compute:nullptr;}
  logBatch(e,"route",g,4,f);a.poison(e,0x3c);b.poison(e,0xc3);s.poisonRanges+=e.poison_ranges.size();for(auto&c:f)a.scene->update(c);b.scene->updateBatch(f,4);s.contexts+=4;compareState(e,a,b,idx,s);
  Snapshot next{};require(e.candidate_inspect(*b.scene,next),"route audit");if(next.x<x){++wraps;checkpoint=inputTag+";wrap-group="+std::to_string(g);fullPair(e,a,b,p,r,s);}x=next.x;
  if((g&31u)==31u){checkpoint=inputTag+";group="+std::to_string(g);fullPair(e,a,b,p,r,s);}
 }
 require(wraps>0,"Q8 route wrapped");require(compute.calls>0,"route joined compute");
 std::printf("ROUTE %s/%s contexts=%u wraps=%u end_x=%d\n",e.pack,e.scene,idx,wraps,x);
}
int main(int argc,char**argv){
 require(argc==3,"expected input/output CSV paths");inputs.open(argv[1],std::ios::binary);outputs.open(argv[2],std::ios::binary);require(inputs.good()&&outputs.good(),"open hash CSV files");
 inputs<<"ordinal,pack,scene,kind,group,slot,count,frame,time_ms,dt_bits,param_x_bits,param_y_bits,horizon,compute\n";
 outputs<<"ordinal,pack,scene,checkpoint,rgb565_fnv1a64,state_fnv1a64\n";
 display::NativeRows rows;require(rows.begin(),"joined native rows start");Palette p=makePaletteForTest();Counts s{};
 const std::vector<Entry> entries={
  {"kinetic","Cosmos",makeKineticCosmos,makeKineticCosmosReference,inspectK,inspectKR,{{24576,76800}}},
  {"kinetic","Life",makeKineticLife,makeKineticLifeReference,inspectK,inspectKR,{{24576,76800}}},
  {"kinetic","Machina",makeKineticMachina,makeKineticMachinaReference,inspectK,inspectKR,{{24576,76800}}},
  {"aether","Storm",makeAetherStorm,makeAetherStormReference,inspectA,inspectAR,{{14336,6144},{20480,1280},{21760,76800}}},
  {"aether","Ecology",makeAetherEcology,makeAetherEcologyReference,inspectA,inspectAR,{{14336,6144},{20480,1280},{21760,76800}}},
  {"aether","Cosmos",makeAetherCosmos,makeAetherCosmosReference,inspectA,inspectAR,{{14336,6144},{20480,1280},{21760,76800}}},
  {"hydro","Mirror",makeHydroMirror,makeHydroMirrorReference,inspectH,inspectHR,{{16384,76800}}},
  {"hydro","Shoals",makeHydroShoals,makeHydroShoalsReference,inspectH,inspectHR,{{16384,76800}}},
  {"hydro","Rivers",makeHydroRivers,makeHydroRiversReference,inspectH,inspectHR,{{16384,76800}}},
  {"nimbus","Skies",makeNimbusSkies,makeNimbusSkiesReference,inspectN,inspectNR,{{16384,7680},{24064,76800}}},
  {"nimbus","Climes",makeNimbusClimes,makeNimbusClimesReference,inspectN,inspectNR,{{16384,7680},{24064,76800}}},
  {"nimbus","Expeditions",makeNimbusExpeditions,makeNimbusExpeditionsReference,inspectN,inspectNR,{{16384,7680},{24064,76800}}},
  {"radiance","Polar",makeRadiancePolar,makeRadiancePolarReference,inspectR,inspectRR,{{12288,10240},{22528,76800}}},
  {"radiance","Nebula",makeRadianceNebula,makeRadianceNebulaReference,inspectR,inspectRR,{{12288,10240},{22528,76800}}},
  {"radiance","Expeditions",makeRadianceExpeditions,makeRadianceExpeditionsReference,inspectR,inspectRR,{{12288,10240},{22528,76800}}}
 };
 for(const auto&e:entries){conformance(e,p,rows,s);std::printf("PASS %s/%s presets=3 seeds=3 counts=0..4 state+RGB565\n",e.pack,e.scene);}
 for(const auto&e:entries){bool selected=(std::strcmp(e.pack,"kinetic")==0&&std::strcmp(e.scene,"Cosmos")==0)||(std::strcmp(e.pack,"aether")==0&&std::strcmp(e.scene,"Storm")==0)||(std::strcmp(e.pack,"hydro")==0&&std::strcmp(e.scene,"Mirror")==0)||(std::strcmp(e.pack,"nimbus")==0&&std::strcmp(e.scene,"Skies")==0)||(std::strcmp(e.pack,"radiance")==0&&std::strcmp(e.scene,"Polar")==0);if(selected)route(e,p,rows,s);}
 std::printf("PASS exact dynamic batch: state_pairs=%llu full_rgb565=%llu contexts=%llu poison_ranges=%llu zero_batches=%llu\n",
  (unsigned long long)s.states,(unsigned long long)s.images,(unsigned long long)s.contexts,(unsigned long long)s.poisonRanges,(unsigned long long)s.zeroBatches);
 rows.end();inputs.close();outputs.close();return 0;
}
