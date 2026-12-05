#pragma once
#include "session.h"
#include "visions/app.h"
#include <string_view>
namespace visions::async_display {
constexpr size_t kPrimaryBytes=101376,kBackBytes=76800;
struct Saved {char scene[48]{};size_t index=0;unsigned preset=0,palette=0;uint32_t seed=0,prior_step=0;SceneModel model=SceneModel::Default;Parameters params{};int16_t horizon=-1;bool paused=false,hud=false;};
struct Request {uint32_t id=0;unsigned presents=0,steps=0;};
enum class Stage:uint8_t {BeforeRelease,Released,BackAllocated,EngineStarted,DemoComplete,EngineStopped,BackFreed,IdleGrace,Restored};
const char* stageName(Stage);
struct Metric {uint64_t queue_us=0,advance_outside_present_us=0,owner_cycle_us=0,display_interval_us=0;Frame frame{};};
struct Hooks {
 void* context=nullptr;bool(*drain)(void*)=nullptr;void*(*allocate_back)(void*,size_t)=nullptr;void(*free_back)(void*,void*)=nullptr;
 bool(*observe)(void*,Stage)=nullptr;bool(*sample)(void*,unsigned,const Metric&)=nullptr;
 void(*yield_frame)(void*)=nullptr;void(*idle_grace)(void*)=nullptr;void(*invalidate)(void*)=nullptr;
 bool(*restore)(void*,App&,const Saved&)=nullptr;
 bool(*stop_session)(void*,Session&)=nullptr; // host fault injection; true means joined+retired
};
struct Result {
 Saved saved{};di::Stats actor{};const char* outcome="not-started";
 uint32_t private_seed=0x414d4252u;unsigned displayed=0,recorded=0,queued=0;
 uint32_t last_displayed_frame=0,final_prepared_frame=0;uint64_t last_displayed_sequence=0,last_displayed_revision=0,final_prepared_sequence=0;
 bool pass=false,released=false,back_allocated=false,started=false,stopped=false,restored=false,arena_quarantined=false,observations_ok=true,metadata_ok=true,job_info_valid=false;
};
bool restore(App&,const Saved&,ComputeExecutor*);
// One core1 caller owns App/strips/SPI. No normal command/input/OTA callback is
// serviced inside the loan. Session must persist if joined stop fails.
Result run(App&,void* primary,size_t capacity,ComputeExecutor*,Session&,display::Sink&,uint16_t* first,uint16_t* second,size_t strip_pixels,const Request&,const Hooks&,kd::Clock);
bool parse(std::string_view,Request&,bool& recognized);
}
