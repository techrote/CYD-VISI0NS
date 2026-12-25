#include "double_index.h"
#include "visions/app.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <new>
#include <thread>
#include <vector>
using namespace visions;
using namespace visions::display;
using namespace visions::double_index;
std::atomic<uint64_t> allocations{0};
void* operator new(std::size_t n){allocations.fetch_add(1);if(void* p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete(void* p)noexcept{std::free(p);}void operator delete[](void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}void operator delete[](void* p,std::size_t)noexcept{std::free(p);}
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);std::abort();}}while(0)
namespace {
using namespace std::chrono_literals;
struct Storage {
  std::vector<uint8_t> data;
  explicit Storage(size_t bytes):data(bytes+32,0xc3){}
  uint8_t* memory(){return data.data()+16;}
  void check()const{for(unsigned i=0;i<16;++i)CHECK(data[i]==0xc3&&data[data.size()-1-i]==0xc3);}
};
struct Buffers {
  static constexpr size_t capacity=320*16;
  std::array<uint16_t,capacity+8> a{},b{};
  Buffers(){a.fill(0xb7e3);b.fill(0xb7e3);}
  void configure(Pipeline& p,unsigned rows=16,bool prepare=true){Config c{};c.mode=rows==1?Mode::Scanline:Mode::Strips;c.strip_rows=rows;c.prepare_before_wait=prepare;CHECK(p.configure(c,a.data()+4,b.data()+4,capacity));}
  void check()const{for(unsigned i=0;i<4;++i)CHECK(a[i]==0xb7e3&&b[i]==0xb7e3&&a[capacity+4+i]==0xb7e3&&b[capacity+4+i]==0xb7e3);}
};
struct Gate {
  std::mutex mutex;std::condition_variable changed;bool armed=false,entered=false,released=false,fail=false;
  void arm(){std::lock_guard<std::mutex> lock(mutex);armed=true;entered=false;released=false;}
  bool waitEntered(){std::unique_lock<std::mutex> lock(mutex);return changed.wait_for(lock,5s,[&]{return entered;});}
  void release(){std::lock_guard<std::mutex> lock(mutex);released=true;changed.notify_all();}
  void failOnce(){std::lock_guard<std::mutex> lock(mutex);fail=true;}
  static bool producer(void* c){return static_cast<Gate*>(c)->pass();}
  bool pass(){std::unique_lock<std::mutex> lock(mutex);if(fail){fail=false;return false;}if(!armed)return true;
    entered=true;changed.notify_all();bool okay=changed.wait_for(lock,5s,[&]{return released;});armed=false;return okay;}
};
class BorrowSink final:public Sink {
 public:
  std::vector<uint16_t> screen=std::vector<uint16_t>(76800);
  uint16_t* borrowed=nullptr;uint16_t* prepared=nullptr;Rect rect{},preparedRect{};
  uint64_t borrowHash=0;bool active=false,failBegin=false;
  int failPrepareY=-1,failSubmitY=-1,failWaitY=-1;
  Gate* lastWait=nullptr;unsigned accepted=0,waits=0,ends=0;
  bool beginFrame()override{CHECK(!active&&!borrowed&&!prepared);if(failBegin)return false;active=true;accepted=waits=0;return true;}
  void immutable()const{if(borrowed)CHECK(borrowHash==hashBytes(borrowed,size_t(rect.width)*rect.height*2));}
  static bool same(Rect a,Rect b){return a.x==b.x&&a.y==b.y&&a.width==b.width&&a.height==b.height;}
  static void swap(uint16_t* p,size_t count){for(size_t i=0;i<count;++i)p[i]=uint16_t((p[i]<<8)|(p[i]>>8));}
  bool prepare(Rect r,uint16_t* p)override{
    CHECK(active&&!prepared);immutable();if(r.y==failPrepareY)return false;
    if(borrowed){const auto a=reinterpret_cast<uintptr_t>(borrowed),b=reinterpret_cast<uintptr_t>(p);
      CHECK(a+size_t(rect.width)*rect.height*2<=b||b+size_t(r.width)*r.height*2<=a);}
    swap(p,size_t(r.width)*r.height);prepared=p;preparedRect=r;return true;
  }
  bool submit(Rect r,uint16_t* p)override{
    CHECK(active&&!borrowed);if(r.y==failSubmitY)return false;
    if(prepared){CHECK(prepared==p&&same(preparedRect,r));prepared=nullptr;}else swap(p,size_t(r.width)*r.height);
    borrowed=p;rect=r;borrowHash=hashBytes(p,size_t(r.width)*r.height*2);++accepted;return true;
  }
  bool wait()override{
    CHECK(active&&borrowed);immutable();
    if(lastWait&&rect.y+rect.height==240)CHECK(lastWait->pass());
    immutable();for(int y=0;y<rect.height;++y)for(int x=0;x<rect.width;++x){const uint16_t p=borrowed[y*rect.width+x];screen[(rect.y+y)*320+rect.x+x]=uint16_t((p<<8)|(p>>8));}
    borrowed=nullptr;++waits;return rect.y!=failWaitY;
  }
  void endFrame()override{CHECK(active&&!borrowed);prepared=nullptr;active=false;++ends;}
};
struct Oracle {
  std::unique_ptr<Scene> scene{makeDoubleIndexReference()};
  Storage storage{101376};
  Oracle(uint32_t seed,unsigned preset,Parameters p={},int16_t horizon=-1){Arena arena(storage.memory(),101376);CHECK(scene->init(arena,seed,preset));scene->setHorizonRow(horizon,p);}
  void render(const Palette& palette,std::vector<uint16_t>& out){RenderContext r{palette,{}};for(int y=0;y<240;++y)scene->renderSpan(0,y,320,out.data()+y*320,r);}
};
void present(Engine& engine,Pipeline& pipeline,BorrowSink& sink,SerialRows& rows,const std::vector<uint16_t>& expected,ServiceHook hook={}){
  FrameStats stats;CHECK(engine.present(pipeline,sink,rows,stats,{},hook));CHECK(stats.completed);
  CHECK(stats.generated_pixels==76800&&stats.transmitted_pixels==76800&&stats.skipped_tiles==0);
  CHECK(sink.screen==expected&&!sink.borrowed&&!sink.prepared&&!sink.active);
}
uint64_t contextHash(const FrameContext* f,unsigned n){uint64_t h=14695981039346656037ull;for(unsigned i=0;i<n;++i){
  h=hashBytes(&f[i].frame,sizeof(f[i].frame),h);h=hashBytes(&f[i].time_ms,sizeof(f[i].time_ms),h);h=hashBytes(&f[i].dt,sizeof(f[i].dt),h);
  h=hashBytes(&f[i].params.x,sizeof(f[i].params.x),h);h=hashBytes(&f[i].params.y,sizeof(f[i].params.y),h);h=hashBytes(&f[i].horizon_row,sizeof(f[i].horizon_row),h);}return h;}
void exactSequence(){
  unsigned framesCompared=0;uint64_t supplied=0;
  for(auto strategy:{ProducerStrategy::Sequential,ProducerStrategy::Batched})for(unsigned preset=0;preset<3;++preset)for(uint32_t seed:{0u,0x414d4252u,0x11223344u}){
    Storage storage(kArenaBytes);Palette palette;makePalette(1,palette);Oracle oracle(seed,preset);Engine engine;
    CHECK(engine.begin(storage.memory(),kArenaBytes,seed,preset,palette,{},-1,{},strategy,true));
    Pipeline pipeline;Buffers buffers;buffers.configure(pipeline);BorrowSink sink;SerialRows rows;
    std::vector<uint16_t> front(76800),next(76800);oracle.render(palette,front);
    uint64_t state=oracle.scene->stateHash();uint32_t step=0;const auto maps=hashBytes(storage.memory(),kMapBytes);
    const auto allocationsBefore=allocations.load();
    for(unsigned job=0;job<96;++job){
      const unsigned count=1+job%4;std::array<FrameContext,4> contexts{};
      for(unsigned j=0;j<count;++j){auto& f=contexts[j];f.frame=step;f.time_ms=step*1000/60;f.dt=1.f/60;
        const float pace[3]={0,.5f,1},eye[3]={0,1,.5f};const int horizon[4]={-1,32,144,80};
        f.params={pace[(step/17)%3],eye[(step/23)%3]};f.horizon_row=int16_t(horizon[(step/29)%4]);oracle.scene->update(f);++step;}
      Palette nextPalette;makePalette(job%8,nextPalette);oracle.render(nextPalette,next);const uint64_t context=contextHash(contexts.data(),count);
      CHECK(engine.submit(contexts.data(),count,nextPalette));CHECK(!engine.submit(contexts.data(),count,nextPalette));
      for(auto& f:contexts)f.params.x=999;for(auto& color:nextPalette.colors)color=0; // caller storage is no longer borrowed.
      CHECK(engine.frontInfo(true).state_hash==state);present(engine,pipeline,sink,rows,front);++framesCompared;
      CHECK(engine.waitReady());auto produced=engine.producerInfo(true);CHECK(produced.state_hash_valid&&produced.state_hash==oracle.scene->stateHash());
      CHECK(engine.promote());auto info=engine.frontInfo(true);CHECK(info.state_hash_valid&&info.state_hash==produced.state_hash);
      CHECK(info.contexts==count&&info.context_hash_valid&&info.context_hash==context&&info.scene_frame==step&&info.sequence==job+1);
      front.swap(next);state=info.state_hash;CHECK(hashBytes(storage.memory(),kMapBytes)==maps);buffers.check();storage.check();
    }
    for(unsigned i=0;i<3;++i){present(engine,pipeline,sink,rows,front);++framesCompared;CHECK(engine.frontInfo().scene_frame==step);}
    CHECK(allocations.load()==allocationsBefore);auto stats=engine.stats();CHECK(stats.accepted_contexts==step&&stats.completed_contexts==step&&stats.promoted_jobs==96&&!stats.cancelled_jobs);
    CHECK(stats.strategy==strategy&&stats.context_audit);supplied+=step;CHECK(engine.stop());
    std::printf("EXACT strategy=%s preset=%u seed=%08x displayed=99 supplied_steps=%u per_frame_new=0 maps_immutable=PASS\n",strategy==ProducerStrategy::Batched?"batched":"sequential",preset,seed,step);
  }
  std::printf("SEQUENCE PASS full_RGB565=%u supplied_contexts=%llu (host oracle, not hardware FPS)\n",framesCompared,(unsigned long long)supplied);
}
template<class F>void eventually(F predicate){const auto until=std::chrono::steady_clock::now()+5s;while(!predicate()){CHECK(std::chrono::steady_clock::now()<until);std::this_thread::yield();}}
struct ServiceState {Engine* engine;Gate* producer;Palette* palette;bool first=true;};
void releaseFromPresent(void* c){auto& s=*static_cast<ServiceState*>(c);CHECK(s.engine->stats().presenting);CHECK(!s.engine->promote());
  if(s.first){s.first=false;CHECK(!s.engine->drain());CHECK(!s.engine->cancel());CHECK(!s.engine->stop());
    CHECK(!s.engine->reset(9,1,*s.palette));s.producer->release();}}
void overlapAndSceneChange(){
  Palette palette;makePalette(1,palette);Storage storage(kArenaBytes);Oracle old(0,0);Engine engine;Gate producer,last;
  CHECK(engine.begin(storage.memory(),kArenaBytes,0,0,palette,{},-1,{Gate::producer,&producer}));
  const auto oldHash=engine.frontInfo(true).state_hash,oldMap=hashBytes(storage.memory(),kMapBytes);
  std::vector<uint16_t> expected(76800);old.render(palette,expected);
  FrameContext f{};f.params={1,0};f.horizon_row=144;producer.arm();CHECK(engine.submit(&f,1,palette));CHECK(producer.waitEntered());
  CHECK(engine.stats().producer_busy&&!engine.producerInfo(true).state_hash_valid);
  Pipeline pipeline;Buffers buffers;buffers.configure(pipeline);BorrowSink sink;SerialRows rows;last.arm();sink.lastWait=&last;
  ServiceState service{&engine,&producer,&palette};bool displayed=false;
  std::thread consumer([&]{FrameStats stats;displayed=engine.present(pipeline,sink,rows,stats,{}, {releaseFromPresent,&service});});
  CHECK(last.waitEntered());CHECK(engine.waitReady());CHECK(engine.stats().presenting);CHECK(!engine.promote());
  CHECK(engine.frontInfo(true).state_hash==oldHash&&hashBytes(storage.memory(),kMapBytes)==oldMap);
  std::atomic<bool> resetDone{false};bool resetOkay=false;const auto generation=engine.frontInfo().generation;
  Palette nextPalette;makePalette(7,nextPalette);
  std::thread resetter([&]{resetOkay=engine.reset(0x33445566,2,nextPalette,{.25f,.75f},32);resetDone=true;});
  eventually([&]{return engine.stats().resetting||resetDone.load();});CHECK(!resetDone&&engine.stats().resetting);
  CHECK(sink.borrowed&&hashBytes(storage.memory(),kMapBytes)==oldMap);last.release();consumer.join();resetter.join();
  CHECK(displayed&&resetOkay&&resetDone&&sink.screen==expected&&!sink.borrowed&&!sink.prepared);
  CHECK(engine.stats().overlap_observations>=1&&engine.frontInfo().generation==generation+1);
  Oracle fresh(0x33445566,2,{.25f,.75f},32);fresh.render(nextPalette,expected);CHECK(engine.frontInfo(true).state_hash==fresh.scene->stateHash());
  sink.lastWait=nullptr;present(engine,pipeline,sink,rows,expected);buffers.check();storage.check();CHECK(engine.stop());
  std::puts("OWNERSHIP PASS producer overlapped immutable front; final RGB565 DMA borrow blocks promotion/scene reset; reentrant lifecycle rejected");
}
void cancelFailureAndStop(){
  Palette palette;makePalette(2,palette);Storage storage(kArenaBytes);Oracle oracle(0,1);Engine engine;Gate gate;
  CHECK(engine.begin(storage.memory(),kArenaBytes,0,1,palette,{},-1,{Gate::producer,&gate}));const auto initial=engine.frontInfo(true).state_hash;
  std::array<FrameContext,2> f{};f[0].params={0,1};f[0].horizon_row=32;f[1].params={1,0};f[1].horizon_row=144;
  gate.arm();CHECK(engine.submit(f.data(),2,palette));CHECK(gate.waitEntered());bool cancelled=false;
  std::thread canceller([&]{cancelled=engine.cancel();});eventually([&]{return engine.stats().quiescing;});CHECK(engine.frontInfo(true).state_hash==initial);
  gate.release();canceller.join();for(const auto& frame:f)oracle.scene->update(frame);
  CHECK(cancelled&&!engine.stats().ready&&!engine.stats().producer_busy&&engine.stats().cancelled_jobs==1);
  CHECK(engine.frontInfo(true).state_hash==initial&&engine.producerInfo(true).state_hash==oracle.scene->stateHash());
  FrameContext next{};next.params={.7f,.3f};next.horizon_row=80;oracle.scene->update(next);
  CHECK(engine.submit(&next,1,palette)&&engine.waitReady()&&engine.promote());CHECK(engine.frontInfo(true).state_hash==oracle.scene->stateHash());
  std::vector<uint16_t> expected(76800);oracle.render(palette,expected);Pipeline pipeline;Buffers buffers;buffers.configure(pipeline);BorrowSink sink;SerialRows rows;
  present(engine,pipeline,sink,rows,expected);const auto beforeFailure=engine.frontInfo(true).state_hash;
  gate.failOnce();CHECK(engine.submit(&next,1,palette));CHECK(!engine.waitReady()&&engine.stats().failed);
  CHECK(!engine.submit(&next,1,palette)&&!engine.promote()&&!engine.producerInfo(true).state_hash_valid);
  CHECK(engine.frontInfo(true).state_hash==beforeFailure);FrameStats failed;CHECK(!engine.present(pipeline,sink,rows,failed));
  CHECK(engine.reset(9,0,palette));Oracle reset(9,0);reset.render(palette,expected);present(engine,pipeline,sink,rows,expected);
  gate.arm();CHECK(engine.submit(&next,1,palette));CHECK(gate.waitEntered());std::atomic<bool> stopped{false};
  std::thread stopper([&]{CHECK(engine.stop());stopped=true;});eventually([&]{return engine.stats().stopping;});CHECK(!stopped);
  gate.release();stopper.join();CHECK(stopped&&!engine.stats().active&&!engine.stats().producer_busy);
  storage.check();buffers.check();std::fill(storage.data.begin(),storage.data.end(),uint8_t(0xa5));
  CHECK(!engine.frontInfo(true).state_hash_valid&&!engine.producerInfo(true).state_hash_valid&&engine.stop());
  std::puts("LIFETIME PASS cancel retains accepted contexts without publication; producer failure quarantined; reset recovers; stop joins before storage release");
}
struct ForbiddenCompute final:ComputeExecutor {void forRows(unsigned,Function,void*)override{CHECK(false);}};
void admissionAndLcdFailures(){
  Palette palette;makePalette(1,palette);Storage storage(kArenaBytes);Engine rejected;const auto start=allocations.load();
  CHECK(!rejected.begin(storage.memory(),kArenaBytes-1,0,0,palette)&&!rejected.begin(nullptr,kArenaBytes,0,0,palette));
  CHECK(allocations.load()==start);storage.check();Engine engine;CHECK(engine.begin(storage.memory(),kArenaBytes,0,0,palette));
  FrameContext f{};ForbiddenCompute forbidden;f.compute=&forbidden;CHECK(!engine.submit(&f,1,palette));f.compute=nullptr;
  f.horizon_row=31;CHECK(!engine.submit(&f,1,palette));f.horizon_row=-1;f.params.x=2;CHECK(!engine.submit(&f,1,palette));
  CHECK(!engine.submit(nullptr,1,palette)&&!engine.submit(&f,0,palette)&&!engine.submit(&f,5,palette));
  CHECK(engine.stats().accepted_jobs==0&&!engine.waitReady());
  Oracle oracle(0,0);std::vector<uint16_t> expected(76800);oracle.render(palette,expected);SerialRows rows;Buffers buffers;Pipeline pipeline;
  for(unsigned strip:{1u,4u,8u,16u})for(bool prepare:{false,true}){
    buffers.configure(pipeline,strip,prepare);BorrowSink sink;present(engine,pipeline,sink,rows,expected);buffers.check();
  }
  buffers.configure(pipeline,16,true);
  for(unsigned failure=0;failure<5;++failure){BorrowSink sink;
    if(failure==0)sink.failBegin=true;if(failure==1)sink.failPrepareY=32;if(failure==2)sink.failSubmitY=32;
    if(failure==3)sink.failWaitY=32;if(failure==4)sink.failWaitY=224;
    FrameStats stats;CHECK(!engine.present(pipeline,sink,rows,stats)&&!stats.completed);
    CHECK(!sink.borrowed&&!sink.prepared&&!sink.active&&!engine.stats().presenting);
    buffers.check();BorrowSink recovered;present(engine,pipeline,recovered,rows,expected);
  }
  f=FrameContext{};CHECK(engine.submit(&f,1,palette)&&engine.waitReady());storage.check();CHECK(engine.stop());
  CHECK(engine.stats().cancelled_jobs==1&&engine.stats().completed_contexts==1&&!engine.stats().context_audit);
  std::puts("FAILURE PASS short allocation before worker; bad controls/borrowed executor rejected; begin/prepare/submit/wait/final-drain failures release all RGB565 borrows; stop accounts ready discard");
}
} // namespace

int main(){exactSequence();overlapAndSceneChange();cancelFailureAndStop();admissionAndLcdFailures();std::printf("HOST_ONLY arena=%zu extra_cache=%zu host_engine_object=%zu; no ESP32 allocation/performance claim\n",kArenaBytes,kCacheBytes,Engine::objectBytes());}
