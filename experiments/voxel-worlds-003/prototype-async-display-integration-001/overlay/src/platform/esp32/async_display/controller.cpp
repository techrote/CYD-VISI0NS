#if defined(VISIONS_ASYNC_DISPLAY_EXPERIMENT) || defined(VISIONS_ASYNC_DISPLAY_HOST_MODEL)
#include "controller.h"
#include <cstring>
namespace visions::async_display {
const char* stageName(Stage s){static const char* names[]={"before-release","released","back-allocated","engine-started","demo-complete","engine-stopped","back-freed","idle-grace","restored"};return names[unsigned(s)];}
bool restore(App& app,const Saved& s,ComputeExecutor* compute){
 if(!app.select(s.index,s.preset,s.seed,s.model))return false;app.setParameters(s.params.x,s.params.y);app.setPalette(s.palette);
 if(!app.setHorizonRow(s.horizon))return false;app.scene()->setHorizonRow(s.horizon,app.parameters());
 app.setComputeExecutor(compute);app.setPaused(s.paused);app.setHud(s.hud);app.cancelInput();return app.healthy()&&app.frame()==0&&std::strcmp(app.scene()->info().id,s.scene)==0;
}
namespace {
class TimedSink final:public display::Sink {
 public:TimedSink(display::Sink& sink,kd::Clock clock):sink_(sink),clock_(clock){}
 bool beginFrame()override{waited=false;return sink_.beginFrame();}
 bool prepare(display::Rect r,uint16_t* p)override{return sink_.prepare(r,p);}
 bool submit(display::Rect r,uint16_t* p)override{return sink_.submit(r,p);}
 bool wait()override{const bool okay=sink_.wait();last_wait=clock_.now();waited=true;return okay;}
 void endFrame()override{sink_.endFrame();}
 uint64_t last_wait=0;bool waited=false;
 private:display::Sink& sink_;kd::Clock clock_;
};
}
Result run(App& app,void* primary,size_t capacity,ComputeExecutor* compute,Session& session,display::Sink& sink,uint16_t* first,uint16_t* second,size_t strip_pixels,const Request& request,const Hooks& h,kd::Clock clock){
 Result r;
 if(!app.healthy()||!primary||capacity<kPrimaryBytes||session.active()||session.quarantined()||request.presents<1||request.presents>128||(request.steps!=1&&request.steps!=4)||!h.drain||!h.allocate_back||!h.free_back||!h.invalidate||!h.sample||!clock.function){r.outcome="admission-precondition";return r;}
 const char* id=app.scene()->info().id;if(!id||std::strlen(id)>=sizeof(r.saved.scene)){r.outcome="scene-id-too-long";return r;}
 auto& s=r.saved;std::memcpy(s.scene,id,std::strlen(id)+1);s.index=app.index();s.preset=app.preset();s.seed=app.seed();s.prior_step=app.frame();s.model=app.model();s.palette=app.paletteIndex();s.params=app.parameters();s.horizon=int16_t(app.horizonRow());s.paused=app.paused();s.hud=app.hud();
 // Preserve palette bytes before releasing Scene. App is not queried in-loop.
 const Palette colors=app.palette();
 auto observe=[&](Stage phase){if(h.observe&&!h.observe(h.context,phase))r.observations_ok=false;};
 observe(Stage::BeforeRelease);if(!r.observations_ok||!h.drain(h.context)){r.outcome="initial-drain";return r;}
 app.setPaused(true);app.cancelInput();app.setComputeExecutor(nullptr);app.release();r.released=true;r.arena_quarantined=true;observe(Stage::Released);
 void* back=nullptr;
 if(!r.observations_ok)r.outcome="resource-record";
 else if(!(back=h.allocate_back(h.context,kBackBytes)))r.outcome="back-allocation";
 else {
  r.back_allocated=true;observe(Stage::BackAllocated);
  Start start;start.map_front=primary;start.map_front_bytes=kPrimaryBytes;start.back=back;start.back_bytes=kBackBytes;start.first=first;start.second=second;start.strip_capacity_pixels=strip_pixels;start.seed=r.private_seed;start.preset=s.preset;start.palette=&colors;start.params=s.params;start.horizon=s.horizon;start.strip_rows=16;start.prepare=true;
  if(!r.observations_ok)r.outcome="resource-record";
  else if(!session.begin(start))r.outcome="engine-begin";
  else {
   r.started=true;observe(Stage::EngineStarted);r.outcome="completed";TimedSink timed(sink,clock);uint64_t previous_completion=0;unsigned context_index=0;
   if(!r.observations_ok)r.outcome="resource-record";
   else for(unsigned i=0;i<request.presents;++i){
    FrameContext contexts[4];for(unsigned n=0;n<request.steps;++n){contexts[n].frame=context_index+n;contexts[n].time_ms=(context_index+n)*1000u/60u;contexts[n].params=s.params;contexts[n].horizon_row=s.horizon;contexts[n].compute=nullptr;}
    Metric metric;const uint64_t began=clock.now();
    if(!session.prepare(contexts,request.steps,colors,i+1)){r.outcome="queue-rejected";break;}++r.queued;context_index+=request.steps;
    const uint64_t after_queue=clock.now();const bool advanced=session.presentAndPromote(timed,metric.frame,clock);const uint64_t completed=clock.now();
    metric.queue_us=after_queue-began;metric.owner_cycle_us=completed-began;
    const auto advance=completed-after_queue;
    if(advance<metric.frame.pipeline.present_us){r.metadata_ok=false;r.outcome="clock-order";break;}
    metric.advance_outside_present_us=advance-metric.frame.pipeline.present_us;
    if(metric.frame.completed){
     ++r.displayed;r.last_displayed_frame=metric.frame.presented_scene_frame;r.last_displayed_sequence=metric.frame.presented_sequence;r.last_displayed_revision=metric.frame.presented_revision;
     if(!timed.waited||metric.frame.presented_sequence!=i||metric.frame.presented_scene_frame!=i*request.steps||metric.frame.presented_revision!=i){r.metadata_ok=false;r.outcome="display-metadata";break;}
     metric.display_interval_us=i?timed.last_wait-previous_completion:0;previous_completion=timed.last_wait;
     if(!h.sample(h.context,i,metric)){r.outcome="sample-record";break;}++r.recorded;
    }
    if(!advanced){r.outcome="present-or-advance";break;}
    if(metric.frame.prepared_sequence!=i+1||metric.frame.prepared_scene_frame!=(i+1)*request.steps||metric.frame.prepared_revision!=i+1){r.metadata_ok=false;r.outcome="prepare-metadata";break;}
    if(h.yield_frame)h.yield_frame(h.context);
   }
   const auto front=session.frontInfo();r.final_prepared_frame=front.scene_frame;r.final_prepared_sequence=front.sequence;observe(Stage::DemoComplete);
  }
 }
 if(session.active()){
  if(!(h.stop_session?h.stop_session(h.context,session):session.stop())){r.actor=session.stats();r.job_info_valid=true;r.outcome="engine-stop-quarantine";return r;}
  r.actor=session.stats();r.job_info_valid=true;
 }
 r.stopped=true;observe(Stage::EngineStopped);if(back)h.free_back(h.context,back);observe(Stage::BackFreed);
 if(h.idle_grace)h.idle_grace(h.context);observe(Stage::IdleGrace);r.arena_quarantined=false;
 r.restored=h.restore?h.restore(h.context,app,s):restore(app,s,compute);if(r.restored)app.setComputeExecutor(compute);
 if(!r.restored){app.release();app.setPaused(true);app.setComputeExecutor(nullptr);r.outcome="scene-restore";}
 h.invalidate(h.context);observe(Stage::Restored);
 r.pass=r.restored&&r.observations_ok&&r.metadata_ok&&r.job_info_valid&&std::strcmp(r.outcome,"completed")==0&&r.displayed==request.presents&&r.recorded==request.presents&&r.queued==request.presents&&r.actor.accepted_jobs==request.presents&&r.actor.completed_jobs==request.presents&&r.actor.completed_contexts==uint64_t(request.presents)*request.steps&&r.actor.promoted_jobs==request.presents&&r.actor.sync_errors==0&&!r.actor.failed&&!r.actor.active&&!r.actor.producer_busy&&!r.actor.presenting;
 return r;
}
bool parse(std::string_view text,Request& out,bool& recognized){
 recognized=false;std::string_view words[5];unsigned count=0;size_t pos=0;
 while(pos<text.size()){while(pos<text.size()&&(text[pos]==' '||text[pos]=='\t'))++pos;if(pos==text.size())break;const auto first=pos;while(pos<text.size()&&text[pos]!=' '&&text[pos]!='\t')++pos;if(count<5)words[count]=text.substr(first,pos-first);++count;}
 const unsigned name=count&&!words[0].empty()&&words[0][0]=='@'?1:0;
 if(count<=name||words[name]!="asyncdisplay")return false;recognized=true;
 if(text.size()>159||count!=name+3)return false;for(unsigned char ch:text)if((ch<32&&ch!='\t')||ch>126)return false;
 auto decimal=[](std::string_view word,uint32_t maximum,uint32_t& value){value=0;if(word.empty())return false;for(char c:word){if(c<'0'||c>'9'||unsigned(c-'0')>maximum||value>(maximum-unsigned(c-'0'))/10)return false;value=value*10+unsigned(c-'0');}return true;};
 uint32_t id=0,presents=0,steps=0;if(name&&!decimal(words[0].substr(1),UINT32_MAX,id))return false;
 if(!decimal(words[name+1],128,presents)||!presents||!decimal(words[name+2],4,steps)||(steps!=1&&steps!=4))return false;
 out={id,unsigned(presents),unsigned(steps)};return true;
}
}
#endif
