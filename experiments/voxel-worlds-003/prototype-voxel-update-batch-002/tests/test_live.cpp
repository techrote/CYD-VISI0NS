// Candidate actual main/board/pipeline/parser; external boundaries are doubles.
#include "../candidate/src/platform/esp32/main.cpp"
#include "model.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL live line %d: %s\n",__LINE__,#x);std::abort();}}while(0)
namespace visions { namespace population {
extern uint64_t gBatchProjectionCallsL,gBatchProjectionCallsM,gBatchProjectionCallsN;
}}
using Lines=std::vector<std::string>;
unsigned next_id=100,fixed_cases=0,trace_cases=0,interactive_loops=0;
uint64_t fixed_reference_projects=0,fixed_actual_projects=0;
Lines transcript;
uint64_t projects(){using namespace population;return gBatchProjectionCallsL+gBatchProjectionCallsM+gBatchProjectionCallsN;}
void drain(){for(unsigned i=0;!telemetry.empty()&&i<16384;++i)telemetry.service();CHECK(telemetry.empty());}
Lines take(){
  drain();const auto text=Serial.take();Lines lines;size_t pos=0;
  while(pos<text.size()){const auto end=text.find('\n',pos);CHECK(end!=std::string::npos);
    auto line=text.substr(pos,end-pos);CHECK(!line.empty()&&line.front()=='{'&&line.back()=='}');
    lines.push_back(line);transcript.push_back(line);pos=end+1;}
  return lines;
}
bool type(const std::string& row,const char* kind){return row.find(std::string("\"type\":\"")+kind+'"')!=std::string::npos;}
unsigned count(const Lines& rows,const char* kind){unsigned n=0;for(const auto& row:rows)n+=type(row,kind);return n;}
const std::string& one(const Lines& rows,const char* kind){CHECK(count(rows,kind)==1);for(const auto& row:rows)if(type(row,kind))return row;std::abort();}
std::string field(const std::string& row,const char* key){
  auto pos=row.find(std::string("\"")+key+"\":");CHECK(pos!=std::string::npos);pos+=std::strlen(key)+3;
  if(row[pos]=='"'){const auto end=row.find('"',++pos);CHECK(end!=std::string::npos);return row.substr(pos,end-pos);}
  const auto end=row.find_first_of(",}",pos);CHECK(end!=std::string::npos);return row.substr(pos,end-pos);
}
void send(const std::string& text){Serial.inject("@"+std::to_string(++next_id)+" "+text+"\n");while(Serial.available())serialInput();}
Lines issue(const std::string& text){send(text);return take();}
void configure(const std::string& text){const auto rows=issue(text);CHECK(count(rows,"error")==0&&count(rows,"busy")==0&&count(rows,"status")==1);}
void tick(uint64_t dt=16667){firmware_model::advance(dt);loop();}
uint64_t imageHash(const App& value){
  uint64_t hash=14695981039346656037ull;std::array<uint16_t,kWidth> row{};
  for(int y=0;y<kHeight;++y){value.scene()->renderSpan(0,y,kWidth,row.data(),value.renderContext());hash=hashBytes(row.data(),sizeof(row),hash);}
  return hash;
}
void equal(const App& expected){CHECK(app->frame()==expected.frame());CHECK(app->scene()->stateHash()==expected.scene()->stateHash());
  CHECK(imageHash(expected)==hashBytes(lcd.image.data(),lcd.image.size()*sizeof(uint16_t)));CHECK(!lcd.active&&!lcd.pending);}
