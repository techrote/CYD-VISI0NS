#include "visions/display/pipeline.h"
#include "visions/display/native_rows.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

using namespace visions;
using namespace visions::display;
namespace {
constexpr size_t FramePixels=static_cast<size_t>(kWidth)*kHeight;
uint64_t nowMicros(void*) {
  return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
      std::chrono::steady_clock::now().time_since_epoch()).count());
}
class Fixture final : public Scene {
 public:
  unsigned frame=0;
  int workload=0;
  const SceneInfo& info() const override {static const SceneInfo s{};return s;}
  bool init(Arena&,uint32_t,unsigned) override{return true;}
  void update(const FrameContext& f) override{frame=f.frame;}
  void renderSpan(int x,int y,int count,uint16_t* dst,const RenderContext& context) const override {
    for(int i=0;i<count;++i) {
      const int xx=x+i;
      if(workload==0) {
        const float dx=static_cast<float>(xx)-160.0f,dy=static_cast<float>(y)-120.0f;
        const float wave=std::sin(dx*0.07f+frame*0.011f)+std::sin(dy*0.089f-frame*0.017f)+
            std::sin(std::sqrt(dx*dx+dy*dy)*0.085f-frame*0.029f);
        dst[i]=context.palette[static_cast<unsigned>((wave+3.0f)*42.5f)];
      } else {
        const int bx=workload==1?100:static_cast<int>(frame%280),by=92;
        const bool box=xx>=bx&&xx<bx+24&&y>=by&&y<by+40;
        const bool grid=(xx%40==0)||(y%40==0);
        dst[i]=box?0xfbe0:(grid?0x18c3:0x0801);
      }
    }
  }
  uint64_t stateHash() const override{return frame;}
};
class MemorySink final : public Sink {
 public:
  std::vector<uint16_t> pixels=std::vector<uint16_t>(FramePixels);
  bool beginFrame() override{return true;}
  bool submit(Rect rect,uint16_t* src) override {
    for(int row=0;row<rect.height;++row)
      std::memcpy(pixels.data()+(rect.y+row)*kWidth+rect.x,src+row*rect.width,
                  static_cast<size_t>(rect.width)*sizeof(uint16_t));
    return true;
  }
  bool wait() override{return true;}
  void endFrame() override{}
};
uint64_t percentile(std::vector<uint64_t> values,unsigned p) {
  std::sort(values.begin(),values.end());
  return values[(values.size()-1)*p/100];
}
int hostBenchmark(unsigned frames) {
  Palette palette{};
  for(unsigned i=0;i<256;++i)palette.colors[i]=rgb565(i,(i*5)&255,255-i);
  RenderContext context{palette,{}};
  std::array<uint16_t,320*16> first{},second{};
  std::vector<uint16_t> cache(FramePixels),reference(FramePixels);
  SerialRows serial;NativeRows parallel;
  if(!parallel.begin())return 1;
  std::puts("evidence,workload,mode,rows,worker,frames,present_min_us,present_p50_us,present_p95_us,present_max_us,raster_p50_us,wait_p50_us,generated_pixels,transmitted_pixels,submissions,working_bytes,exact_frames");
  for(int workload=0;workload<3;++workload) for(bool worker:{false,true}) for(unsigned rows:{1u,4u,8u,16u,0u,999u}) {
    if(rows==1&&worker)continue;
    if(rows==999&&workload==0)continue; // fully evolving field has no sparse damage contract.
    Fixture fixture;fixture.workload=workload;MemorySink sink;Pipeline pipeline;
    const Mode mode=rows==0?Mode::DirtyTiles:rows==1?Mode::Scanline:rows==999?Mode::Damage:Mode::Strips;
    const unsigned strip_rows=(rows==0||rows==999)?8:rows;
    const size_t cap=rows==0?256:static_cast<size_t>(kWidth)*strip_rows;
    if(!pipeline.configure({mode,strip_rows,16,16},first.data(),rows==1?nullptr:second.data(),cap,
                           mode==Mode::DirtyTiles?cache.data():nullptr,mode==Mode::DirtyTiles?cache.size():0))return 2;
    std::vector<uint64_t> present,raster,wait;
    present.reserve(frames);raster.reserve(frames);wait.reserve(frames);
    uint64_t generated=0,transmitted=0,submissions=0;unsigned exact=0;
    RowExecutor& executor=worker?static_cast<RowExecutor&>(parallel):static_cast<RowExecutor&>(serial);
    for(unsigned i=0;i<frames+3;++i) {
      fixture.frame=i;FrameStats stats;
      Rect damage[2]{};size_t damage_count=0;
      if(mode==Mode::Damage&&i>0&&workload==2) {
        const int old_x=static_cast<int>((i-1)%280),new_x=static_cast<int>(i%280);
        if(new_x>old_x) {damage[0]={old_x,92,25,40};damage_count=1;}
        else {damage[0]={old_x,92,24,40};damage[1]={new_x,92,24,40};damage_count=2;}
      }
      if(!pipeline.present(fixture,context,sink,executor,stats,{nowMicros,nullptr},nullptr,{},
                            mode==Mode::Damage&&i>0?damage:nullptr,damage_count))return 3;
      for(int y=0;y<kHeight;++y)fixture.renderSpan(0,y,kWidth,reference.data()+y*kWidth,context);
      if(sink.pixels!=reference)return 4;
      if(i>=3) {
        present.push_back(stats.present_us);raster.push_back(stats.raster_us);wait.push_back(stats.wait_us);
        generated+=stats.generated_pixels;transmitted+=stats.transmitted_pixels;submissions+=stats.submissions;++exact;
      }
    }
    std::printf("host-memory-sink,%s,%s,%u,%s,%u,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%zu,%u\n",
      workload==0?"procedural-wave-field":workload==1?"static-grid-and-box":"moving-box-on-grid",modeName(mode),rows==999?8:rows,
      worker?"two-host-threads":"serial",frames,
      static_cast<unsigned long long>(percentile(present,0)),static_cast<unsigned long long>(percentile(present,50)),
      static_cast<unsigned long long>(percentile(present,95)),static_cast<unsigned long long>(percentile(present,100)),
      static_cast<unsigned long long>(percentile(raster,50)),static_cast<unsigned long long>(percentile(wait,50)),
      static_cast<unsigned long long>(generated),static_cast<unsigned long long>(transmitted),static_cast<unsigned long long>(submissions),
      pipeline.scratchBytes()+pipeline.cacheBytes(),exact);
  }
  return 0;
}

