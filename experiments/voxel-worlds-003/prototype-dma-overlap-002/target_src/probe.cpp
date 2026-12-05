// Compile/link probe only. Never upload this incomplete application to the CYD.
#include "../candidate/src/display/pipeline.cpp"
#include "../candidate/src/display/esp32.cpp"
#include "../../../../src/display/byte_order.cpp"

namespace {
using namespace visions;
using namespace visions::display;
// Volatile indirection makes the link retain the exact candidate entry points.
// The gate remains false; the probe performs no initialization/rendering on boot.
volatile bool execute_probe = false;
using PresentMethod = bool (Pipeline::*)(const Scene&, const RenderContext&, Sink&,
  RowExecutor&, FrameStats&, Clock, const SpanCompositor*, ServiceHook, const Rect*, size_t);
PresentMethod volatile retained_present = &Pipeline::present;
using SwapFunction = void (*)(uint16_t*, size_t);
SwapFunction volatile retained_swap = &swapRgb565Scalar;

class ProbeScene final : public Scene {
 public:
  const SceneInfo& info() const override { static const SceneInfo value{}; return value; }
  bool init(Arena&, uint32_t, unsigned) override { return true; }
  void update(const FrameContext&) override {}
  void renderSpan(int, int, int n, uint16_t* p, const RenderContext&) const override {
    for (int i=0;i<n;++i) p[i]=uint16_t(i);
  }
  uint64_t stateHash() const override { return 0; }
};
}

void setup() {
  lgfx::LGFX_Device lcd;
  visions::display::LovyanSink sink(lcd);
  visions::display::LovyanStreamSink stream(lcd);
  visions::display::Esp32Rows rows;
  visions::display::Pipeline pipeline;
  // Reading through volatile hides the dynamic type and retains both vtables.
  visions::display::Sink* volatile adapters[] = {&sink,&stream};
  if (execute_probe) {
    alignas(4) uint16_t first[320]={},second[320]={};
    ProbeScene scene;visions::Palette palette{};
    visions::RenderContext context{palette,{}};visions::display::FrameStats stats;
    visions::display::Config cfg;cfg.mode=visions::display::Mode::Scanline;
    pipeline.configure(cfg,first,second,320);
    retained_swap(first,320);
    for (auto& adapter:adapters) {
      // This code is linked, but execute_probe defaults false and is never set.
      visions::display::Sink* target=adapter;
      target->beginFrame();
      target->prepare({0,0,320,1},first);
      target->submit({0,0,320,1},first);
      target->wait();target->endFrame();
      (pipeline.*retained_present)(scene,context,*target,rows,stats,{},nullptr,{},nullptr,0);
    }
  }
}
void loop() {}