void finish(){unsigned turns=0;while(bench!=BenchState::Idle){tick();CHECK(++turns<4000);}}
void resetReference(App& expected){
  CHECK(expected.setHorizonRow(app->horizonRow()));CHECK(expected.select(app->index(),app->preset(),app->seed(),app->model()));
  const auto p=app->parameters();expected.setParameters(p.x,p.y);expected.setPalette(app->paletteIndex());expected.setHud(false);
}
void checkParsing(){
  CHECK(!batch_updates&&bench_steps==1);const auto before=app->generation();
  for(const char* bad:{"batch","batch 2","batch -1","batch 1 extra","benchsteps 0","benchsteps 5","benchsteps -1","trace 0","trace 129","trace -1","trace 1 extra"})CHECK(count(issue(bad),"error")==1);
  CHECK(app->generation()==before&&!batch_updates&&bench_steps==1);
  configure("batch 1");configure("benchsteps 4");const auto row=one(issue("status"),"status");
  CHECK(field(row,"batch_updates")=="true"&&field(row,"bench_steps")=="4");configure("batch 0");configure("benchsteps 1");
}
void fixed(){
  const char* ids[]={"stormglass-v2l","stormglass-v2m","stormglass-v2n-interleaved","gate"};
  for(const char* id:ids)for(unsigned preset=0;preset<3;++preset)for(bool compute:{false,true})for(bool batch_mode:{false,true})for(unsigned n=1;n<=4;++n){
    configure(std::string("scene ")+id);configure("preset "+std::to_string(preset));configure("compute "+std::to_string(compute));
    configure("batch "+std::to_string(batch_mode));configure("benchsteps "+std::to_string(n));configure("pause 1");
    const auto rows=issue("bench 4");const auto& begin=one(rows,"bench_begin");
    CHECK(field(begin,"simulation")== (n==1?"one-fixed-step-per-present":"fixed-steps-per-present"));
    CHECK(field(begin,"bench_steps")==std::to_string(n)&&field(begin,"steps_per_present")==std::to_string(n));
    CHECK(field(begin,"batch_updates")== (batch_mode?"true":"false"));
    std::vector<uint8_t> memory(kSceneArenaCapacity);App expected(memory.data(),memory.size());resetReference(expected);
    const auto p0=projects();for(unsigned i=0;i<34;++i){tick(90000);CHECK(app->frame()==(i+1)*n);}
    const auto counted=projects()-p0;CHECK(bench==BenchState::Dump&&bench_count==4);
    const bool voxel=std::strcmp(id,"gate")!=0;CHECK(counted==(voxel?34u*(batch_mode?1u:n):0u));
    fixed_actual_projects+=counted;fixed_reference_projects+=voxel?34u*n:0u;
    for(unsigned i=0;i<34*n;++i)expected.step();equal(expected);for(unsigned i=0;i<4;++i)CHECK(samples[i].steps==n);
    finish();CHECK(app->paused());const auto ended=take();const auto& end=one(ended,"bench_end");
    CHECK(field(end,"app_step_end")==std::to_string(34*n)&&field(end,"bench_steps")==std::to_string(n));
    CHECK(field(end,"batch_updates")== (batch_mode?"true":"false"));CHECK(count(ended,"sample")==4&&count(ended,"status")==1);
    CHECK(std::stoull(field(end,"frame_hash"),nullptr,16)==imageHash(expected));++fixed_cases;
  }
}
void trace(){
  const char* ids[]={"stormglass-v2l","stormglass-v2m","stormglass-v2n-interleaved","gate"};
  const uint64_t durations[]={0,16666,16667,33334,50001,66668,100000,150000};
  for(const char* id:ids)for(bool batch_mode:{false,true})for(unsigned cap:{0u,30u}){
    configure(std::string("scene ")+id);configure("preset 2");configure("compute 0");configure("batch "+std::to_string(batch_mode));
    configure("benchsteps 4");configure("cap "+std::to_string(cap));configure("pause 1");
    const auto rows=issue("trace 16");const auto& begin=one(rows,"trace_begin");
    CHECK(field(begin,"simulation")=="interactive-accumulator"&&field(begin,"app_step_begin")=="0"&&field(begin,"accumulator_us_begin")=="0");
    std::vector<uint8_t> memory(kSceneArenaCapacity);App expected(memory.data(),memory.size());resetReference(expected);
    uint64_t previous=previous_loop_us,accum=0,last=last_present_us,clamped=clamped_simulation_us;uint32_t dropped=dropped_steps;
    unsigned turns=0,presents=0;size_t quiet_writes=0;
    while(bench==BenchState::Warmup||bench==BenchState::Collect){
      const uint64_t dt=durations[turns%8],now=uint64_t(esp_timer_get_time())+dt,elapsed=now-previous;previous=now;
      accum+=std::min<uint64_t>(elapsed,100000);if(elapsed>100000)clamped+=elapsed-100000;
      const bool present=!cap||now-last>=1000000u/cap;unsigned due=0;
      if(present){while(accum>=16667&&due<4){accum-=16667;++due;}if(accum>=16667){dropped+=uint32_t(accum/16667);accum%=16667;}
        for(unsigned i=0;i<due;++i)expected.step();last=now;++presents;}
      const bool was_collect=bench==BenchState::Collect;if(was_collect)quiet_writes=Serial.writes;
      tick(dt);CHECK(accumulator_us==accum&&dropped_steps==dropped&&clamped_simulation_us==clamped);
      CHECK(previous_loop_us==previous&&app->frame()==expected.frame());if(present)equal(expected);
      if(was_collect)CHECK(Serial.writes==quiet_writes);
      CHECK(++turns<500);++interactive_loops;
    }
    CHECK(bench==BenchState::Dump&&presents==46&&bench_count==16);
    unsigned measured_steps=0;for(unsigned i=0;i<16;++i){CHECK(samples[i].steps<=4);measured_steps+=samples[i].steps;}
    CHECK(app->frame()==trace_app_step_collect_begin+measured_steps);equal(expected);
    finish();CHECK(app->paused());const auto ended=take();const auto& end=one(ended,"trace_end");
    CHECK(count(ended,"sample")==16&&count(ended,"bench_end")==0);
    CHECK(std::stoul(field(end,"app_step_end"))==expected.frame());CHECK(field(end,"simulation")=="interactive-accumulator");
    CHECK(std::stoull(field(end,"frame_hash"),nullptr,16)==imageHash(expected));CHECK(field(end,"external_commands")=="0");++trace_cases;
  }
  configure("cap 0");
}
void busyAndStop(){
  for(bool trace_mode:{false,true})for(unsigned phase=0;phase<4;++phase){
    configure("scene stormglass-v2l");configure("batch 1");configure("benchsteps 3");configure("pause 1");
    issue(trace_mode?"trace 3":"bench 3");
    if(phase>0)while(bench==BenchState::Warmup)tick(50001);
    if(phase>1)while(bench==BenchState::Collect)tick(50001);
    if(phase>2){while(bench==BenchState::Dump)dumpBench();CHECK(bench==BenchState::Finish);}
    const auto generation=app->generation();const auto before=bench_external_commands;
    for(const char* denied:{"batch 0","benchsteps 1","trace 1","bench 1","prepare 1","scene gate"})send(denied);
    CHECK(batch_updates&&bench_steps==3&&app->generation()==generation&&bench_external_commands==before+6);
    if(trace_mode&&bench==BenchState::Collect){const auto writes=Serial.writes;service(nullptr);loop();CHECK(Serial.writes==writes);}
    send("stop");CHECK(bench==BenchState::Idle&&app->paused());const auto rows=take();CHECK(count(rows,"busy")==6&&count(rows,"stopped")==1);
  }
}
void backpressure(){
  for(bool trace_mode:{false,true}){
    configure("scene gate");configure("pause 1");configure("batch 0");configure("benchsteps 1");
    issue(trace_mode?"trace 128":"bench 128");while(bench==BenchState::Warmup)tick(16667);
    Serial.write_limit=0;while(bench==BenchState::Collect)tick(16667);const auto frame=app->frame(),drops=telemetry.dropped();
    for(unsigned i=0;i<40;++i)tick();CHECK(bench!=BenchState::Idle&&telemetry.dropped()==drops&&app->frame()==frame);
    Serial.write_limit=17;finish();const auto rows=take();Serial.write_limit=128;
    CHECK(count(rows,"sample")==128&&count(rows,trace_mode?"trace_end":"bench_end")==1&&app->paused());
    CHECK(telemetry.dropped()==drops&&app->frame()==frame);
  }
}
int main(){
  CHECK(std::setvbuf(stdout,nullptr,_IONBF,0)==0);setup();CHECK(ready&&app);CHECK(std::strlen(kBuildIdentity)>85);take();checkParsing();
  configure("cap 0");configure("hud 0");configure("palette 2");configure("parallel 0");configure("pipeline 16");
  fixed();trace();busyAndStop();backpressure();
  CHECK(telemetry.dropped()==0&&sizeof(samples)==128*sizeof(Sample));
  std::printf("PASS actual live main: fixed_cases=%u trace_cases=%u ordinary_loops=%u fixed_projection_calls=%llu reference=%llu; default/parser/N1..4/compute/pause/busy/stop/silent-trace/128-buffer-backpressure PASS; hardware NOT-RUN\n",fixed_cases,trace_cases,interactive_loops,(unsigned long long)fixed_actual_projects,(unsigned long long)fixed_reference_projects);
  parallel_rows.end();delete app;app=nullptr;firmware_model::release(arena_memory);for(auto* p:strips)firmware_model::release(p);
  CHECK(firmware_model::state().allocations.empty()&&mock::live_tasks==0&&mock::live_semaphores==0);
}
