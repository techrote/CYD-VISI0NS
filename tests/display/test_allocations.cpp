#include "visions/display/pipeline.h"
#include "visions/display/native_rows.h"
#include "compute_checks.h"
#include <array>
#include <atomic>
#include <cstdlib>
#include <cstdio>
#include <new>

namespace {
std::atomic<long> fail_after{-1};
std::atomic<unsigned> allocations{0};
void* allocate(size_t n) {
  ++allocations;
  const long limit = fail_after.load();
  if (limit >= 0 && fail_after.fetch_sub(1) == 0) throw std::bad_alloc();
  if (void* p=std::malloc(n?n:1)) return p;
  throw std::bad_alloc();
}
}
void* operator new(size_t n) { return allocate(n); }
void* operator new[](size_t n) { return allocate(n); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }
void operator delete[](void* p, size_t) noexcept { std::free(p); }

using namespace visions;
using namespace visions::display;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); std::abort(); } } while (0)
namespace {
class Fill final : public Scene {
 public:
  const SceneInfo& info() const override { static const SceneInfo s{}; return s; }
  bool init(Arena&,uint32_t,unsigned) override { return true; }
  void update(const FrameContext&) override {}
  void renderSpan(int x,int y,int n,uint16_t* dst,const RenderContext&) const override {
    for(int i=0;i<n;++i)dst[i]=static_cast<uint16_t>(x+i+y*320);
  }
  uint64_t stateHash() const override {return 0;}
};
class Discard final : public Sink {
 public:
  bool beginFrame() override {return true;}
  bool submit(Rect,uint16_t*) override {return true;}
  bool wait() override {return true;}
  void endFrame() override {}
};
}
int main() {
  NativeRows rows;
  fail_after.store(0); CHECK(!rows.begin()); CHECK(!rows.ready());
  visions::display::test::qualifyComputeRanges(rows,false);
  fail_after.store(1); CHECK(!rows.begin()); CHECK(!rows.ready());
  visions::display::test::qualifyComputeRanges(rows,false);
  fail_after.store(-1); CHECK(rows.begin());
  std::array<uint16_t,320*8> a{},b{};
  Palette p{}; RenderContext context{p,{}}; Fill scene; Discard sink; Pipeline pipeline; FrameStats stats;
  const unsigned before=allocations.load();
  CHECK(pipeline.configure({},a.data(),b.data(),a.size()));
  for(unsigned i=0;i<200;++i) {
    visions::display::test::qualifyComputeRanges(rows,true);
    CHECK(pipeline.present(scene,context,sink,rows,stats));
  }
  CHECK(allocations.load()==before);
  rows.end();
  std::puts("display allocations: PASS (state/thread creation failures recover; 200 alternating compute/raster cycles allocate zero C++ heap objects)");
}
