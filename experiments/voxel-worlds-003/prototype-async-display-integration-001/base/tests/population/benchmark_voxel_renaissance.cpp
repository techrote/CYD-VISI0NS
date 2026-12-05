#include "visions/app.h"
#include "visions/population/common.h"
#include "visions/display/native_rows.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <memory>
#include <string>
#include <vector>

namespace visions { namespace population {
Scene* makeWorldsRenaissanceReference();
Scene* makeTidelockRenaissanceReference();
Scene* makeWorldsGrouped(unsigned family);
Scene* makeTidelockGrouped();
}}
using namespace visions;
using namespace visions::population;
using Clock = std::chrono::steady_clock;
static void require(bool ok, const char* why) {
  if (!ok) { std::fprintf(stderr,"FAIL %s\n",why); std::exit(1); }
}
struct Mode {
  const char* name;
  bool parallel;
  std::vector<uint8_t> memory;
  Arena arena;
  std::unique_ptr<Scene> scene;
  std::vector<uint16_t> image;
  std::vector<long long> update_ns, raster_ns;
  Mode(const char* n, bool p, Scene* s) :
    name(n),parallel(p),memory(101376),arena(memory.data(),memory.size()),
    scene(s),image(kWidth*kHeight) { require(bool(scene),"factory"); }
};
static long long ns(Clock::time_point a,Clock::time_point b) {
  return std::chrono::duration_cast<std::chrono::nanoseconds>(b-a).count();
}
static long long quantile(std::vector<long long> v,unsigned p) {
  require(!v.empty(),"sample count");
  std::sort(v.begin(),v.end());
  return v[(v.size()*p+99)/100-1];
}
struct Damage { unsigned pixels=0,tiles=0; };
static Damage damage(const std::vector<uint16_t>& a,const std::vector<uint16_t>& b) {
  Damage d;
  for(int ty=0;ty<kHeight;ty+=16) for(int tx=0;tx<kWidth;tx+=16) {
    bool changed=false;
    for(int y=ty;y<ty+16;++y) for(int x=tx;x<tx+16;++x) {
      const auto i=unsigned(y*kWidth+x);
      if(a[i]!=b[i]) { ++d.pixels; changed=true; }
    }
    if(changed)++d.tiles;
  }
  return d;
}
static void cohort(std::ofstream& raw,std::ofstream& summary,
    unsigned family,unsigned preset,unsigned repeat,display::NativeRows& worker) {
  std::vector<std::unique_ptr<Mode>> modes;
  auto add=[&](const char* name,bool parallel,Scene* scene) {
    modes.emplace_back(new Mode(name,parallel,scene));
  };
  auto candidate=[&]() -> Scene* {
    switch(family) {
      case 0:return makeWorlds();
      case 1:return makeTidelock();
      case 2:return makeRenaissance();
      default:return makeExpedition();
    }
  };
  auto reference=[&]() -> Scene* {
    return family==0?makeWorldsRenaissanceReference():makeTidelockRenaissanceReference();
  };
  if(family<2) {
    add("reference-serial",false,reference());
    add("reference-parallel",true,reference());
  }
  add("candidate-serial",false,candidate());
  add("candidate-interleave",true,candidate());
  add("candidate-grouped4",true,family==1?makeTidelockGrouped():makeWorldsGrouped(family==0?0:family-1));
  const auto& info=modes.back()->scene->info();
  static constexpr unsigned palettes[4][3]={{2,1,0},{2,1,0},{2,6,7},{4,0,5}};
  Palette palette{}; makePalette(palettes[family][preset],palette);
  for(auto& m:modes) {
    require(m->scene->init(m->arena,info.default_seed,preset),"scene init");
    require(m->arena.used()==101376,"arena");
  }
  std::vector<uint16_t> previous(kWidth*kHeight);
  std::vector<long long> tile_bytes, changed_pixels;
  display::SerialRows serial;
  // Rotate execution order each frame; two independent repeat initialisations.
  for(unsigned frame=1;frame<=126;++frame) {
    const unsigned start=(frame+repeat)%unsigned(modes.size());
    FrameContext f{}; f.frame=frame; f.time_ms=frame*1000u/60u; f.params={0.5f,0.5f};
    const RenderContext ctx{palette,f.params};
    for(unsigned i=0;i<modes.size();++i) {
      auto& m=*modes[(start+i)%modes.size()];
      f.compute=m.parallel?&worker:nullptr;
      const auto a=Clock::now(); m.scene->update(f); const auto b=Clock::now();
      display::RowExecutor& rows=m.parallel?static_cast<display::RowExecutor&>(worker):static_cast<display::RowExecutor&>(serial);
      for(int y=0;y<kHeight;y+=16)
        rows.render(*m.scene,ctx,{0,y,kWidth,16},m.image.data()+y*kWidth,{});
      const auto c=Clock::now();
      require(m.arena.used()==101376,"frame arena unchanged");
      if(frame>30) { m.update_ns.push_back(ns(a,b)); m.raster_ns.push_back(ns(b,c)); }
    }
    const auto& oracle=*modes.front();
    const auto state=oracle.scene->stateHash();
    const auto hash=hashBytes(oracle.image.data(),oracle.image.size()*sizeof(uint16_t));
    for(const auto& m:modes) {
      require(m->image==oracle.image,"matched RGB565");
    }
    // The archived renderer is a pixel oracle. It predates the current route
    // state-hash contract, so compare state only among like-for-like reference
    // modes and among current serial/interleaved/grouped implementations.
    if(family<2)
      require(modes[0]->scene->stateHash()==modes[1]->scene->stateHash(),
              "reference serial/parallel state");
    const unsigned candidate_begin=family<2?2u:0u;
    const auto candidate_state=modes[candidate_begin]->scene->stateHash();
    for(unsigned i=candidate_begin+1;i<modes.size();++i)
      require(modes[i]->scene->stateHash()==candidate_state,
              "candidate serial/parallel state");
    if(frame>30) {
      const Damage d=damage(previous,oracle.image);
      tile_bytes.push_back(d.tiles*16*16*2);
      changed_pixels.push_back(d.pixels);
      for(const auto& m:modes)
        raw<<VISIONS_SOURCE_SHA<<','<<info.id<<','<<preset<<','<<info.default_seed<<','<<repeat<<','<<(frame-30)
           <<','<<m->name<<','<<m->update_ns.back()<<','<<m->raster_ns.back()<<','
           <<d.pixels<<','<<d.tiles<<','<<(d.tiles*512)<<','<<std::hex<<hash<<','<<state<<std::dec<<'\n';
    }
    previous=oracle.image;
  }
  for(const auto& m:modes) {
    require(m->update_ns.size()==96 && m->raster_ns.size()==96,"96 samples");
    summary<<VISIONS_SOURCE_SHA<<','<<info.id<<','<<preset<<','<<repeat<<','<<m->name
      <<','<<quantile(m->update_ns,50)<<','<<quantile(m->update_ns,95)<<','<<quantile(m->update_ns,99)
      <<','<<quantile(m->raster_ns,50)<<','<<quantile(m->raster_ns,95)<<','<<quantile(m->raster_ns,99)
      <<','<<quantile(changed_pixels,50)<<','<<quantile(tile_bytes,50)<<','<<quantile(tile_bytes,95)
      <<','<<quantile(tile_bytes,99)<<'\n';
    std::printf("%s %u repeat %u %s: update p50=%lld ns, raster p50=%lld ns, changed-tile payload p50=%lld of 153600 bytes\n",
      info.id,preset,repeat,m->name,quantile(m->update_ns,50),quantile(m->raster_ns,50),quantile(tile_bytes,50));
  }
}
int main(int argc,char** argv) {
  require(argc==3,"usage: voxel_renaissance_benchmark RAW.csv SUMMARY.csv");
  require(!VISIONS_SOURCE_DIRTY,"clean source required");
  std::ofstream raw(argv[1]),summary(argv[2]);
  require(bool(raw)&&bool(summary),"output files");
  raw<<"source,scene,preset,seed,repeat,sample,mode,update_ns,raster_ns,changed_pixels,changed_tiles,changed_tile_payload_bytes,frame_hash,state_hash\n";
  summary<<"source,scene,preset,repeat,mode,update_p50_ns,update_p95_ns,update_p99_ns,raster_p50_ns,raster_p95_ns,raster_p99_ns,changed_pixels_p50,changed_tile_bytes_p50,changed_tile_bytes_p95,changed_tile_bytes_p99\n";
  display::NativeRows worker;require(worker.begin(),"native worker");
  for(unsigned family=0;family<4;++family) for(unsigned preset=0;preset<3;++preset)
    for(unsigned repeat=0;repeat<2;++repeat)cohort(raw,summary,family,preset,repeat,worker);
  require(bool(raw)&&bool(summary),"write completed");
  std::puts("PASS: matched native renderer benchmark; LCD transfer NOT RUN");
}
