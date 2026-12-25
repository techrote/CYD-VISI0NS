#include "finite.h"
namespace visions::async_display {
FiniteResult runFinite(Session& session,display::Sink& sink,unsigned count,FillPacket fill,void* context,kd::Clock clock,kd::ServiceHook service){
  FiniteResult result;bool okay=session.active()&&count>=1&&count<=128&&fill;
  if(!okay)result.finite_failure=FiniteFailure::InvalidPlan;
  if(okay)for(unsigned i=0;i<count;++i){Packet packet;Frame frame;
    if(!fill(context,i,packet)){result.finite_failure=FiniteFailure::Fill;okay=false;break;}
    if(!session.prepare(packet.frames,packet.count,packet.palette,packet.revision)){result.finite_failure=FiniteFailure::Submit;okay=false;break;}
    const bool advanced=session.presentAndPromote(sink,frame,clock,service);
    if(frame.completed){++result.displayed_frames;result.last_displayed_scene_frame=frame.presented_scene_frame;result.last_displayed_sequence=frame.presented_sequence;result.last_displayed_revision=frame.presented_revision;}
    if(!advanced){result.finite_failure=FiniteFailure::PresentOrAdvance;okay=false;break;}
  }
  const auto front=session.frontInfo();result.final_prepared_sequence=front.sequence;result.final_prepared_scene_frame=front.scene_frame;
  result.stopped=session.stop();result.failure=session.failure();result.actor=session.stats();
  if(!result.stopped)result.finite_failure=FiniteFailure::Stop;
  result.completed=okay&&result.stopped&&result.displayed_frames==count;return result;
}
}
