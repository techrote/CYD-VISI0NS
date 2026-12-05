#include "visions/app.h"
#include "visions/population/common.h"
#include "visions/population/voxel_projection.h"
#include "visions/population/voxel_route_audit.h"
#include <cstring>
#include <set>
#include "visions/display/native_rows.h"
#include <array>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>
namespace visions { namespace population {
Scene* makeWorldsRenaissanceReference();
Scene* makeTidelockRenaissanceReference();
}}
using namespace visions;
using namespace visions::population;
static void require(bool ok, const char* message) {
  if (!ok) { std::fprintf(stderr, "FAIL %s\n", message); std::exit(1); }
}
static void arithmetic() {
  // Exhaust every reachable projection numerator, including signed boundary
  // cases, at both inherited focal lengths and the new 100-unit focal length.
  unsigned long long cases = 0;
  for (int focal : {40, 64, 100, 220}) for (int diff = -255; diff <= 255; ++diff)
    for (int z = 2; z <= 168; ++z) {
      const int n = diff * focal;
      const int q = n / z;
      require(voxelDivideByDepth(n,unsigned(z),65536u/unsigned(z))==q,"single-correction depth division");
      for (int limit : {q-1, q, q+1, -1, 0, 1, 240}) {
        require(voxelVisible(n,z,limit) == (q < limit), "signed visibility");
        ++cases;
      }
    }
  std::printf("visibility arithmetic: %llu cases\n", cases);
  unsigned long long depth_cases = 0;
  for (int focal : {40, 64, 100, 220}) for (int diff=-255;diff<=255;++diff)
    for(int limit=-240;limit<=240;++limit) for(int depth : {2,31,64,124,168}) {
      const int budget=diff*focal;
      const int last=voxelLastDepth(depth,limit,budget);
      require(last>=0 && last<=depth,"last depth bounds");
      if(limit>0) require(last==depth,"positive skyline preserves all depths");
      else {
        if(last>=1) require((-budget)/last<limit,"last depth is visible at height bound");
        if(last<depth) require((-budget)/(last+1)>=limit,"no visible next depth at height bound");
      }
      ++depth_cases;
    }
  std::printf("conservative depth bound: %llu cases\n",depth_cases);
  for (bool grouped : {false, true}) {
    std::array<unsigned,kWidth> seen{};
    for (unsigned work=0; work<kWidth; ++work) {
      const unsigned column=voxelColumn(work,true,grouped);
      require(column<kWidth,"column mapping bounds");
      ++seen[column];
      require(voxelColumn(work,false,grouped)==work,"serial column order");
    }
    for (unsigned count:seen) require(count==1,"column ownership permutation");
  }
  for (unsigned x=0;x<160;++x) {
    require((voxelColumn(x,true,true)&7u)<4u,"grouped first lane ownership");
    require((voxelColumn(x+160,true,true)&7u)>=4u,"grouped second lane ownership");
  }
}
struct Instance {
  std::vector<uint8_t> storage;
  Arena arena;
  std::unique_ptr<Scene> scene;
  explicit Instance(Scene* s) : storage(101376), arena(storage.data(),storage.size()), scene(s) {
    require(bool(scene), "factory");
  }
};
static void compare(Scene* reference, Scene* serial, Scene* parallel,
                    unsigned preset, uint32_t seed, display::NativeRows& worker) {
  Instance a(reference), b(serial), c(parallel);
  for (auto* i : {&a,&b,&c}) {
    require(i->scene->init(i->arena,seed,preset), "scene init");
    require(i->arena.used()==101376, "arena budget");
  }
  Palette palette{};
  makePalette(preset,palette);
  std::array<uint16_t,kWidth> ar{},br{},cr{};
  using Clock=std::chrono::steady_clock;
  std::vector<long long> at,bt,ct;
  for (unsigned frame=0;frame<97;++frame) {
    Parameters p{frame<32?0.0f:frame<64?0.5f:1.0f,
                 frame<32?0.0f:frame<64?0.5f:1.0f};
    if(frame) {
      FrameContext f{}; f.frame=frame; f.params=p;
      auto t0=Clock::now(); a.scene->update(f); auto t1=Clock::now();
      b.scene->update(f); auto t2=Clock::now();
      f.compute=&worker; c.scene->update(f); auto t3=Clock::now();
      at.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(t1-t0).count());
      bt.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(t2-t1).count());
      ct.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(t3-t2).count());
    }
    // The reference implementation predates horizon_override state hashing.
    // Use it as a pixel oracle; compare state hashes only between the two
    // current implementations whose state contracts are intentionally equal.
    require(b.scene->stateHash()==c.scene->stateHash(),
            "optimized serial/parallel state parity");
    RenderContext r{palette,p};
    for(int y=0;y<kHeight;++y) {
      a.scene->renderSpan(0,y,kWidth,ar.data(),r);
      b.scene->renderSpan(0,y,kWidth,br.data(),r);
      c.scene->renderSpan(0,y,kWidth,cr.data(),r);
      require(ar==br, "reference RGB565 parity");
      require(br==cr, "serial/parallel RGB565 parity");
    }
  }
  std::sort(at.begin(),at.end()); std::sort(bt.begin(),bt.end()); std::sort(ct.begin(),ct.end());
  std::printf("%s preset %u seed %u: 97 exact frame/state comparisons; host update ns p50/p95/p99 reference=%lld/%lld/%lld serial=%lld/%lld/%lld parallel=%lld/%lld/%lld\n",
    b.scene->info().id,preset,unsigned(seed),at[48],at[91],at[95],bt[48],bt[91],bt[95],ct[48],ct[91],ct[95]);
}
static void routes() {
  for (unsigned n=0; n<2; ++n) {
    Instance i(n == 0 ? makeRenaissance() : makeExpedition());
    const unsigned preset = n == 0 ? 1 : 0;
    require(i.scene->init(i.arena,i.scene->info().default_seed,preset),"expedition init");
    VoxelRouteAudit previous{};
    require(inspectExpeditionRoute(*i.scene,previous),"route diagnostic");
    unsigned seams=0, downward=0, upward=0;
    int minimum_clearance=255;
    std::set<uint64_t> images;
    Palette palette{}; makePalette(n == 0 ? 6 : 4,palette);
    std::array<uint16_t,kWidth> row{};
    for (unsigned f=1;f<=4096;++f) {
      FrameContext frame{}; frame.frame=f;
      // Hold altitude through a full descent, then exercise extreme changes.
      frame.params={0.5f,f<2700 ? 0.5f : (f<3400 ? 0.0f : 1.0f)};
      i.scene->update(frame);
      VoxelRouteAudit now{};
      require(inspectExpeditionRoute(*i.scene,now),"route diagnostic");
      require(now.frame==f,"frame continuity");
      require(((now.x_q8-previous.x_q8)&32767)==15,"forward Q8 step");
      const int dy=(now.y_q8-previous.y_q8)&32767;
      require(dy<=64 || dy>=32704,"lateral continuity");
      require(std::abs(now.eye-previous.eye)<=2,"vertical continuity");
      const unsigned index=unsigned(((now.y_q8>>8)&127)*128+((now.x_q8>>8)&127));
      const int clearance=now.eye-int(i.storage[index]); // actual arena height map
      require(clearance>8,"actual terrain/water height clearance");
      minimum_clearance=std::min(minimum_clearance,clearance);
      if(now.x_q8<previous.x_q8)++seams;
      if(f<2700) {
        if(now.eye<previous.eye)++downward;
        if(now.eye>previous.eye)++upward;
      }
      if(f%32==0) {
        uint64_t hash=14695981039346656037ull;
        const RenderContext context{palette,frame.params};
        for(int y=0;y<kHeight;++y){
          i.scene->renderSpan(0,y,kWidth,row.data(),context);
          hash=hashBytes(row.data(),row.size()*sizeof(uint16_t),hash);
        }
        images.insert(hash);
      }
      previous=now;
    }
    require(seams>=1 && downward>=35 && upward>=35,"complete periodic descent and recovery");
    require(images.size()>100,"long route image diversity");
    std::printf("%s preset %u: 4096 actual steps, %u seams, minimum clearance %d, descending/ascending steps %u/%u, %zu distinct sampled native frames\n",
      i.scene->info().id,preset,seams,minimum_clearance,downward,upward,images.size());
  }
}
static void landscapes() {
  // Exercise the actual arena and camera on each of the six new routes. The
  // four open-world revisions must retain a useful visible sky at default
  // and higher altitudes; the two intentional canyon routes are exempt.
  for(unsigned family=0;family<2;++family) for(unsigned preset=0;preset<3;++preset) {
    Instance i(family==0 ? makeRenaissance() : makeExpedition());
    const auto& meta=i.scene->info();
    require(i.scene->init(i.arena,meta.default_seed,preset),"landscape init");
    require(i.arena.used()==101376,"landscape arena");
    VoxelRouteAudit prev{};
    require(inspectExpeditionRoute(*i.scene,prev),"landscape audit");
    int min_clearance=255;
    unsigned seams=0, sampled=0, min_sky=kWidth*kHeight;
    std::set<uint64_t> frames;
    const bool open=(family==0 && preset!=1)||(family==1 && preset==2);
    for(unsigned f=1;f<=4096;++f) {
      FrameContext frame{}; frame.frame=f;
      frame.params={f<1025 ? 0.0f : f<2049 ? 1.0f : 0.5f,
                    f<1025 ? 0.0f : f<2049 ? 1.0f : 0.5f};
      i.scene->update(frame);
      VoxelRouteAudit now{};
      require(inspectExpeditionRoute(*i.scene,now),"landscape route audit");
      const int step=f<1025 ? 9 : f<2049 ? 21 : 15;
      require(((now.x_q8-prev.x_q8)&32767)==step,"landscape forward step");
      const int dy=(now.y_q8-prev.y_q8)&32767;
      require(dy<=64 || dy>=32704,"landscape lateral continuity");
      require(std::abs(now.eye-prev.eye)<=2,"landscape eye continuity");
      const unsigned index=unsigned(((now.y_q8>>8)&127)*128+((now.x_q8>>8)&127));
      const int clearance=now.eye-int(i.storage[index]);
      require(clearance>8,"landscape terrain/water clearance");
      min_clearance=std::min(min_clearance,clearance);
      if(now.x_q8<prev.x_q8) ++seams;
      if(f%64==0) {
        const auto* image=i.storage.data()+16384+8192;
        const unsigned sky=unsigned(std::count(image,image+kWidth*kHeight,uint8_t(0)));
        if(f>=1152 && open) {
          // This is a geometric occlusion guard, not an aesthetic score.
          require(sky>=kWidth*kHeight/10,"open landscape sky occlusion");
          min_sky=std::min(min_sky,sky);
          ++sampled;
        }
        frames.insert(hashBytes(image,kWidth*kHeight));
      }
      require(i.arena.used()==101376,"landscape frame allocation");
      prev=now;
    }
    require(seams>=1,"landscape seam traversal");
    require(frames.size()>=56,"landscape sampled temporal diversity");
    std::printf("%s preset %u: 4096 steps, %u seams, clearance %d, %zu distinct indexed frames, open sky samples %u minimum %u pixels\n",
      meta.id,preset,seams,min_clearance,frames.size(),sampled,sampled?min_sky:0);
  }
}
int main(int argc, char** argv) {
  if(argc==2 && std::strcmp(argv[1],"--routes")==0){routes();landscapes();return 0;}
  arithmetic();
  display::NativeRows worker;
  require(worker.begin(),"worker start");
  for(unsigned p=0;p<3;++p) {
    compare(makeWorldsRenaissanceReference(),makeWorlds(),makeWorlds(),p,kInfo[WorldsIndex].default_seed,worker);
    compare(makeTidelockRenaissanceReference(),makeTidelock(),makeTidelock(),p,kInfo[TidelockIndex].default_seed,worker);
    compare(makeRenaissance(),makeRenaissance(),makeRenaissance(),p,kInfo[RenaissanceIndex].default_seed,worker);
    compare(makeExpedition(),makeExpedition(),makeExpedition(),p,kInfo[ExpeditionIndex].default_seed,worker);
  }
  for(auto factory : {makeRenaissance, makeExpedition}) {
    std::vector<uint8_t> storage(101375);
    Arena arena(storage.data(),storage.size());
    std::unique_ptr<Scene> scene(factory());
    require(bool(scene),"refusal factory");
    require(!scene->init(arena,123,0) && arena.failed(),"short arena refused");
  }
  return 0;
}
