#include "double_index.h"
#include "platform.h"
#include "candidate/amber_kernel.inc"
#include <array>
#include <cmath>
#include <exception>

namespace async_display_kernel::population { Scene* makeDoubleIndexReferenceInternal(); }
namespace async_display_kernel::double_index {
namespace {
struct Slot {
  uint8_t* image=nullptr;
  Palette palette{};
  std::array<FrameContext,4> frames{};
  FrontInfo info{};
  Parameters params{};
  uint32_t seed=0,cameraY=0,angle=0;
  int cameraX=0,horizonOverride=-1,eye=0;
};
bool controls(Parameters p,int horizon) {
  return std::isfinite(p.x)&&std::isfinite(p.y)&&p.x>=0&&p.x<=1&&p.y>=0&&p.y<=1&&
    (horizon==-1||(horizon>=32&&horizon<=144));
}
bool span(StorageSpan value,size_t minimum){
  const auto address=reinterpret_cast<uintptr_t>(value.memory);
  return value.memory&&value.bytes>=minimum&&value.bytes<=UINTPTR_MAX-address&&platform::admitStorage(value.memory,value.bytes);
}
bool separate(StorageSpan a,StorageSpan b){
  const auto first=reinterpret_cast<uintptr_t>(a.memory),second=reinterpret_cast<uintptr_t>(b.memory);
  return first<=second?a.bytes<=second-first:b.bytes<=first-second;
}
uint64_t contextHash(const FrameContext* frames,unsigned count) {
  uint64_t h=14695981039346656037ull;
  for(unsigned i=0;i<count;++i) {
    const auto& f=frames[i];h=hashBytes(&f.frame,sizeof(f.frame),h);h=hashBytes(&f.time_ms,sizeof(f.time_ms),h);
    h=hashBytes(&f.dt,sizeof(f.dt),h);h=hashBytes(&f.params.x,sizeof(f.params.x),h);
    h=hashBytes(&f.params.y,sizeof(f.params.y),h);h=hashBytes(&f.horizon_row,sizeof(f.horizon_row),h);
  }
  return h;
}
uint64_t snapshotHash(const uint8_t* maps,const Slot& s) {
  using population::hashWord;
  uint64_t h=hashBytes(maps,kMapBytes);h=hashBytes(s.image,kCacheBytes,h);
  h=hashWord(h,s.seed);h=hashWord(h,s.info.preset);h=hashWord(h,s.info.scene_frame);
  h=hashWord(h,uint32_t(s.cameraX));h=hashWord(h,s.cameraY);h=hashWord(h,s.angle);
  h=hashWord(h,uint32_t(s.info.horizon));return hashWord(h,uint32_t(s.horizonOverride));
}
class FrontScene final:public Scene {
 public:
  FrontScene(const Slot& slot,const uint8_t* maps):slot_(slot),maps_(maps){}
  const SceneInfo& info()const override {
    static const SceneInfo i{"amber-double-front","Amber immutable front","isolated async lab","Frozen indexed snapshot","pace","eye",{"A","B","C"},kArenaBytes,0x414d4252};return i;
  }
  bool init(Arena&,uint32_t,unsigned)override{return false;}
  void update(const FrameContext&)override{}
  uint64_t stateHash()const override{return snapshotHash(maps_,slot_);}
  void renderSpan(int x,int y,int count,uint16_t* out,const RenderContext& r)const override {
    for(int i=0;i<count;++i) {
      const unsigned code=slot_.image[y*kWidth+x+i];
      if(code){out[i]=r.palette[code];continue;}
      const int horizon=slot_.info.horizon;
      const int band=std::min(40,y*42/std::max(1,horizon));
      int color=(slot_.info.preset==2?10:slot_.info.preset==1?18:12)+band;
      const int sunX=218+population::sine(slot_.info.scene_frame*9u)/10000;
      const int sunY=std::max(3,horizon-22);
      if(std::abs(x+i-sunX)<9&&std::abs(y-sunY)<5)color+=30;
      out[i]=r.palette[unsigned(std::max(1,std::min(250,color)))];
    }
  }
 private:const Slot& slot_;const uint8_t* maps_;
};
}

struct Engine::Impl {
  mutable platform::Mutex mutex;
  platform::Mutex lifecycle;
  platform::Condition changed;
  platform::Worker worker;
  platform::ThreadId presenter{},workerId{},ownerId{};
  population::AmberShear kernel;
  uint8_t* storage=nullptr;uint8_t* backStorage=nullptr;
  Slot slots[2];unsigned front=0,back=1,job=1;
  Hook hook{};Stats counters{};FrontInfo producerLast{};
  ProducerStrategy strategy=ProducerStrategy::Batched;bool auditContexts=false;
  bool active=false,stopping=false,resetting=false,presenting=false,quiescing=false;
  bool queued=false,writing=false,ready=false,discard=false,failed=false,workerReady=false,frontValid=false;
  uint64_t nextSequence=1,generation=0;

