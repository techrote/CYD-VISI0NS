#pragma once
#include "session.h"
namespace visions::async_display {
struct Packet {FrameContext frames[4];unsigned count=0;Palette palette{};uint64_t revision=0;};
enum class FiniteFailure:uint8_t {None,InvalidPlan,Fill,Submit,PresentOrAdvance,Stop};
struct FiniteResult {
  bool completed=false,stopped=false;unsigned displayed_frames=0;
  uint32_t last_displayed_scene_frame=0,final_prepared_scene_frame=0;
  uint64_t last_displayed_sequence=0,last_displayed_revision=0,final_prepared_sequence=0;
  Failure failure=Failure::None;di::Stats actor{};
  FiniteFailure finite_failure=FiniteFailure::None;
};
// Owner-only bounded fixed-context demo. fill writes one reusable packet and
// must not mutate Session/lifecycle/storage or perform UART/display work.
// No per-frame UART, sample array, App mutation, ordinary clock or FPS claim.
// Always attempts joined stop; caller frees/restores only when stopped=true.
using FillPacket=bool(*)(void*,unsigned,Packet&);
FiniteResult runFinite(Session&,display::Sink&,unsigned frames,FillPacket,void*,kd::Clock={},kd::ServiceHook={});
}
