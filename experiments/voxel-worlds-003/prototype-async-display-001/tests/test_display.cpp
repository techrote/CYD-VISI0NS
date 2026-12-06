#include "session.h"
#include "finite.h"
#include "async_display_kernel/app.h"
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>
using namespace visions;
using namespace visions::async_display;
namespace async_display_kernel::population {Scene* makeDoubleIndexReferenceSlowInternal();}
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL display line%d: %s\n",__LINE__,#x);std::abort();}}while(0)
namespace visions::async_display {
struct TestProbe {
 static bool promote(Session& s){return s.engine_.promote();}
 static bool secondPresent(Session& s,display::Sink& sink){SinkBridge bridge(sink);kd::FrameStats stats;return s.engine_.present(s.pipeline_,bridge,s.rows_,stats);}
 static uint64_t hash(Session& s){return s.engine_.frontInfo(true).state_hash;}
};
}
struct Gate {
 std::mutex mutex;std::condition_variable changed;bool entered=false,released=false;
 static bool hook(void* p){auto& g=*static_cast<Gate*>(p);std::unique_lock<std::mutex> lock(g.mutex);g.entered=true;g.changed.notify_all();g.changed.wait(lock,[&]{return g.released;});return true;}
 void await(){std::unique_lock<std::mutex> lock(mutex);changed.wait(lock,[&]{return entered;});}
 void release(){{std::lock_guard<std::mutex> lock(mutex);released=true;}changed.notify_all();}
};
struct Sink final:display::Sink {
 uint16_t* borrowed=nullptr;uint16_t* prepared=nullptr;display::Rect rect{},prect{};
 std::vector<uint16_t> snapshot,pixels=std::vector<uint16_t>(76800);unsigned submits=0,waits=0,prepares=0,ends=0;
 bool frame=false,swap=true;unsigned fail_begin=0,fail_prepare=0,fail_submit=0,fail_wait=0;
 std::function<void(unsigned)> waiting;
 static uint16_t endian(uint16_t value){return uint16_t((value<<8)|(value>>8));}
 void unchanged(){if(borrowed)CHECK(std::equal(snapshot.begin(),snapshot.end(),borrowed));}
 bool beginFrame()override{CHECK(!frame&&!borrowed&&!prepared);if(fail_begin)return false;frame=true;submits=waits=prepares=0;return true;}
 bool prepare(display::Rect r,uint16_t* p)override{CHECK(frame);unchanged();CHECK(p!=borrowed);++prepares;
   if(fail_prepare==prepares)return false;
   if(swap)for(int i=0;i<r.width*r.height;++i)p[i]=endian(p[i]);prepared=p;prect=r;return true;}
 bool submit(display::Rect r,uint16_t* p)override{CHECK(frame&&!borrowed);++submits;if(fail_submit==submits)return false;
   if(prepared){CHECK(prepared==p&&prect.x==r.x&&prect.y==r.y&&prect.width==r.width&&prect.height==r.height);}
   else if(swap)for(int i=0;i<r.width*r.height;++i)p[i]=endian(p[i]);
   prepared=nullptr;borrowed=p;rect=r;snapshot.assign(p,p+r.width*r.height);return true;}
 bool wait()override{CHECK(frame&&borrowed);++waits;if(waiting)waiting(waits);unchanged();
   for(int y=0;y<rect.height;++y)for(int x=0;x<rect.width;++x){auto value=borrowed[y*rect.width+x];pixels[(rect.y+y)*320+rect.x+x]=swap?endian(value):value;}
   borrowed=nullptr;snapshot.clear();return fail_wait!=waits;}
 void endFrame()override{CHECK(frame&&!borrowed);prepared=nullptr;frame=false;++ends;}
};
struct Storage {
 std::vector<uint8_t> primary=std::vector<uint8_t>(101376+64,0xa5),back=std::vector<uint8_t>(76800+64,0xa5);
 std::vector<uint16_t> first=std::vector<uint16_t>(5120+32,0xcafe),second=std::vector<uint16_t>(5120+32,0xcafe);
 Start start(const Palette& p,unsigned preset,uint32_t seed,unsigned rows=16){Start s;s.map_front=primary.data()+32;s.map_front_bytes=101376;s.back=back.data()+32;s.back_bytes=76800;s.first=first.data()+16;s.second=second.data()+16;s.strip_capacity_pixels=5120;s.palette=&p;s.preset=preset;s.seed=seed;s.strip_rows=rows;return s;}
 void guards(){for(auto* v:{&primary,&back}){CHECK(std::all_of(v->begin(),v->begin()+32,[](uint8_t x){return x==0xa5;}));CHECK(std::all_of(v->end()-32,v->end(),[](uint8_t x){return x==0xa5;}));}
   for(auto* v:{&first,&second}){CHECK(std::all_of(v->begin(),v->begin()+16,[](uint16_t x){return x==0xcafe;}));CHECK(std::all_of(v->end()-16,v->end(),[](uint16_t x){return x==0xcafe;}));}}
};
Palette palette(unsigned n){kernel::Palette source;kernel::makePalette(n,source);Palette p;std::copy(std::begin(source.colors),std::end(source.colors),p.colors);return p;}
kernel::Palette colors(const Palette& p){kernel::Palette k;std::copy(std::begin(p.colors),std::end(p.colors),k.colors);return k;}
std::vector<uint16_t> image(const kernel::Scene& scene,const Palette& p,Parameters params,int horizon){std::vector<uint16_t> out(76800);const auto colors0=colors(p);kernel::RenderContext rc{colors0,{params.x,params.y},int16_t(horizon)};for(int y=0;y<240;++y)scene.renderSpan(0,y,320,out.data()+y*320,rc);return out;}
void update(kernel::Scene& scene,const FrameContext* f,unsigned count){for(unsigned i=0;i<count;++i){kernel::FrameContext next;next.frame=f[i].frame;next.time_ms=f[i].time_ms;next.dt=f[i].dt;next.params={f[i].params.x,f[i].params.y};next.horizon_row=f[i].horizon_row;scene.update(next);}}
int main(){
 std::setvbuf(stdout,nullptr,_IONBF,0);unsigned compared=0,contexts=0,lease_checks=0;
 for(unsigned preset=0;preset<3;++preset)for(uint32_t seed:{0u,0x11223344u}){
   Storage storage;Session session;Palette p=palette(1);const unsigned strip_rows[]={16,8,4};auto start=storage.start(p,preset,seed,strip_rows[preset]);start.prepare=seed==0;CHECK(session.begin(start));
   std::vector<uint8_t> refmemory(101376);kernel::Arena arena(refmemory.data(),refmemory.size());std::unique_ptr<kernel::Scene> reference(kernel::population::makeDoubleIndexReferenceSlowInternal());CHECK(reference->init(arena,seed,preset));reference->setHorizonRow(-1,{.5f,.5f});
   Parameters old_params{.5f,.5f};int old_horizon=-1;Palette old_palette=p;unsigned step=0;uint64_t revision=0;
   for(unsigned group=0;group<40;++group){FrameContext f[4];const unsigned count=group%4+1;const int horizons[]={-1,32,144,80};
     for(unsigned i=0;i<count;++i){f[i].frame=step+i;f[i].time_ms=(step+i)*1000u/60u;f[i].params={float((group/7)%3)*.5f,float((group/11)%3)*.5f};f[i].horizon_row=int16_t(horizons[(group/9)%4]);}
     const auto expected=image(*reference,old_palette,old_params,old_horizon);const auto expected_state=reference->stateHash();CHECK(TestProbe::hash(session)==expected_state);
     Palette next_palette=palette(group%8);CHECK(session.prepare(f,count,next_palette,group+1));CHECK(!session.prepare(f,count,next_palette,999));
     // Source values are reused/poisoned after prepare. The actor owns copies.
     FrameContext retained[4];std::copy(f,f+count,retained);const Palette retained_palette=next_palette;
     for(auto& frame:f){frame.params={-1,-1};frame.compute=reinterpret_cast<ComputeExecutor*>(uintptr_t(1));}next_palette.colors[0]^=0xffff;
     Sink sink;const unsigned last=240/start.strip_rows;
     sink.waiting=[&](unsigned n){CHECK(session.stats().presenting);CHECK(!TestProbe::promote(session));CHECK(!TestProbe::secondPresent(session,sink));CHECK(!session.stop());Frame nested;CHECK(!session.presentAndPromote(sink,nested));CHECK(!session.prepare(retained,count,retained_palette,999));if(n==last)CHECK(TestProbe::hash(session)==expected_state);++lease_checks;};
     Frame frame;CHECK(session.presentAndPromote(sink,frame)&&frame.completed&&frame.promoted);CHECK(sink.pixels==expected);CHECK(!sink.borrowed&&!sink.prepared&&!sink.frame);
     CHECK(frame.presented_scene_frame==step&&frame.presented_sequence==group&&frame.presented_revision==revision);step+=count;contexts+=count;++compared;revision=group+1;
     CHECK(frame.prepared_scene_frame==step&&frame.prepared_sequence==group+1&&frame.prepared_revision==revision);CHECK(frame.pipeline.generated_pixels==76800&&frame.pipeline.transmitted_pixels==76800&&frame.pipeline.submissions==last);CHECK(sink.prepares==(start.prepare?last:0));
     update(*reference,retained,count);old_params=retained[count-1].params;old_horizon=retained[count-1].horizon_row;old_palette=retained_palette;CHECK(TestProbe::hash(session)==reference->stateHash());storage.guards();
   }
   CHECK(session.stop()&&!session.active());CHECK(session.stats().accepted_jobs==40&&session.stats().completed_contexts==100);storage.guards();std::printf("PASS exact route preset=%u seed=%08x prepared-final=%u last-displayed=96\n",preset,seed,step);
 }
 // Real producer/render overlap and held final wait; front cannot be promoted.
 {Storage storage;Session session;Palette p=palette(1);Gate gate;auto start=storage.start(p,0,0);CHECK(session.begin(start,{Gate::hook,&gate}));FrameContext f;CHECK(session.prepare(&f,1,p,1));gate.await();
   Sink sink;sink.waiting=[&](unsigned n){if(n==15){CHECK(session.stats().producer_busy&&session.stats().presenting);CHECK(!TestProbe::promote(session));gate.release();}};
   Frame frame;CHECK(session.presentAndPromote(sink,frame));CHECK(session.stats().overlap_observations==1);CHECK(session.stop());storage.guards();}
 // Boolean sink failures must release every DMA borrow and require stop.
 unsigned failures=0;for(unsigned kind=0;kind<7;++kind){Storage storage;Session session;Palette p=palette(1);auto start=storage.start(p,0,0);CHECK(session.begin(start));FrameContext f;CHECK(session.prepare(&f,1,p,1));Sink sink;
   if(kind==0)sink.fail_begin=1;if(kind==1)sink.fail_prepare=1;if(kind==2)sink.fail_prepare=3;if(kind==3)sink.fail_submit=1;if(kind==4)sink.fail_submit=3;if(kind==5)sink.fail_wait=1;if(kind==6)sink.fail_wait=15;
   Frame frame;CHECK(!session.presentAndPromote(sink,frame)&&session.failure()==Failure::Present);CHECK(!sink.borrowed&&!sink.prepared&&!sink.frame);CHECK(!session.prepare(&f,1,p,2));CHECK(session.stop());CHECK(session.stats().completed_contexts==1);storage.guards();++failures;}
 // Geometry/input admission failures do not mutate actor memory or start work.
 {Storage storage;Palette p=palette(1);auto good=storage.start(p,0,0);for(unsigned kind=0;kind<5;++kind){Session s;auto bad=good;if(kind==0)bad.map_front_bytes=101375;if(kind==1)bad.back=bad.map_front;if(kind==2)bad.first=static_cast<uint16_t*>(bad.back);if(kind==3)bad.strip_rows=3;if(kind==4)bad.second=bad.first;CHECK(!s.begin(bad)&&!s.active());CHECK(std::all_of(storage.primary.begin(),storage.primary.end(),[](uint8_t v){return v==0xa5;}));CHECK(std::all_of(storage.back.begin(),storage.back.end(),[](uint8_t v){return v==0xa5;}));storage.guards();}}
 // Bounded finite runner labels the final prepared cache as not displayed.
 {Storage storage;Session session;Palette p=palette(1);auto start=storage.start(p,0,0);CHECK(session.begin(start));Sink sink;
   auto fill=[](void*,unsigned i,Packet& out){out.count=i%4+1;out.palette=palette(1);out.revision=i+1;for(unsigned n=0;n<out.count;++n){out.frames[n].frame=i*4+n;out.frames[n].params={.5f,.5f};}return true;};
   const auto done=runFinite(session,sink,16,fill,nullptr);CHECK(done.completed&&done.stopped&&done.displayed_frames==16&&done.last_displayed_sequence==15&&done.last_displayed_scene_frame==36&&done.final_prepared_sequence==16&&done.final_prepared_scene_frame==40&&done.actor.completed_contexts==40);CHECK(!session.active());
   CHECK(session.begin(start));const auto invalid=runFinite(session,sink,129,fill,nullptr);CHECK(!invalid.completed&&invalid.stopped&&invalid.displayed_frames==0&&invalid.actor.accepted_jobs==0);storage.guards();}
 {Storage storage;Session session;Palette p=palette(1);auto start=storage.start(p,0,0);CHECK(session.begin(start));FrameContext f;CHECK(!session.prepare(&f,0,p,1)&&!session.prepare(&f,5,p,1));f.params.x=-1;CHECK(!session.prepare(&f,1,p,1));f.params.x=.5f;f.horizon_row=31;CHECK(!session.prepare(&f,1,p,1));f.horizon_row=-1;f.compute=reinterpret_cast<ComputeExecutor*>(uintptr_t(1));CHECK(!session.prepare(&f,1,p,1));f.compute=nullptr;CHECK(session.prepare(&f,1,p,1));CHECK(session.stop());CHECK(session.stats().completed_contexts==1);storage.guards();}
 std::printf("PASS full_RGB565_frames=%u supplied_contexts=%u held-strip-lease-checks=%u sink_failure_routes=%u; copiedcontrols/palettes, exactsequences, realhostproducer, finalDMAbridge, reentrantreject, shutdown. Hardware NOT RUN\n",compared,contexts,lease_checks,failures);
}