  void capture(Slot& slot) {
    kernel.labCapture(slot.seed,slot.info.scene_frame,slot.cameraY,slot.cameraX,slot.angle,
      slot.info.preset,slot.info.horizon,slot.horizonOverride,slot.eye);
    slot.info.state_hash=0;slot.info.state_hash_valid=false;
  }
  bool world(uint32_t seed,unsigned preset,const Palette& palette,Parameters p,int16_t horizon) {
    frontValid=false;
    Arena arena(storage,kMapFrontBytes);if(!kernel.init(arena,seed,preset))return false;
    kernel.setHorizonRow(horizon,p);
    slots[0]=Slot{};slots[1]=Slot{};
    slots[0].image=storage+kMapBytes;slots[1].image=backStorage;
    front=0;back=1;ready=false;discard=false;nextSequence=1;
    ++generation;slots[front].info.generation=generation;
    slots[front].palette=palette;slots[front].params=p;capture(slots[front]);producerLast=slots[front].info;frontValid=true;return true;
  }
  bool selfBlocked()const {
    platform::LockGuard guard(mutex);const auto id=platform::currentThread();
    return (presenting&&presenter==id)||(active&&workerId==id);
  }
  template<class Predicate>bool await(platform::UniqueLock& lock,Predicate predicate){
    if(changed.wait(lock,predicate))return true;
    // Exhaustion is an explicit sync failure. Quarantine, then keep owner
    // storage alive until accepted work/front leases really finish.
    ++counters.sync_errors;failed=true;stopping=true;discard=true;ready=false;changed.notify_all();
    while(!predicate()){lock.unlock();platform::pause();lock.lock();}return false;
  }
  void loop() {
    platform::UniqueLock lock(mutex);workerId=platform::currentThread();workerReady=true;changed.notify_all();
    for(;;) {
      await(lock,[&]{return queued||stopping;});
      if(!queued){if(stopping)break;continue;}
      const unsigned index=job;queued=false;lock.unlock();
      const bool okay=platform::guarded([&]{
        if(hook.before_job&&!hook.before_job(hook.context))return false;
        {
          Slot& slot=slots[index];kernel.labBindImage(slot.image);
          if(strategy==ProducerStrategy::Batched)kernel.updateBatch(slot.frames.data(),slot.info.contexts);
          else for(unsigned i=0;i<slot.info.contexts;++i)kernel.update(slot.frames[i]);
          capture(slot);
        }
        return true;
      });
      worker.observeStack();
      lock.lock();writing=false;
      if(okay){++counters.completed_jobs;counters.completed_contexts+=slots[index].info.contexts;producerLast=slots[index].info;}
      else failed=true;
      if(discard||stopping||failed||!okay){ready=false;if(okay)++counters.cancelled_jobs;}
      else ready=true;
      discard=false;changed.notify_all();lock.unlock();platform::afterJob();lock.lock();
    }
    changed.notify_all();
  }
};

Engine::~Engine(){if(!stop())std::terminate();platform::destroy(impl_);}
size_t Engine::objectBytes(){return sizeof(Engine)+sizeof(Impl);}
bool Engine::begin(void* memory,size_t bytes,uint32_t seed,unsigned preset,const Palette& palette,
                   Parameters params,int16_t horizon,Hook hook,ProducerStrategy strategy,bool audit_contexts) {
  const auto address=reinterpret_cast<uintptr_t>(memory);
  if(!memory||bytes<kArenaBytes||bytes>UINTPTR_MAX-address)return false;
  return beginSplit({memory,kMapFrontBytes},{reinterpret_cast<void*>(address+kMapFrontBytes),bytes-kMapFrontBytes},seed,preset,palette,params,horizon,hook,strategy,audit_contexts);
}
bool Engine::beginSplit(StorageSpan primary,StorageSpan back,uint32_t seed,unsigned preset,const Palette& palette,
                   Parameters params,int16_t horizon,Hook hook,ProducerStrategy strategy,bool audit_contexts) {
  if(impl_||!platform::beginOnDisplayCore()||!span(primary,kMapFrontBytes)||!span(back,kCacheBytes)||!separate(primary,back)||preset>=3||!controls(params,horizon)||
     (strategy!=ProducerStrategy::Sequential&&strategy!=ProducerStrategy::Batched))return false;
  Impl* p=platform::create<Impl>();if(!p)return false;
  if(!p->mutex.valid()||!p->lifecycle.valid()||!p->changed.valid()){platform::destroy(p);return false;}
  p->storage=static_cast<uint8_t*>(primary.memory);p->backStorage=static_cast<uint8_t*>(back.memory);p->hook=hook;p->ownerId=platform::currentThread();
  p->strategy=strategy;p->auditContexts=audit_contexts;
  p->active=true;
  if(!p->worker.start([](void* context){static_cast<Impl*>(context)->loop();},p)){platform::destroy(p);return false;}
  bool okay;{platform::UniqueLock lock(p->mutex);okay=p->await(lock,[&]{return p->workerReady;});}
  if(!okay){p->worker.join();platform::destroy(p);return false;}
  // Admit all fallible control/task allocations while the producer is parked,
  // before rebaking caller-owned map/front bytes. No job can exist yet.
  {platform::LockGuard lock(p->mutex);okay=p->world(seed,preset,palette,params,horizon);
    if(!okay){p->stopping=true;p->active=false;p->changed.notify_all();}}
  if(!okay){p->worker.join();platform::destroy(p);return false;}
  impl_=p;return true;
}
bool Engine::submit(const FrameContext* frames,unsigned count,const Palette& palette) {
  if(!impl_||!frames||count<1||count>4)return false;
  for(unsigned i=0;i<count;++i)if(frames[i].compute||!controls(frames[i].params,frames[i].horizon_row)||
      !std::isfinite(frames[i].dt)||frames[i].dt<0)return false;
  Impl& p=*impl_;platform::LockGuard lock(p.mutex);
  if(!p.active||p.stopping||p.resetting||p.quiescing||p.failed||p.writing||p.ready)return false;
  Slot& slot=p.slots[p.back];slot.palette=palette;slot.params=frames[count-1].params;
  slot.info.generation=p.generation;slot.info.sequence=p.nextSequence++;slot.info.contexts=count;
  slot.info.context_hash_valid=p.auditContexts;slot.info.context_hash=p.auditContexts?contextHash(frames,count):0;
  slot.info.state_hash=0;slot.info.state_hash_valid=false;
  for(unsigned i=0;i<count;++i)slot.frames[i]=frames[i];
  p.job=p.back;p.writing=true;p.queued=true;p.discard=false;
  ++p.counters.accepted_jobs;p.counters.accepted_contexts+=count;p.changed.notify_all();return true;
}
bool Engine::waitReady() {
  if(!impl_||impl_->selfBlocked())return false;Impl& p=*impl_;platform::UniqueLock lock(p.mutex);
  p.await(lock,[&]{return p.ready||!p.writing||p.failed||!p.active;});return p.ready&&!p.failed&&p.active;
}
bool Engine::promote() {
  if(!impl_)return false;Impl& p=*impl_;platform::LockGuard lock(p.mutex);
  if(!p.active||p.resetting||p.quiescing||p.stopping||p.failed||p.presenting||!p.ready)return false;
  std::swap(p.front,p.back);p.ready=false;++p.counters.promoted_jobs;return true;
}
bool Engine::present(display::Pipeline& pipeline,display::Sink& sink,display::SerialRows& rows,
                     display::FrameStats& stats,display::Clock clock,display::ServiceHook service) {
  if(!impl_)return false;Impl& p=*impl_;unsigned index;
  {platform::LockGuard lock(p.mutex);
    if(!platform::displayOwner(p.ownerId)||!p.active||!p.frontValid||p.resetting||p.quiescing||p.stopping||p.failed||p.presenting||p.workerId==platform::currentThread())return false;
    p.presenting=true;p.presenter=platform::currentThread();index=p.front;
    if(p.writing)++p.counters.overlap_observations;
  }
  // The synchronous pipeline returns only after its final DMA drain, on both
  // success and boolean I/O failure. No RGB565 borrow survives this call.
  Slot& slot=p.slots[index];FrontScene scene(slot,p.storage);
  const RenderContext context{slot.palette,slot.params,int16_t(slot.horizonOverride)};
  const bool okay=pipeline.present(scene,context,sink,rows,stats,clock,nullptr,service);
  {platform::LockGuard lock(p.mutex);p.presenting=false;p.presenter={};p.changed.notify_all();}
  return okay;
}
bool Engine::drain() {
  if(!impl_)return true;if(impl_->selfBlocked())return false;Impl& p=*impl_;
  platform::LockGuard life(p.lifecycle);platform::UniqueLock lock(p.mutex);
  p.quiescing=true;p.await(lock,[&]{return !p.writing&&!p.presenting;});p.quiescing=false;return !p.failed;
}
bool Engine::cancel() {
  if(!impl_)return true;if(impl_->selfBlocked())return false;Impl& p=*impl_;
  platform::LockGuard life(p.lifecycle);platform::UniqueLock lock(p.mutex);
  p.quiescing=true;
  if(p.ready){p.ready=false;++p.counters.cancelled_jobs;}
  if(p.writing)p.discard=true;
  p.await(lock,[&]{return !p.writing&&!p.presenting;});p.quiescing=false;return !p.failed;
}
bool Engine::reset(uint32_t seed,unsigned preset,const Palette& palette,Parameters params,int16_t horizon) {
  if(!impl_||preset>=3||!controls(params,horizon)||impl_->selfBlocked())return false;Impl& p=*impl_;
  platform::LockGuard life(p.lifecycle);platform::UniqueLock lock(p.mutex);
  if(!p.active||p.stopping)return false;p.resetting=true;
  if(p.writing)p.discard=true;if(p.ready){p.ready=false;++p.counters.cancelled_jobs;}
  const bool drained=p.await(lock,[&]{return !p.writing&&!p.presenting;});
  if(!drained||p.stopping){p.resetting=false;p.changed.notify_all();return false;}
  p.failed=!p.world(seed,preset,palette,params,horizon);p.resetting=false;p.changed.notify_all();return !p.failed;
}
bool Engine::stop() {
  if(!impl_)return true;if(impl_->selfBlocked())return false;Impl& p=*impl_;
  platform::LockGuard life(p.lifecycle);
  {platform::UniqueLock lock(p.mutex);p.stopping=true;p.discard=true;
    if(p.ready){p.ready=false;++p.counters.cancelled_jobs;}p.changed.notify_all();
    p.await(lock,[&]{return !p.writing&&!p.presenting;});p.active=false;}
  if(p.worker.joinable())p.worker.join();return true;
}
FrontInfo Engine::frontInfo(bool compute_hash)const {
  if(!impl_)return {};Impl& p=*impl_;platform::LockGuard lock(p.mutex);FrontInfo info=p.slots[p.front].info;
  if(compute_hash&&p.active&&p.frontValid){info.state_hash=snapshotHash(p.storage,p.slots[p.front]);info.state_hash_valid=true;}return info;
}
FrontInfo Engine::producerInfo(bool compute_hash)const {
  if(!impl_)return {};Impl& p=*impl_;platform::LockGuard lock(p.mutex);FrontInfo info=p.producerLast;
  if(compute_hash&&p.active&&!p.writing&&!p.failed){info.state_hash=p.kernel.stateHash();info.state_hash_valid=true;}return info;
}
Stats Engine::stats()const {
  if(!impl_)return {};Impl& p=*impl_;platform::LockGuard lock(p.mutex);Stats s=p.counters;
  s.producer_busy=p.writing;s.ready=p.ready;s.presenting=p.presenting;s.failed=p.failed;s.active=p.active;
  s.resetting=p.resetting;s.quiescing=p.quiescing;s.stopping=p.stopping;s.strategy=p.strategy;s.context_audit=p.auditContexts;s.worker_stack_hwm_bytes=p.worker.stackHighWater();return s;
}
#if !defined(DOUBLE_INDEX_FREERTOS)
Scene* makeDoubleIndexReference(){return population::makeDoubleIndexReferenceInternal();}
#endif
} // namespace async_display_kernel::double_index
