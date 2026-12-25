#pragma once
#include "async_display_kernel/display/pipeline.h"
#include <cstddef>
#include <cstdint>

namespace async_display_kernel::double_index {
constexpr size_t kMapBytes=24576;
constexpr size_t kCacheBytes=76800;
constexpr size_t kMapFrontBytes=kMapBytes+kCacheBytes;
constexpr size_t kArenaBytes=kMapBytes+2*kCacheBytes;
struct StorageSpan {void* memory=nullptr;size_t bytes=0;};
struct Hook { bool (*before_job)(void*)=nullptr; void* context=nullptr; };
enum class ProducerStrategy:uint8_t {Sequential,Batched};
struct FrontInfo {
  uint64_t generation=0,sequence=0,state_hash=0,context_hash=0;
  bool state_hash_valid=false,context_hash_valid=false;
  uint32_t scene_frame=0;
  unsigned preset=0,contexts=0;
  int horizon=0;
};
struct Stats {
  uint64_t accepted_jobs=0,completed_jobs=0,cancelled_jobs=0,promoted_jobs=0;
  uint64_t accepted_contexts=0,completed_contexts=0,overlap_observations=0;
  bool producer_busy=false,ready=false,presenting=false,failed=false,active=false;
  bool resetting=false,quiescing=false,stopping=false;
  ProducerStrategy strategy=ProducerStrategy::Batched;
  bool context_audit=false;
  uint32_t sync_errors=0;
  size_t worker_stack_hwm_bytes=0;
};
// Isolated host/FreeRTOS laboratory. One persistent producer, one owner/presenter,
// one copied job (1..4 contexts), two externally owned indexed caches.
// No job borrows a ComputeExecutor; non-null FrameContext.compute is rejected.
class Engine {
 public:
  Engine()=default;
  ~Engine();
  Engine(const Engine&)=delete;Engine& operator=(const Engine&)=delete;
  bool begin(void* storage,size_t bytes,uint32_t seed,unsigned preset,
             const Palette&,Parameters={},int16_t horizon=-1,Hook={},
             ProducerStrategy=ProducerStrategy::Batched,bool audit_contexts=false);
  bool beginSplit(StorageSpan map_front,StorageSpan back,uint32_t seed,unsigned preset,
             const Palette&,Parameters={},int16_t horizon=-1,Hook={},
             ProducerStrategy=ProducerStrategy::Batched,bool audit_contexts=false);
  bool submit(const FrameContext*,unsigned count,const Palette&);
  bool waitReady();
  bool promote();
  bool present(display::Pipeline&,display::Sink&,display::SerialRows&,
               display::FrameStats&,display::Clock={},display::ServiceHook={});
  // Accepted contexts finish exactly once; cancellation discards publication.
  // Blocking lifecycle calls from this thread's active presentation reject.
  bool cancel();
  bool drain();
  bool reset(uint32_t seed,unsigned preset,const Palette&,Parameters={},int16_t horizon=-1);
  bool stop();
  FrontInfo frontInfo(bool compute_hash=false)const;
  FrontInfo producerInfo(bool compute_hash=false)const;
  Stats stats()const;
  static size_t objectBytes();
 private:
  friend struct ResourceProbe;
  struct Impl;Impl* impl_=nullptr;
};
Scene* makeDoubleIndexReference();
} // namespace async_display_kernel::double_index
