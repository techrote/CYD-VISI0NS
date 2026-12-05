#if defined(VISIONS_ASYNC_ADMISSION_EXPERIMENT) || defined(VISIONS_ASYNC_ADMISSION_HOST_MODEL)
#include "probe.h"
#include "async_probe_kernel/app.h"
#include "private/double_index.inc"

namespace async_probe_kernel::double_index {
struct ResourceProbe {
  static constexpr size_t control=sizeof(Engine::Impl),alignment=alignof(Engine::Impl);
};
}
namespace visions::async_admission {
namespace {
namespace kernel=async_probe_kernel;
namespace di=kernel::double_index;
class ConcreteDriver final:public Driver {
 public:
  bool begin(void* primary,void* back)override {
    last={};
    kernel::Palette palette;kernel::makePalette(1,palette);
    return engine.beginSplit({primary,kPrimaryBytes},{back,kBackBytes},0x414d4252u,0,palette,
      {0.5f,0.5f},-1,{},di::ProducerStrategy::Batched,false);
  }
  bool submit()override {
    kernel::FrameContext frames[3];kernel::Palette palette;kernel::makePalette(1,palette);
    for(unsigned i=0;i<3;++i){frames[i].frame=i;frames[i].time_ms=i*1000u/60u;
      frames[i].params={0.5f,0.5f};frames[i].horizon_row=-1;frames[i].compute=nullptr;}
    return engine.submit(frames,3,palette);
  }
  bool wait()override{return engine.waitReady();}
  bool promote()override{return engine.promote();}
  bool drain()override{return engine.drain();}
  bool stop()override {
    if(!engine.stop())return false;
    last=info();
    // stop() joins but Impl is retained by Engine until destruction. Retire its
    // mutexes/control before the controller frees back or restores the arena.
    engine.~Engine();new(&engine)di::Engine();return true;
  }
  bool active()const override{return engine.stats().active;}
  EngineInfo info()const override {
    const auto s=engine.stats();if(!s.active&&!s.stopping)return last;const auto f=engine.frontInfo(false);
    return {s.accepted_jobs,s.completed_jobs,s.completed_contexts,s.promoted_jobs,f.sequence,
      f.scene_frame,s.sync_errors,s.worker_stack_hwm_bytes,s.failed,s.active,s.ready,s.producer_busy};
  }
  Sizes sizes()const override {
#if defined(DOUBLE_INDEX_FREERTOS)
    return {sizeof(di::Engine),di::ResourceProbe::control,di::ResourceProbe::alignment,
      di::platform::kProducerStackBytes,sizeof(StaticTask_t),sizeof(ConcreteDriver)};
#else
    return {sizeof(di::Engine),di::ResourceProbe::control,di::ResourceProbe::alignment,0,0,sizeof(ConcreteDriver)};
#endif
  }
 private:di::Engine engine;EngineInfo last{};
};
}
Driver& targetDriver(){static ConcreteDriver driver;return driver;}
} // namespace

#endif
