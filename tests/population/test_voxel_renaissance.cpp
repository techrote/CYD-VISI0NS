#include "visions/app.h"
#include "visions/population/common.h"
#include "visions/population/voxel_projection.h"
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
  for (int focal : {40, 100, 220}) for (int diff = -255; diff <= 255; ++diff)
    for (int z = 2; z <= 168; ++z) {
      const int n = diff * focal;
      const int q = n / z;
      for (int limit : {q-1, q, q+1, -1, 0, 1, 240}) {
        require(voxelVisible(n,z,limit) == (q < limit), "signed visibility");
        ++cases;
      }
    }
  std::printf("visibility arithmetic: %llu cases\n", cases);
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
    require(a.scene->stateHash()==b.scene->stateHash() &&
            b.scene->stateHash()==c.scene->stateHash(), "state parity");
    RenderContext r{palette,p};
    for(int y=0;y<kHeight;++y) {
      a.scene->renderSpan(0,y,kWidth,ar.data(),r);
      b.scene->renderSpan(0,y,kWidth,br.data(),r);
      c.scene->renderSpan(0,y,kWidth,cr.data(),r);
      require(ar==br && br==cr, "RGB565 parity");
    }
  }
  std::sort(at.begin(),at.end()); std::sort(bt.begin(),bt.end()); std::sort(ct.begin(),ct.end());
  std::printf("%s preset %u seed %u: 97 exact frame/state comparisons; host update ns p50/p95/p99 reference=%lld/%lld/%lld serial=%lld/%lld/%lld parallel=%lld/%lld/%lld\n",
    b.scene->info().id,preset,unsigned(seed),at[48],at[91],at[95],bt[48],bt[91],bt[95],ct[48],ct[91],ct[95]);
}
int main() {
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
