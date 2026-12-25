#if defined(VISIONS_ASYNC_DISPLAY_EXPERIMENT) || defined(VISIONS_ASYNC_DISPLAY_HOST_MODEL)
#include "session.h"
#include <new>

namespace visions::async_display {
namespace {
struct Call {bool& flag;explicit Call(bool& value):flag(value){flag=true;}~Call(){flag=false;}};
kernel::Palette copied(const Palette& palette){kernel::Palette out;for(unsigned i=0;i<256;++i)out.colors[i]=palette.colors[i];return out;}
bool overlap(const void* a,size_t as,const void* b,size_t bs){
  const auto x=reinterpret_cast<uintptr_t>(a),y=reinterpret_cast<uintptr_t>(b);
  return as&&bs&&(x<=y?y-x<as:x-y<bs);
}
}
bool Session::begin(const Start& s,di::Hook hook){
  if(started_||in_call_||quarantined_||!s.palette||s.preset>=kPresetCount||
     (s.strip_rows!=4&&s.strip_rows!=8&&s.strip_rows!=16))return false;
  Call call(in_call_);
  kd::Config config;config.mode=kd::Mode::Strips;config.strip_rows=s.strip_rows;config.prepare_before_wait=s.prepare;
  if(!pipeline_.configure(config,s.first,s.second,s.strip_capacity_pixels))return false;
  const size_t strip_bytes=s.strip_capacity_pixels*sizeof(uint16_t);
  const uint16_t* strips[2]={s.first,s.second};
  for(const auto* strip:strips)
    if(overlap(strip,strip_bytes,s.map_front,s.map_front_bytes)||overlap(strip,strip_bytes,s.back,s.back_bytes))return false;
  const auto palette=copied(*s.palette);
  if(!engine_.beginSplit({s.map_front,s.map_front_bytes},{s.back,s.back_bytes},s.seed,s.preset,palette,
       {s.params.x,s.params.y},s.horizon,hook,di::ProducerStrategy::Batched,false))return false;
  started_=true;pending_=false;failure_=Failure::None;retired_={};front_revision_=s.control_revision;return true;
}
bool Session::prepare(const FrameContext* frames,unsigned count,const Palette& palette,uint64_t revision){
  if(!started_||pending_||in_call_||quarantined_||failure_!=Failure::None||!frames||count<1||count>4)return false;
  Call call(in_call_);kernel::FrameContext copy[4];
  for(unsigned i=0;i<count;++i){if(frames[i].compute)return false;
    copy[i].frame=frames[i].frame;copy[i].time_ms=frames[i].time_ms;copy[i].dt=frames[i].dt;
    copy[i].params={frames[i].params.x,frames[i].params.y};copy[i].horizon_row=frames[i].horizon_row;copy[i].compute=nullptr;}
  const auto colors=copied(palette);
  if(!engine_.submit(copy,count,colors))return false;
  pending_=true;pending_revision_=revision;return true;
}
bool Session::presentAndPromote(display::Sink& sink,Frame& out,kd::Clock clock,kd::ServiceHook service){
  if(!started_||!pending_||in_call_||quarantined_||failure_!=Failure::None)return false;
  Call call(in_call_);out={};const auto before=engine_.frontInfo(false);
  out.presented_sequence=before.sequence;out.presented_scene_frame=before.scene_frame;out.presented_revision=front_revision_;
  SinkBridge bridge(sink);
  out.completed=engine_.present(pipeline_,bridge,rows_,out.pipeline,clock,service);
  if(!out.completed){failure_=Failure::Present;engine_.cancel();pending_=false;return false;}
  // engine.present returned after final real Sink wait; only now may front move.
  if(!engine_.waitReady()){failure_=Failure::Wait;pending_=false;return false;}
  if(!engine_.promote()){failure_=Failure::Promote;pending_=false;return false;}
  pending_=false;front_revision_=pending_revision_;const auto next=engine_.frontInfo(false);
  out.promoted=true;out.prepared_sequence=next.sequence;out.prepared_scene_frame=next.scene_frame;out.prepared_revision=front_revision_;return true;
}
bool Session::stop(){
  if(in_call_||quarantined_)return false;
  if(!started_)return true;
  Call call(in_call_);
  if(!engine_.stop()){quarantined_=true;failure_=Failure::Stop;return false;}
  retired_=engine_.stats();
  // Explicitly release Engine's retained Impl before caller can free back or
  // rebuild App in map/front. RTOS-owned stack/TCB may reclaim later at idle.
  engine_.~Engine();new(&engine_)di::Engine();started_=false;pending_=false;return true;
}
} // namespace visions::async_display

#endif
