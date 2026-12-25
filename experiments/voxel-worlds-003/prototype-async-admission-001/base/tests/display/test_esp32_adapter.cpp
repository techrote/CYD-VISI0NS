#include "visions/display/esp32.h"
#include "mock_control.h"
#include "byte_order_checks.h"
#include "compute_checks.h"
#include <array>
#include <cstdio>
#include <cstdlib>

using namespace visions;
using namespace visions::display;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL ESP32 adapter model line %d: %s\n",__LINE__,#x);std::abort();}}while(0)
namespace {
class Pattern final:public Scene {
 public:
  unsigned phase=0;
  const SceneInfo& info()const override{static const SceneInfo info{};return info;}
  bool init(Arena&,uint32_t,unsigned)override{return true;}
  void update(const FrameContext& f)override{phase=f.frame;}
  uint16_t pixel(int x,int y)const{return static_cast<uint16_t>(x*317+y*911+phase);}
  void renderSpan(int x,int y,int n,uint16_t* dst,const RenderContext&)const override{
    for(int i=0;i<n;++i)dst[i]=pixel(x+i,y);
  }
  uint64_t stateHash()const override{return phase;}
};
void byteOrderAndValidation(){
  lgfx::LGFX_Device lcd;LovyanSink sink(lcd);
  alignas(4)std::array<uint16_t,4> pixels{0xf800,0x07e0,0x001f,0xffff};
  CHECK(!sink.submit({0,0,3,1},pixels.data()));
  lcd.width_value=240;CHECK(!sink.beginFrame());lcd.width_value=320;
  lcd.depth_value=24;CHECK(!sink.beginFrame());lcd.depth_value=16;
  CHECK(sink.beginFrame());CHECK(!sink.beginFrame());
  mock::dma_capable=false;CHECK(!sink.submit({0,0,3,1},pixels.data()));
  CHECK(pixels[0]==0xf800);mock::dma_capable=true;
  CHECK(!sink.submit({0,0,1,1},pixels.data()+1)); // half-word, not DMA-word aligned.
  CHECK(!sink.submit({319,239,2,1},pixels.data()));
  CHECK(!sink.submit({-1,0,3,1},pixels.data()));
  CHECK(sink.submit({0,0,3,1},pixels.data()));
  CHECK(pixels[0]==0x00f8&&pixels[1]==0xe007&&pixels[2]==0x1f00);
  CHECK(!sink.submit({0,1,3,1},pixels.data()));
  CHECK(sink.wait());CHECK(sink.wait());sink.endFrame();sink.endFrame();
  CHECK(lcd.image[0]==0xf800&&lcd.image[1]==0x07e0&&lcd.image[2]==0x001f);
  CHECK(lcd.begins==1&&lcd.ends==1&&lcd.submissions==1&&lcd.completions==1);
}
void workerLifecycle(){
  Esp32Rows worker;
  CHECK(!worker.begin(1024));CHECK(!worker.begin(4096,configMAX_PRIORITIES));CHECK(!worker.begin(4096,1,2));
  mock::fail_semaphore=true;CHECK(!worker.begin());CHECK(!worker.ready());CHECK(mock::live_semaphores==0);
  visions::display::test::qualifyComputeRanges(worker,false);
  mock::fail_task=true;CHECK(!worker.begin());CHECK(!worker.ready());CHECK(mock::live_semaphores==0&&mock::live_tasks==0);
  visions::display::test::qualifyComputeRanges(worker,false);
  Pattern scene;Palette palette{};RenderContext context{palette,{}};
  std::array<uint16_t,320> row{};
  worker.render(scene,context,{0,0,320,1},row.data(),{});
  for(int x=0;x<320;++x)CHECK(row[x]==scene.pixel(x,0));
  for(unsigned iteration=0;iteration<40;++iteration){
    CHECK(worker.begin());CHECK(worker.begin());CHECK(worker.ready());CHECK(worker.stackHighWaterBytes()>0);
    visions::display::test::qualifyComputeRanges(worker,true);
    const unsigned before=mock::notifications.load();
    worker.render(scene,context,{0,static_cast<int>(iteration),320,1},row.data(),{});
    CHECK(mock::notifications==before); // height-one fallback does not dispatch.
    worker.end();worker.end();CHECK(!worker.ready());
    CHECK(mock::live_tasks==0&&mock::live_semaphores==0);
    visions::display::test::qualifyComputeRanges(worker,false);
  }
}
void pipelineOnActualAdapterCode(){
  lgfx::LGFX_Device lcd;LovyanSink sink(lcd);Esp32Rows worker;Pattern scene;Palette palette{};
  RenderContext context{palette,{}};Pipeline pipeline;FrameStats stats;
  alignas(4)std::array<uint16_t,kWidth*16> first{},second{};
  CHECK(worker.begin());
  for(unsigned rows:{1u,4u,7u,8u,16u}){
    CHECK(pipeline.configure({rows==1?Mode::Scanline:Mode::Strips,rows,16,16},first.data(),rows==1?nullptr:second.data(),first.size()));
    for(unsigned frame=0;frame<6;++frame){
      scene.phase=frame*127+rows;
      CHECK(pipeline.present(scene,context,sink,worker,stats,{esp32Micros,nullptr}));
      CHECK(stats.completed&&stats.transmitted_pixels==320*240);
      for(int y=0;y<240;++y)for(int x=0;x<320;++x)CHECK(lcd.image[y*320+x]==scene.pixel(x,y));
      CHECK(!lcd.pending&&!lcd.active&&lcd.submissions==lcd.completions);
      visions::display::test::qualifyComputeCase(worker,31,true,scene.phase);
    }
  }
  worker.end();CHECK(mock::live_tasks==0&&mock::live_semaphores==0);
}
void continuousWindowAlternative(){
  lgfx::LGFX_Device lcd;LovyanStreamSink sink(lcd);Esp32Rows worker;Pattern scene;Palette palette{};
  RenderContext context{palette,{}};Pipeline pipeline;FrameStats stats;
  alignas(4)std::array<uint16_t,kWidth*16> first{},second{};
  CHECK(worker.begin());
  for(unsigned rows:{1u,4u,7u,8u,16u}){
    CHECK(pipeline.configure({rows==1?Mode::Scanline:Mode::Strips,rows,16,16},first.data(),rows==1?nullptr:second.data(),first.size()));
    for(unsigned frame=0;frame<6;++frame){
      scene.phase=rows+frame*479;
      const unsigned windows=lcd.windows;
      CHECK(pipeline.present(scene,context,sink,worker,stats,{esp32Micros,nullptr}));
      CHECK(lcd.windows==windows+1&&lcd.stream_y==240);
      CHECK(stats.transmitted_pixels==320*240);
      for(int y=0;y<240;++y)for(int x=0;x<320;++x)CHECK(lcd.image[y*320+x]==scene.pixel(x,y));
      CHECK(!lcd.pending&&!lcd.active&&lcd.submissions==lcd.completions);
      visions::display::test::qualifyComputeCase(worker,257,true,scene.phase);
    }
  }
  CHECK(sink.beginFrame());
  CHECK(!sink.submit({0,1,320,1},first.data()));
  CHECK(!sink.submit({1,0,319,1},first.data()));
  CHECK(!sink.submit({0,0,320,241},first.data()));
  mock::dma_capable=false;CHECK(!sink.submit({0,0,320,1},first.data()));mock::dma_capable=true;
  CHECK(sink.submit({0,0,320,1},first.data()));
  CHECK(sink.wait());CHECK(!sink.submit({0,0,320,1},first.data()));sink.endFrame();
  worker.end();CHECK(mock::live_tasks==0&&mock::live_semaphores==0);
}
}
int main(){
  visions::display::test::qualifyByteOrder();
  byteOrderAndValidation();workerLifecycle();pipelineOnActualAdapterCode();continuousWindowAlternative();
  std::puts("PASS ESP32 adapter source with host RTOS/LCD doubles: all RGB565 swap values, shared compute/render worker, rejected configs, allocation failures, 40 worker lifecycles, 60 exact frames, single-window alternative; hardware NOT-RUN");
}
