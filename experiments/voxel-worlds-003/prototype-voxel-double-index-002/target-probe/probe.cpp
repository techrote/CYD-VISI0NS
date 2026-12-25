// ET_REL retention/resource probe only: no app entry point or image packaging.
#include "../double_index.cpp"
#if defined(DOUBLE_INDEX_FAKE_SDK)
#error "Target retention/resource probe must use the actual ESP32 SDK"
#endif
namespace visions::double_index {
struct ResourceProbe {
  static constexpr size_t impl=sizeof(Engine::Impl),slot=sizeof(Slot);
  static constexpr size_t implAlignment=alignof(Engine::Impl);
  static constexpr auto loop=&Engine::Impl::loop;
};
}
using namespace visions;
using namespace visions::double_index;
using namespace visions::double_index::platform;
extern "C" {
__attribute__((used,section(".lab_sizes"))) extern const uint32_t lab_sizes[]={
  sizeof(Engine),ResourceProbe::impl,ResourceProbe::slot,sizeof(FrameContext),sizeof(std::array<FrameContext,4>),
  sizeof(Palette),sizeof(Mutex),sizeof(Condition),sizeof(Worker),kMapFrontBytes,kCacheBytes,
  kProducerStackBytes,sizeof(StaticTask_t),kWaiterCapacity,kProducerCore,kDisplayCore,kProducerPriority,
  configTICK_RATE_HZ,configSUPPORT_STATIC_ALLOCATION,sizeof(StaticSemaphore_t),sizeof(SemaphoreHandle_t),sizeof(Stats),
  ResourceProbe::implAlignment,alignof(Slot),alignof(FrameContext)
};
}
#define RETAIN(name,expression) __attribute__((used)) auto name=expression
RETAIN(root_begin,&Engine::begin);RETAIN(root_split,&Engine::beginSplit);
RETAIN(root_submit,&Engine::submit);RETAIN(root_ready,&Engine::waitReady);
RETAIN(root_promote,&Engine::promote);RETAIN(root_present,&Engine::present);
RETAIN(root_cancel,&Engine::cancel);RETAIN(root_drain,&Engine::drain);
RETAIN(root_reset,&Engine::reset);RETAIN(root_stop,&Engine::stop);
RETAIN(root_front,&Engine::frontInfo);RETAIN(root_producer,&Engine::producerInfo);
RETAIN(root_stats,&Engine::stats);RETAIN(root_impl_loop,ResourceProbe::loop);
RETAIN(root_worker_start,&Worker::start);RETAIN(root_worker_join,&Worker::join);
RETAIN(root_worker_hwm,&Worker::observeStack);RETAIN(root_mutex_lock,&Mutex::lock);
RETAIN(root_mutex_unlock,&Mutex::unlock);RETAIN(root_notify,&Condition::notify_all);
