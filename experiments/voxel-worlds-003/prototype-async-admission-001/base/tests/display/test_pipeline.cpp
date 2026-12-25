#include "visions/display/pipeline.h"
#include "visions/display/native_rows.h"
#include "visions/display/damage.h"
#include "compute_checks.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

using namespace visions;
using namespace visions::display;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); std::abort(); } } while (0)

namespace {
constexpr size_t FramePixels = static_cast<size_t>(kWidth) * kHeight;
constexpr uint16_t Guard = 0xb7e3;
class Pattern final : public Scene {
 public:
  unsigned phase = 0;
  int changed_x = -1, changed_y = -1;
  const SceneInfo& info() const override {
    static const SceneInfo i{"display-pattern", "Display pattern", "qualification", "Asymmetric RGB565 fixture", "X", "Y", {"A","B","C"}, 0, 1};
    return i;
  }
  bool init(Arena&, uint32_t seed, unsigned) override { phase = seed; return true; }
  void update(const FrameContext& f) override { phase = f.frame; }
  uint16_t pixel(int x, int y, const RenderContext& r) const {
    return static_cast<uint16_t>(r.palette[(x * 7 + y * 11 + phase) & 255] ^
                                  ((x == changed_x && y == changed_y) ? 0xffff : 0));
  }
  void renderSpan(int x, int y, int count, uint16_t* out, const RenderContext& r) const override {
    CHECK(x >= 0 && count >= 0 && x + count <= kWidth && y >= 0 && y < kHeight);
    for (int i = 0; i < count; ++i) out[i] = pixel(x+i,y,r);
  }
  uint64_t stateHash() const override { return phase; }
};
class Border final : public SpanCompositor {
 public:
  void compose(int x, int y, int count, uint16_t* out) const override {
    for (int i=0;i<count;++i) if (y == 3 || x+i == 7) out[i] = 0xf81f;
  }
};
class DelayedSink final : public Sink {
 public:
  std::vector<uint16_t> screen = std::vector<uint16_t>(FramePixels, 0);
  uint16_t* pending = nullptr;
  Rect pending_rect;
  uint64_t pending_hash = 0;
  bool swap = false;
  bool active = false;
  bool fail_begin = false;
  int reject_at = -1, fail_wait_at = -1;
  unsigned accepted = 0, waits = 0, begins = 0, ends = 0;
  bool beginFrame() override {
    CHECK(!active && !pending);
    ++begins;
    if (fail_begin) return false;
    active = true; return true;
  }
  bool submit(Rect r, uint16_t* pixels) override {
    CHECK(active && !pending);
    if (static_cast<int>(accepted) == reject_at) return false;
    ++accepted;
    pending_rect = r; pending = pixels;
    if (swap) for (int i=0;i<r.width*r.height;++i) pixels[i] = static_cast<uint16_t>((pixels[i]<<8)|(pixels[i]>>8));
    pending_hash = hashBytes(pixels, static_cast<size_t>(r.width)*r.height*sizeof(uint16_t));
    return true;
  }
  bool wait() override {
    CHECK(active && pending);
    CHECK(pending_hash == hashBytes(pending, static_cast<size_t>(pending_rect.width)*pending_rect.height*sizeof(uint16_t)));
    for (int row=0;row<pending_rect.height;++row)
      for (int x=0;x<pending_rect.width;++x) {
        uint16_t p = pending[row*pending_rect.width+x];
        if (swap) p = static_cast<uint16_t>((p<<8)|(p>>8));
        screen[(pending_rect.y+row)*kWidth+pending_rect.x+x]=p;
      }
    pending=nullptr;
    return static_cast<int>(waits++) != fail_wait_at;
  }
  void endFrame() override { CHECK(active && !pending); active=false; ++ends; }
};
struct Buffers {
  size_t capacity;
  std::vector<uint16_t> first, second;
  explicit Buffers(size_t cap) : capacity(cap),first(cap+8,Guard),second(cap+8,Guard) {}
  uint16_t* a() { return first.data()+4; }
  uint16_t* b() { return second.data()+4; }
  void check() const {
    for (int i=0;i<4;++i) {
      CHECK(first[i]==Guard && second[i]==Guard);
      CHECK(first[capacity+4+i]==Guard && second[capacity+4+i]==Guard);
    }
  }
};
uint64_t fakeClock(void* context) { return static_cast<std::atomic<uint64_t>*>(context)->fetch_add(1); }
Palette palette() {
  Palette p{};
  for (unsigned i=0;i<256;++i) p.colors[i]=rgb565(i,255-i,(i*13)&255);
  return p;
}
void compare(const DelayedSink& sink, const Pattern& scene, const RenderContext& r, const Border* border=nullptr) {
  for (int y=0;y<kHeight;++y) for (int x=0;x<kWidth;++x) {
    uint16_t expected=scene.pixel(x,y,r);
    if (border) border->compose(x,y,1,&expected);
    CHECK(sink.screen[y*kWidth+x] == expected);
  }
}
void testStrips() {
  Palette p=palette(); RenderContext r{p,{}}; Pattern scene; Border border;
  SerialRows serial; NativeRows parallel;
  CHECK(parallel.begin());
  std::atomic<uint64_t> ticks{0}; Clock clock{fakeClock,&ticks};
  for (bool two_cores : {false,true}) for (unsigned strip : {1u,4u,7u,8u,16u,32u}) {
    Buffers b(kWidth*strip); Pipeline pipeline; DelayedSink sink; sink.swap=true;
    const Config cfg{strip==1?Mode::Scanline:Mode::Strips,strip,16,16};
    CHECK(pipeline.configure(cfg,b.a(),b.b(),b.capacity));
    CHECK(pipeline.scratchBytes()==4*b.capacity);
    RowExecutor& executor=two_cores?static_cast<RowExecutor&>(parallel):static_cast<RowExecutor&>(serial);
    for (unsigned frame=0;frame<5;++frame) {
      scene.phase=frame*17;
      FrameStats s;
      CHECK(pipeline.present(scene,r,sink,executor,s,clock,&border));
      CHECK(s.completed && s.timing_enabled && s.present_us>0);
      CHECK(s.generated_pixels==FramePixels && s.transmitted_pixels==FramePixels);
      CHECK(s.submissions==(kHeight+strip-1)/strip);
      CHECK(!sink.pending && sink.begins==sink.ends);
      compare(sink,scene,r,&border); b.check();
    }
  }
  parallel.end(); CHECK(!parallel.ready());
  CHECK(parallel.begin()); parallel.end();
}
void testComputeJobs() {
  NativeRows worker;
  visions::display::test::qualifyComputeRanges(worker,false);
  Palette p=palette();RenderContext context{p,{}};Pattern scene;
  std::array<uint16_t,kWidth*7> pixels{};
  for(unsigned lifecycle=0;lifecycle<5;++lifecycle) {
    CHECK(worker.begin());
    for(unsigned iteration=0;iteration<9;++iteration) {
      visions::display::test::qualifyComputeRanges(worker,true);
      scene.phase=lifecycle*97+iteration*31;
      worker.render(scene,context,{0,11,kWidth,7},pixels.data(),{});
      for(int y=0;y<7;++y)for(int x=0;x<kWidth;++x)
        CHECK(pixels[y*kWidth+x]==scene.pixel(x,y+11,context));
      visions::display::test::qualifyComputeCase(worker,257,true,scene.phase);
    }
    worker.end();
    visions::display::test::qualifyComputeRanges(worker,false);
  }
}
void testConfiguration() {
  Buffers b(kWidth*8); Pipeline p;
  CHECK(!p.configure({},nullptr,b.b(),b.capacity));
  CHECK(!p.configure({},b.a(),b.a(),b.capacity));
  CHECK(!p.configure({},b.a(),b.a()+1,b.capacity));
  CHECK(!p.configure({},b.a(),b.b(),319));
  CHECK(!p.configure({Mode::Scanline,1,16,16},b.a(),b.b(),321));
  CHECK(!p.configure({Mode::Strips,0,16,16},b.a(),b.b(),b.capacity));
  CHECK(!p.configure({Mode::Strips,33,16,16},b.a(),b.b(),b.capacity));
  CHECK(!p.configure({static_cast<Mode>(255),8,16,16},b.a(),b.b(),b.capacity));
  CHECK(!p.configure({Mode::DirtyTiles,8,16,16},b.a(),b.b(),b.capacity));
  CHECK(p.configure({},b.a(),b.b(),b.capacity));
  CHECK(!p.configure({Mode::DirtyTiles,8,0,16},b.a(),b.b(),b.capacity,b.a(),FramePixels));
  CHECK(p.config().mode==Mode::Strips);
}
void testSingleRowReference() {
  Palette p=palette(); RenderContext r{p,{}}; Pattern scene;
  Buffers b(kWidth); Pipeline pipeline; DelayedSink sink; SerialRows serial; FrameStats s;
  CHECK(pipeline.configure({Mode::Scanline,1,16,16},b.a(),nullptr,b.capacity));
  CHECK(pipeline.scratchBytes()==640);
  CHECK(pipeline.present(scene,r,sink,serial,s));
  CHECK(s.submissions==240 && sink.waits==240);
  compare(sink,scene,r); b.check();
}
void testDirtyTiles() {
  Palette p=palette(); RenderContext r{p,{}}; Pattern scene;
  Buffers b(32*19); std::vector<uint16_t> cache(FramePixels,Guard);
  Pipeline pipeline; DelayedSink sink; sink.swap=true; SerialRows serial; FrameStats s;
  CHECK(pipeline.configure({Mode::DirtyTiles,8,32,19},b.a(),b.b(),b.capacity,cache.data(),cache.size()));
  CHECK(pipeline.present(scene,r,sink,serial,s));
  CHECK(s.transmitted_pixels==FramePixels); compare(sink,scene,r);
  CHECK(pipeline.present(scene,r,sink,serial,s));
  CHECK(s.generated_pixels==FramePixels && s.transmitted_pixels==0 && s.submissions==0 && s.skipped_tiles==130);
  scene.changed_x=319; scene.changed_y=239;
  CHECK(pipeline.present(scene,r,sink,serial,s));
  CHECK(s.submissions==1 && s.transmitted_pixels==32*12); compare(sink,scene,r);
  pipeline.invalidate();
  CHECK(pipeline.present(scene,r,sink,serial,s)); CHECK(s.transmitted_pixels==FramePixels);
  // Dirty cache must be invalidated after partial transmission failure.
  scene.phase=17; sink.reject_at=static_cast<int>(sink.accepted)+4;
  CHECK(!pipeline.present(scene,r,sink,serial,s)); CHECK(!sink.pending && !sink.active && !s.completed);
  sink.reject_at=-1;
  CHECK(pipeline.present(scene,r,sink,serial,s)); CHECK(s.transmitted_pixels==FramePixels); compare(sink,scene,r); b.check();
}
void testDamage() {
  Palette p=palette(); RenderContext r{p,{}}; Pattern scene;
  Buffers b(kWidth*8); Pipeline pipeline; DelayedSink sink; SerialRows serial; FrameStats s;
  CHECK(pipeline.configure({Mode::Damage,8,16,16},b.a(),b.b(),b.capacity));
  CHECK(pipeline.present(scene,r,sink,serial,s)); compare(sink,scene,r);
  scene.changed_x=319;scene.changed_y=239;
  const Rect damage[]={{315,236,20,20},{INT_MAX,INT_MAX,INT_MAX,INT_MAX},{INT_MIN,0,12,24},{-5,-5,7,7}};
  CHECK(pipeline.present(scene,r,sink,serial,s,{},nullptr,{},damage,4));
  CHECK(s.transmitted_pixels==24); compare(sink,scene,r);
  CHECK(pipeline.present(scene,r,sink,serial,s,{},nullptr,{},damage,0));
  CHECK(s.generated_pixels==0 && s.transmitted_pixels==0 && s.completed);
  CHECK(!pipeline.present(scene,r,sink,serial,s,{},nullptr,{},damage,1025));
  CHECK(clipped({-5,-5,INT_MAX,INT_MAX}).width==kWidth);
  CHECK(clipped({INT_MIN,INT_MIN,INT_MAX,INT_MAX}).width==0);
  b.check();
}
void testFailureDrain() {
  Palette p=palette(); RenderContext r{p,{}}; Pattern scene;
  Buffers b(kWidth*8); SerialRows serial;
  for (int failure=0;failure<3;++failure) {
    Pipeline pipeline; DelayedSink sink; FrameStats s;
    CHECK(pipeline.configure({},b.a(),b.b(),b.capacity));
    if(failure==0)sink.fail_begin=true;
    if(failure==1)sink.reject_at=5;
    if(failure==2)sink.fail_wait_at=5;
    CHECK(!pipeline.present(scene,r,sink,serial,s));
    CHECK(!sink.active && !sink.pending && !s.completed);
    sink.fail_begin=false;sink.reject_at=-1;sink.fail_wait_at=-1;
    CHECK(pipeline.present(scene,r,sink,serial,s)); compare(sink,scene,r); b.check();
  }
}
struct ServiceState { Pipeline* pipeline; Buffers* buffers; unsigned calls=0; };
void service(void* ptr) {
  auto& s=*static_cast<ServiceState*>(ptr); ++s.calls;
  CHECK(!s.pipeline->configure({},s.buffers->a(),s.buffers->b(),s.buffers->capacity));
}
void testService() {
  Palette p=palette(); RenderContext r{p,{}}; Pattern scene;
  Buffers b(kWidth*8); Pipeline pipeline; SerialRows serial; DelayedSink sink; FrameStats s;
  CHECK(pipeline.configure({},b.a(),b.b(),b.capacity));
  ServiceState hook{&pipeline,&b}; std::atomic<uint64_t> ticks{0};
  CHECK(pipeline.present(scene,r,sink,serial,s,{fakeClock,&ticks},nullptr,{service,&hook}));
  CHECK(hook.calls==32 && s.max_service_gap_us>0 && s.service_us>0);
  // A slow callback must count toward the gap between input-acquisition
  // opportunities, even when rendering and transfer have zero modeled cost.
  uint64_t service_clock=0;
  const Clock clock{[](void* p)->uint64_t{return *static_cast<uint64_t*>(p);},&service_clock};
  const ServiceHook slow{[](void* p){*static_cast<uint64_t*>(p)+=1000;},&service_clock};
  CHECK(pipeline.present(scene,r,sink,serial,s,clock,nullptr,slow));
  CHECK(s.service_us==32000 && s.max_service_gap_us==1000 && s.present_us==32000);
}
void testTileDamageMask() {
  TileDamage damage;std::array<Rect,150> rects{};size_t count=999;bool fallback=true;
  CHECK(damage.empty());CHECK(damage.rectangles(nullptr,0,count,fallback));CHECK(count==0&&!fallback);
  damage.mark({-5,-5,7,7});CHECK(damage.marked(0,0)&&!damage.marked(1,0));
  CHECK(!damage.rectangles(nullptr,0,count,fallback));
  damage.mark({319,239,INT_MAX,INT_MAX});
  CHECK(damage.marked(19,14));CHECK(!damage.marked(20,15));
  CHECK(damage.rectangles(rects.data(),rects.size(),count,fallback));CHECK(count==2&&!fallback);
  CHECK(damage.rectangles(rects.data(),1,count,fallback));CHECK(count==1&&fallback);
  CHECK(rects[0].x==0&&rects[0].y==0&&rects[0].width==320&&rects[0].height==240);
  damage.clear();CHECK(damage.empty());damage.markAll();
  CHECK(damage.rectangles(rects.data(),rects.size(),count,fallback));
  CHECK(count==1&&!fallback&&rects[0].width==320&&rects[0].height==240);
  damage.clear();
  for(int y=0;y<15;++y)for(int x=0;x<20;++x)if((x+y)%2)damage.mark({x*16,y*16,1,1});
  CHECK(damage.rectangles(rects.data(),rects.size(),count,fallback));CHECK(count==150&&!fallback);
  for(int y=0;y<240;++y)for(int x=0;x<320;++x) {
    unsigned covered=0;
    for(size_t i=0;i<count;++i)covered+=x>=rects[i].x&&x<rects[i].x+rects[i].width&&y>=rects[i].y&&y<rects[i].y+rects[i].height;
    CHECK(covered==(((x/16+y/16)%2)?1u:0u));
  }
  CHECK(damage.rectangles(rects.data(),16,count,fallback));CHECK(count==1&&fallback);
  // Real sparse update: preserve background while repainting a changed pixel,
  // with no old-frame cache and only a forty-byte source-owned mask.
  Palette p=palette();RenderContext context{p,{}};Pattern scene;Buffers b(kWidth*8);
  Pipeline pipeline;DelayedSink sink;SerialRows serial;FrameStats stats;
  CHECK(pipeline.configure({Mode::Damage,8,16,16},b.a(),b.b(),b.capacity));
  CHECK(pipeline.present(scene,context,sink,serial,stats));
  scene.changed_x=94;scene.changed_y=37;damage.clear();damage.mark({94,37,1,1});
  CHECK(damage.rectangles(rects.data(),16,count,fallback));
  CHECK(pipeline.present(scene,context,sink,serial,stats,{},nullptr,{},rects.data(),count));
  CHECK(stats.generated_pixels==256&&stats.transmitted_pixels==256);compare(sink,scene,context);b.check();
}
}
int main() {
  testStrips();testComputeJobs(); testConfiguration(); testSingleRowReference(); testDirtyTiles(); testDamage(); testFailureDrain(); testService();testTileDamageMask();
  std::puts("display pipeline: PASS (serial/parallel exactness, shared compute/render worker, delayed DMA ownership, dirty/damage, clipping, failure recovery, guards, service)");
}
