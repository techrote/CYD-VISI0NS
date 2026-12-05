#pragma once
#include "visions/app.h"
#include <cstdint>
#include <string_view>

namespace visions::async_admission {
constexpr size_t kPrimaryBytes=101376,kBackBytes=76800;
struct Saved {
  char scene[48]{};
  size_t index=0;
  unsigned preset=0,palette=0;
  uint32_t seed=0,prior_step=0;
  SceneModel model=SceneModel::Default;
  Parameters params{};
  int16_t horizon=-1;
  bool paused=false,hud=false;
};
struct EngineInfo {
  uint64_t accepted=0,completed=0,contexts=0,promoted=0,sequence=0;
  uint32_t prepared_frame=0,sync_errors=0;
  size_t worker_stack_hwm_bytes=0;
  bool failed=false,active=false,ready=false,producer_busy=false;
};
struct Sizes {size_t engine=0,control=0,alignment=0,stack_request=0,tcb_api=0,driver_static=0;};
// Driver remains alive if stop fails. No fallback may touch its borrowed arena.
class Driver {
 public:
  virtual ~Driver()=default;
  virtual bool begin(void* primary,void* back)=0;
  virtual bool submit()=0;
  virtual bool wait()=0;
  virtual bool promote()=0;
  virtual bool drain()=0;
  virtual bool stop()=0;
  virtual bool active()const=0;
  virtual EngineInfo info()const=0;
  virtual Sizes sizes()const=0;
};
enum class Stage:uint8_t {BeforeRelease,Released,BackAllocated,EngineStarted,JobPromoted,EngineStopped,BackFreed,IdleGrace,Restored};
const char* stageName(Stage);
struct Hooks {
  void* context=nullptr;
  bool (*drain_display_and_uart)(void*)=nullptr;
  void* (*allocate_back)(void*,size_t)=nullptr;
  void (*free_back)(void*,void*)=nullptr;
  bool (*observe)(void*,Stage)=nullptr; // never invokes App/input/OTA mutations
  void (*idle_grace)(void*)=nullptr;
  void (*invalidate)(void*)=nullptr;
  bool (*restore)(void*,App&,const Saved&)=nullptr; // null uses real App restore
};
struct Result {
  Saved saved{};
  EngineInfo job{};
  const char* outcome="not-started";
  bool released=false,back_allocated=false,started=false,submitted=false;
  bool stopped=false,restored=false,telemetry_ok=true,arena_owned=false,pass=false,job_info_valid=false;
};
// Task-context synchronous controller. Caller admits only idle, verified OTA
// application and prevents all other lifecycle/input/render callbacks while run.
// All failures after release restore a fresh frame0 scene, except a failed stop:
// that quarantines the arena and deliberately retains the Driver/back allocation.
Result run(App&,void* primary,size_t capacity,ComputeExecutor* saved_compute,Driver&,const Hooks&);
bool restore(App&,const Saved&,ComputeExecutor*);
// Recognized command errors are distinguished from unrelated normal commands.
bool parse(std::string_view,uint32_t& request,bool& recognized);
Driver& targetDriver();
} // namespace visions::async_admission
