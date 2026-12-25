#if defined(VISIONS_ASYNC_ADMISSION_EXPERIMENT) || defined(VISIONS_ASYNC_ADMISSION_HOST_MODEL)
#include "probe.h"
#include <cstring>

namespace visions::async_admission {
const char* stageName(Stage s) {
  static constexpr const char* names[]={"before-release","released","back-allocated","engine-started","job-promoted","engine-stopped","back-freed","idle-grace","restored"};
  return names[static_cast<unsigned>(s)];
}
bool restore(App& app,const Saved& s,ComputeExecutor* compute) {
  if(!app.select(s.index,s.preset,s.seed,s.model))return false;
  app.setParameters(s.params.x,s.params.y);app.setPalette(s.palette);
  if(!app.setHorizonRow(s.horizon))return false;
  // App's unchanged-row fast path and select's default parameters are insufficient.
  // Refresh projected frame0 pixels using the saved controls even in auto mode.
  app.scene()->setHorizonRow(s.horizon,app.parameters());
  app.setComputeExecutor(compute);app.setPaused(s.paused);app.setHud(s.hud);
  app.cancelInput();
  return app.healthy()&&app.frame()==0&&std::strcmp(app.scene()->info().id,s.scene)==0;
}
Result run(App& app,void* primary,size_t capacity,ComputeExecutor* compute,Driver& driver,const Hooks& h) {
  Result result;
  if(!app.healthy()||!primary||capacity<kPrimaryBytes||driver.active()||
     !h.drain_display_and_uart||!h.allocate_back||!h.free_back||!h.invalidate) {
    result.outcome="admission-precondition";return result;
  }
  const auto* id=app.scene()->info().id;
  if(!id||std::strlen(id)>=sizeof(result.saved.scene)){result.outcome="scene-id-too-long";return result;}
  auto& s=result.saved;std::memcpy(s.scene,id,std::strlen(id)+1);s.index=app.index();s.preset=app.preset();s.seed=app.seed();
  s.palette=app.paletteIndex();s.model=app.model();s.params=app.parameters();s.horizon=static_cast<int16_t>(app.horizonRow());
  s.paused=app.paused();s.hud=app.hud();s.prior_step=app.frame();
  auto observe=[&](Stage stage){if(h.observe&&!h.observe(h.context,stage))result.telemetry_ok=false;};
  observe(Stage::BeforeRelease);
  if(!result.telemetry_ok||!h.drain_display_and_uart(h.context)){result.outcome="initial-drain";return result;}
  app.setPaused(true);app.cancelInput();app.setComputeExecutor(nullptr);app.release();
  result.released=true;result.arena_owned=true;observe(Stage::Released);
  void* back=nullptr;
  if(!result.telemetry_ok)result.outcome="telemetry";
  else if(!(back=h.allocate_back(h.context,kBackBytes)))result.outcome="back-allocation";
  else {
    result.back_allocated=true;observe(Stage::BackAllocated);
    if(!result.telemetry_ok)result.outcome="telemetry";
    else if(!driver.begin(primary,back))result.outcome="engine-begin";
    else {
      result.started=true;observe(Stage::EngineStarted);
      if(!result.telemetry_ok)result.outcome="telemetry";
      else if(!driver.submit())result.outcome="engine-submit";
      else {
        result.submitted=true;
        if(!driver.wait())result.outcome="engine-wait";
        else if(!driver.promote())result.outcome="engine-promote";
        else if(!driver.drain())result.outcome="engine-drain";
        else {result.job=driver.info();result.outcome="completed";observe(Stage::JobPromoted);}
      }
    }
  }
  // Uniform cleanup, including begin failures which may have baked caller bytes.
  if(driver.active()) {
    if(!driver.stop()) {result.job=driver.info();result.job_info_valid=true;result.outcome="engine-stop-quarantine";return result;}
    result.job=driver.info();result.job_info_valid=true;
  }
  result.stopped=true;observe(Stage::EngineStopped);
  if(back){h.free_back(h.context,back);back=nullptr;}observe(Stage::BackFreed);
  if(h.idle_grace)h.idle_grace(h.context);observe(Stage::IdleGrace);
  result.arena_owned=false;
  result.restored=h.restore?h.restore(h.context,app,s):restore(app,s,compute);
  if(result.restored)app.setComputeExecutor(compute);
  if(!result.restored){app.release();app.setPaused(true);app.setComputeExecutor(nullptr);result.outcome="scene-restore";}
  h.invalidate(h.context);observe(Stage::Restored);
  result.pass=result.restored&&result.telemetry_ok&&std::strcmp(result.outcome,"completed")==0&&
    result.job.accepted==1&&result.job.completed==1&&result.job.contexts==3&&result.job.promoted==1&&
    result.job.sequence==1&&result.job.prepared_frame==3&&!result.job.failed&&!result.job.ready&&
    !result.job.producer_busy&&result.job.sync_errors==0;
  return result;
}
bool parse(std::string_view text,uint32_t& request,bool& recognized) {
  recognized=false;
  std::string_view tokens[4];unsigned count=0;size_t p=0;
  while(p<text.size()){
    while(p<text.size()&&(text[p]==' '||text[p]=='\t'))++p;if(p==text.size())break;
    size_t first=p;while(p<text.size()&&text[p]!=' '&&text[p]!='\t')++p;
    if(count<4)tokens[count]=text.substr(first,p-first);++count;
  }
  const unsigned name=count&&tokens[0].size()&&tokens[0][0]=='@'?1:0;
  if(count<=name||tokens[name]!="asyncprobe")return false;
  recognized=true;if(text.size()>159||count!=name+2||tokens[name+1]!="1")return false;
  uint32_t value=0;
  if(name){const auto id=tokens[0].substr(1);if(id.empty())return false;
    for(char c:id){if(c<'0'||c>'9'||value>(UINT32_MAX-unsigned(c-'0'))/10)return false;value=value*10+unsigned(c-'0');}}
  for(unsigned char c:text)if((c<32&&c!='\t')||c>126)return false;
  request=value;return true;
}
} // namespace

#endif
