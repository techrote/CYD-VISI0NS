#pragma once
#include "visions/display/pipeline.h"
#include "double_index.h"
#include <cstdint>

namespace visions::async_display {
namespace kernel=async_display_kernel;
namespace di=kernel::double_index;
namespace kd=kernel::display;

// Pure fieldwise boundary. No pixel copying, swapping, borrowing or waits added.
class SinkBridge final:public kd::Sink {
 public:
  explicit SinkBridge(display::Sink& target):target_(target){}
  bool beginFrame()override{return target_.beginFrame();}
  bool prepare(kd::Rect r,uint16_t* p)override{return target_.prepare({r.x,r.y,r.width,r.height},p);}
  bool submit(kd::Rect r,uint16_t* p)override{return target_.submit({r.x,r.y,r.width,r.height},p);}
  bool wait()override{return target_.wait();}
  void endFrame()override{target_.endFrame();}
 private:display::Sink& target_;
};

struct Start {
  void* map_front=nullptr;size_t map_front_bytes=0;
  void* back=nullptr;size_t back_bytes=0;
  uint16_t* first=nullptr;uint16_t* second=nullptr;size_t strip_capacity_pixels=0;
  uint32_t seed=0;unsigned preset=0;unsigned strip_rows=16;bool prepare=true;
  const Palette* palette=nullptr;Parameters params{};int16_t horizon=-1;
  uint64_t control_revision=0;
};
struct Frame {
  bool completed=false,promoted=false;
  uint64_t presented_sequence=0,prepared_sequence=0;
  uint64_t presented_revision=0,prepared_revision=0;
  uint32_t presented_scene_frame=0,prepared_scene_frame=0;
  kd::FrameStats pipeline{};
};
enum class Failure:uint8_t {None,Present,Wait,Promote,Stop};

// One core1 owner/caller; producer uses Engine002's core0 backend on target.
// Not concurrently callable. Service callbacks may inspect metadata but lifecycle
// and next-job mutation reject while presentation is active. Caller retains every
// external span/sink until stop succeeds. Quarantine is deliberately nonrecovering.
class Session {
 public:
  bool begin(const Start&,di::Hook test_only_hook={});
  bool prepare(const FrameContext*,unsigned,const Palette&,uint64_t control_revision);
  bool presentAndPromote(display::Sink&,Frame&,kd::Clock={},kd::ServiceHook={});
  bool stop();
  bool active()const{return started_;}
  bool pending()const{return pending_;}
  bool quarantined()const{return quarantined_;}
  Failure failure()const{return failure_;}
  di::Stats stats()const{return started_?engine_.stats():retired_;}
  // No eager state/image audit in normal presentation or producer work.
  di::FrontInfo frontInfo()const{return started_?engine_.frontInfo(false):di::FrontInfo{};}
 private:
  di::Engine engine_;kd::Pipeline pipeline_;kd::SerialRows rows_;
  di::Stats retired_{};
  bool started_=false,pending_=false,in_call_=false,quarantined_=false;
  Failure failure_=Failure::None;
  uint64_t front_revision_=0,pending_revision_=0;
#if !defined(ARDUINO)
  friend struct TestProbe;
#endif
};
} // namespace visions::async_display