// Deterministic scheduling model, NOT a physical ESP32 measurement. Time units
// are integral nanoseconds internally; rendering is an explicitly chosen cost.
struct Model {uint64_t ns=0;uint64_t ns_per_pixel=100;};
uint64_t modelMicros(void* p){return static_cast<Model*>(p)->ns/1000;}
class ModelRows final:public RowExecutor {
 public:
  explicit ModelRows(Model& m):model(m){}
  RenderTimes render(const Scene& scene,const RenderContext& c,Rect r,uint16_t* pixels,Clock)override {
    for(int row=0;row<r.height;++row)scene.renderSpan(r.x,r.y+row,r.width,pixels+row*r.width,c);
    const uint64_t cost=static_cast<uint64_t>(r.width)*r.height*model.ns_per_pixel;
    model.ns+=cost;return {cost/1000,0,0};
  }
 private:Model& model;
};
class ModelSink final:public Sink {
 public:
  explicit ModelSink(Model& m):model(m){}
  bool beginFrame()override{return true;}
  bool submit(Rect r,uint16_t*)override {
    // Chosen overhead 12us per window; ideal 40MHz SPI takes 400ns/RGB565 pixel.
    model.ns+=12000;deadline=model.ns+static_cast<uint64_t>(r.width)*r.height*400;return true;
  }
  bool wait()override{model.ns=std::max(model.ns,deadline);return true;}
  void endFrame()override{}
 private:Model& model;uint64_t deadline=0;
};
int modelBenchmark() {
  std::array<uint16_t,kWidth*16>a{},b{};Palette palette{};RenderContext context{palette,{}};
  Fixture fixture;fixture.workload=1;
  std::puts("evidence,assumed_render_ns_per_pixel,mode,rows,assumed_SPI_MHz,assumed_window_us,frame_wall_us,raster_us,explicit_wait_us,ownership_us,wire_bytes,scratch_bytes");
  for(unsigned cost:{50u,100u,400u,800u})for(unsigned rows:{1u,4u,8u,16u}) {
    Model model;model.ns_per_pixel=cost;ModelRows executor(model);ModelSink sink(model);Pipeline pipeline;FrameStats stats;
    const Mode mode=rows==1?Mode::Scanline:Mode::Strips;
    if(!pipeline.configure({mode,rows,16,16},a.data(),rows==1?nullptr:b.data(),kWidth*rows))return 1;
    if(!pipeline.present(fixture,context,sink,executor,stats,{modelMicros,&model}))return 2;
    std::printf("assumed-scheduling-model,%u,%s,%u,40,12,%llu,%llu,%llu,%llu,%u,%zu\n",cost,modeName(mode),rows,
      static_cast<unsigned long long>(stats.present_us),static_cast<unsigned long long>(stats.raster_us),
      static_cast<unsigned long long>(stats.wait_us),static_cast<unsigned long long>(stats.transfer_ownership_us),
      stats.transmitted_pixels*2,pipeline.scratchBytes());
    if(rows==1&&model.ns!=FramePixels*cost+FramePixels*400+240*12000)return 3;
  }
  return 0;
}
}
int main(int argc,char** argv) {
  if(argc==2&&std::strcmp(argv[1],"--model")==0)return modelBenchmark();
  unsigned frames=30;
  if(argc==3&&std::strcmp(argv[1],"--frames")==0) {
    char* end=nullptr;const unsigned long n=std::strtoul(argv[2],&end,10);
    if(!end||*end||n<1||n>10000)return 64;
    frames=static_cast<unsigned>(n);
  } else if(argc!=1)return 64;
  return hostBenchmark(frames);
}
