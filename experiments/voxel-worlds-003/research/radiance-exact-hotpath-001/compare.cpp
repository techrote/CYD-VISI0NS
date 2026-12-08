#include "visions/app.h"
#include "visions/population/common.h"
#include "visions/population/radiance_voxel.h"
#include "visions/display/native_rows.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace visions::population {
Scene* makeRadiancePolarReference();
Scene* makeRadianceNebulaReference();
Scene* makeRadianceExpeditionsReference();
bool inspectRadianceReference(const Scene&, RadianceAudit&);
bool radianceOracleReference();
}

namespace {
using namespace visions;
using namespace visions::population;
constexpr size_t ArenaBytes=101376;
constexpr size_t BaselineUsed=99328;
#if defined(VISIONS_RADIANCE_EXACT_HOTPATH) || defined(VISIONS_RADIANCE_EXACT_PREPARE_RAYS)
constexpr size_t CandidateUsed=99584;
#else
constexpr size_t CandidateUsed=99328;
#endif
using Factory=Scene* (*)();
const std::array<Factory,3> referenceFactories={makeRadiancePolarReference,makeRadianceNebulaReference,makeRadianceExpeditionsReference};
const std::array<Factory,3> candidateFactories={makeRadiancePolar,makeRadianceNebula,makeRadianceExpeditions};
const char* const families[]={"polar","nebula","expeditions"};
void require(bool ok,const char* why){if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
std::string hex(uint64_t n){std::ostringstream out;out<<std::hex<<std::setfill('0')<<std::setw(16)<<n;return out.str();}
struct Instance {
 std::vector<uint32_t> words;
 Arena arena;
 std::unique_ptr<Scene> scene;
 explicit Instance(Factory factory):words(ArenaBytes/sizeof(uint32_t)+8,0xa55aa55au),arena(words.data(),ArenaBytes),scene(factory()) {require(bool(scene),"scene factory");}
 void guard()const{for(size_t i=arena.used()/sizeof(uint32_t);i<ArenaBytes/sizeof(uint32_t);++i)require(words[i]==0xa55aa55au,"unused arena guard");for(size_t i=ArenaBytes/sizeof(uint32_t);i<words.size();++i)require(words[i]==0xa55aa55au,"arena guard");}
};
struct Input { Parameters params; int16_t horizon; };
Input inputAt(unsigned n){
 if(n<8)return {{0.5f,0.5f},-1};
 if(n<16)return {{0.0f,1.0f},32};
 if(n<24)return {{1.0f,0.0f},144};
 if(n<32)return {{0.25f,0.8f},73};
 if(n<40)return {{0.9f,0.1f},115};
 return {{0.75f,0.65f},-1};
}
uint64_t render(const Scene& scene,const Palette& palette,Parameters params,int16_t horizon,std::vector<uint16_t>& pixels){
 const RenderContext context{palette,params,horizon};
 for(int y=0;y<kHeight;++y)scene.renderSpan(0,y,kWidth,pixels.data()+size_t(y)*kWidth,context);
 return hashBytes(pixels.data(),pixels.size()*sizeof(uint16_t));
}
void comparePair(Instance& baseline,Instance& candidate,const Palette& palette,Parameters params,int16_t horizon,
 unsigned family,unsigned preset,unsigned seed_index,unsigned parallel,const char* phase,unsigned ordinal,
 std::ofstream& record,std::vector<uint16_t>& a,std::vector<uint16_t>& b,unsigned& compared){
 require(baseline.scene->stateHash()==candidate.scene->stateHash(),"native state hash parity");
 RadianceAudit ra{},ca{};
 require(inspectRadianceReference(*baseline.scene,ra)&&inspectRadiance(*candidate.scene,ca),"camera audit available");
 require(ra.x_q8==ca.x_q8&&ra.y_q8==ca.y_q8&&ra.eye==ca.eye&&ra.ground==ca.ground&&ra.frame==ca.frame&&ra.active==ca.active&&ra.dual==ca.dual&&ra.valid==ca.valid,"camera/emission audit parity");
 const uint64_t ah=render(*baseline.scene,palette,params,horizon,a),ch=render(*candidate.scene,palette,params,horizon,b);
 require(a==b,"complete native RGB565 frame parity");
 baseline.guard();candidate.guard();
 record<<families[family]<<','<<preset<<','<<seed_index<<','<<parallel<<','<<phase<<','<<ordinal<<','
  <<ra.frame<<','<<hex(ah)<<','<<hex(ch)<<','<<hex(baseline.scene->stateHash())<<','
  <<hex(candidate.scene->stateHash())<<','<<baseline.arena.used()<<','<<candidate.arena.used()<<'\n';
 ++compared;
}
FrameContext contextAt(unsigned n,ComputeExecutor* compute){const auto i=inputAt(n);FrameContext f{};f.frame=n+1;f.params=i.params;f.horizon_row=i.horizon;f.compute=compute;return f;}
void cohort(unsigned family,unsigned preset,unsigned seed_index,bool parallel,display::NativeRows& worker,std::ofstream& record,unsigned& compared){
 Instance baseline(referenceFactories[family]),candidate(candidateFactories[family]);
 const uint32_t seed=seed_index==0?0u:0x51a7c0deu^(family*0x10201u+preset*0x101u);
 require(baseline.scene->init(baseline.arena,seed,preset)&&candidate.scene->init(candidate.arena,seed,preset),"init with full 101376-byte arena");
 require(baseline.arena.used()==BaselineUsed,"baseline arena use");
 require(candidate.arena.used()==CandidateUsed,"candidate arena use");
 require(candidate.scene->info().state_bytes==CandidateUsed,"candidate reports actual arena use");
 Palette palette{};makePalette((family*3+preset+seed_index)%8,palette);
 std::vector<uint16_t> a(kWidth*kHeight),b(kWidth*kHeight);
 const auto first=inputAt(0);
 comparePair(baseline,candidate,palette,first.params,first.horizon,family,preset,seed_index,unsigned(parallel),"init",0,record,a,b,compared);
 for(unsigned n=0;n<48;++n){FrameContext f=contextAt(n,parallel?static_cast<ComputeExecutor*>(&worker):nullptr);baseline.scene->update(f);candidate.scene->update(f);
  const auto input=inputAt(n);comparePair(baseline,candidate,palette,input.params,input.horizon,family,preset,seed_index,unsigned(parallel),"update",n+1,record,a,b,compared);}
 for(unsigned count=1;count<=4;++count){FrameContext frames[4]{};for(unsigned i=0;i<count;++i)frames[i]=contextAt(48+4*(count-1)+i,(i&1)?static_cast<ComputeExecutor*>(&worker):nullptr);frames[count-1].compute=parallel?static_cast<ComputeExecutor*>(&worker):nullptr;
  baseline.scene->updateBatch(frames,count);candidate.scene->updateBatch(frames,count);const auto input=inputAt(48+4*(count-1)+count-1);
  comparePair(baseline,candidate,palette,input.params,input.horizon,family,preset,seed_index,unsigned(parallel),"batch",count,record,a,b,compared);}
 for(int16_t horizon:{int16_t(32),int16_t(144),int16_t(-1)}){baseline.scene->setHorizonRow(horizon,{0.5f,0.5f});candidate.scene->setHorizonRow(horizon,{0.5f,0.5f});
  comparePair(baseline,candidate,palette,{0.5f,0.5f},horizon,family,preset,seed_index,unsigned(parallel),"horizon",unsigned(horizon<0?0:horizon),record,a,b,compared);}
}
}

int main(int argc,char** argv){
 using namespace visions;
 require(argc==2,"output CSV path required");
 require(population::radianceOracleReference(),"frozen baseline arithmetic oracle");
 require(population::radianceOracle(),"candidate exact arithmetic oracle");
 display::NativeRows worker;require(worker.begin(),"native compute worker startup");
 std::ofstream record(argv[1],std::ios::trunc);require(bool(record),"open evidence CSV");
 record<<"family,preset,seed_index,compute,phase,ordinal,frame,baseline_rgb565_hash,candidate_rgb565_hash,baseline_state_hash,candidate_state_hash,baseline_arena_bytes,candidate_arena_bytes\n";
 unsigned compared=0;
 for(unsigned family=0;family<3;++family)for(unsigned preset=0;preset<3;++preset)for(unsigned seed_index=0;seed_index<2;++seed_index)for(unsigned parallel=0;parallel<2;++parallel)
  cohort(family,preset,seed_index,parallel!=0,worker,record,compared);
 require(compared==2016,"expected comparison matrix size");
 record.close();worker.end();
 std::printf("PASS exact Radiance comparison: %u whole RGB565/state/audit pairs; 9 presets, 2 seeds, serial/parallel, 48 updates, batch counts 1..4, horizons 32/144/default; candidate arena %zu/101376 bytes\n",compared,CandidateUsed);
 return 0;
}
