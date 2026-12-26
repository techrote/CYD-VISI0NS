// Execute the production orchestration and board/telemetry headers unchanged.
// Only external hardware/RTOS boundaries resolve to the local narrow doubles.
#include "../../src/platform/esp32/main.cpp"
#include "model.h"
#include <vector>
#include <string>
#include <cstdio>
#include <cstdlib>

#define CHECK(condition) do {if(!(condition)){std::fprintf(stderr,"FAIL firmware model line %d: %s\n",__LINE__,#condition);std::abort();}}while(0)
namespace {
using Lines=std::vector<std::string>;
Lines transcript,passed_cases;
uint32_t next_request=100;
void tick(uint64_t us=16667){firmware_model::advance(us);loop();}
void drain(){
  for(unsigned n=0;!telemetry.empty()&&n<8192;++n)telemetry.service();
  CHECK(telemetry.empty());
}
Lines takeRecords(){
  drain();const std::string text=Serial.take();Lines result;size_t start=0;
  while(start<text.size()){
    const size_t end=text.find('\n',start);CHECK(end!=std::string::npos);
    const auto line=text.substr(start,end-start);CHECK(!line.empty()&&line.front()=='{'&&line.back()=='}');
    result.push_back(line);transcript.push_back(line);start=end+1;
  }
  return result;
}
bool isType(const std::string& line,const char* type){return line.find(std::string("\"type\":\"")+type+'"')!=std::string::npos;}
size_t countType(const Lines& lines,const char* type){size_t count=0;for(const auto& line:lines)count+=isType(line,type);return count;}
const std::string& record(const Lines& lines,const char* type){
  CHECK(countType(lines,type)==1);for(const auto& line:lines)if(isType(line,type))return line;
  std::abort();
}
std::string field(const std::string& line,const char* key){
  const std::string prefix=std::string("\"")+key+"\":";size_t at=line.find(prefix);
  if(at==std::string::npos)std::fprintf(stderr,"Missing %s in %s\n",key,line.c_str());
  CHECK(at!=std::string::npos);at+=prefix.size();
  if(line[at]=='"'){const size_t end=line.find('"',++at);CHECK(end!=std::string::npos);return line.substr(at,end-at);}
  const size_t end=line.find_first_of(",}",at);CHECK(end!=std::string::npos);return line.substr(at,end-at);
}
Lines input(const std::string& bytes){
  CHECK(Serial.available()==0);Serial.inject(bytes);
  unsigned calls=0;while(Serial.available()){serialInput();CHECK(++calls<32);}
  return takeRecords();
}
Lines issue(const std::string& text){return input("@"+std::to_string(++next_request)+" "+text+"\n");}
void configure(const std::string& text){
  const auto lines=issue(text);CHECK(countType(lines,"error")==0);
  const auto& status_record=record(lines,"status");CHECK(field(status_record,"request_id")==std::to_string(next_request));
  CHECK(field(record(lines,"touch_status"),"request_id")==std::to_string(next_request));
  CHECK(field(record(lines,"resource_status"),"request_id")==std::to_string(next_request));
}
void checkBoard(){
  CHECK(lcd.panel&&lcd.panel->bus);const auto bus=lcd.panel->bus->config();const auto panel=lcd.panel->config();
  CHECK(bus.spi_host==SPI2_HOST&&bus.freq_write==40000000&&bus.pin_sclk==14&&bus.pin_mosi==13&&bus.pin_miso==12&&bus.pin_dc==2);
  CHECK(panel.pin_cs==15&&panel.pin_rst==-1&&panel.invert&&!panel.bus_shared);
  CHECK(lcd.rotation==5&&lcd.getColorDepth()==16&&!lcd.swap_bytes);
  const std::array<int,4> pins={25,39,32,33};CHECK(firmware_model::state().touch_pins==pins);
  CHECK(firmware_model::state().touch_cs==33&&firmware_model::state().touch_rotation==0);
  passed_cases.push_back("actual board constructor and setup configuration");
}
void checkCommands(){
  CHECK(!parallel_rows.ready());mock::fail_semaphore=true;
  CHECK(countType(issue("compute 1"),"error")==1);CHECK(!compute_enabled&&!parallel_rows.ready());
  mock::fail_task=true;CHECK(countType(issue("parallel 1"),"error")==1);CHECK(!parallel&&!parallel_rows.ready());
  CHECK(mock::live_tasks==0&&mock::live_semaphores==0);
  configure("compute 1");CHECK(compute_enabled&&parallel_rows.ready());
  // Odd split, partial last chunk, and no servicing on the worker.
  unsigned visits[131]={}, calls=0;
  auto visit=[](void* p,unsigned first,unsigned end){
    for(unsigned i=first;i<end;++i)++static_cast<unsigned*>(p)[i];
  };
  parallel_rows.setComputeService({[](void* p){++*static_cast<unsigned*>(p);},&calls});
  parallel_rows.forRows(131,visit,visits);
  CHECK(calls==3);
  for(auto n:visits)CHECK(n==1);
  parallel_rows.setComputeService({});
  parallel_rows.forRows(131,visit,visits);
  CHECK(calls==3);
  for(auto n:visits)CHECK(n==2);
  configure("compute 0");CHECK(!compute_enabled&&parallel_rows.ready());
  configure("cap 0");configure("hud 0");configure("pipeline 4");configure("transport stream");
  CHECK(countType(issue("damage 1"),"error")==1);CHECK(!damage_enabled&&stream_transport);
  configure("transport window");configure("damage 1");
  CHECK(countType(issue("pipeline 1"),"error")==1);CHECK(damage_enabled&&pipeline.config().strip_rows==4);
  CHECK(countType(issue("transport stream"),"error")==1);CHECK(!stream_transport);
  configure("damage 0");configure("pipeline 1");configure("pipeline 8");
  const auto generation=app->generation();
  CHECK(countType(input(std::string(300,'x')+"\n"),"error")==1);
  CHECK(countType(input(std::string("pause ")+char(1)+"1\n"),"error")==1);
  CHECK(countType(issue("params nan 0.5"),"error")==1);
  CHECK(countType(issue("compute 2"),"error")==1);CHECK(app->generation()==generation);
  passed_cases.push_back("UART framing, correlated configuration, rejected combinations and worker admission failure");
}
struct Window {std::string state_hash,frame_hash;uint64_t transmitted=0;};
Window runWindow(unsigned count,bool backpressure=false,bool external_status=false){
  const bool paused_before=app->paused();const auto dropped_before=telemetry.dropped();
  const std::string model_before=app->modelName();
  Lines lines=issue("bench "+std::to_string(count));const uint32_t id=next_request;
  const auto& begin=record(lines,"bench_begin");CHECK(field(begin,"request_id")==std::to_string(id));
  CHECK(field(begin,"samples")==std::to_string(count)&&field(begin,"warmup")=="30");
  CHECK(field(begin,"model")==model_before);
  CHECK(field(begin,"prepare_before_wait")== (pipeline.config().prepare_before_wait?"true":"false"));
  CHECK(bench==BenchState::Warmup&&bench_warmup==30&&bench_count==0&&app->frame()==0&&!app->paused());
  const auto barriers=firmware_model::state().uart_barriers;
  for(unsigned n=0;n<30;++n){tick();CHECK(bench_count==0);CHECK(bench==(n==29?BenchState::Collect:BenchState::Warmup));}
  CHECK(app->frame()==30&&firmware_model::state().uart_barriers==barriers+1);
  if(external_status){const auto status_lines=issue("status");CHECK(field(record(status_lines,"status"),"request_id")==std::to_string(next_request));}
  if(backpressure)Serial.write_limit=0;
  for(unsigned n=0;n<count;++n){tick();CHECK(bench_count==n+1&&app->frame()==31+n);}
  CHECK(bench==BenchState::Dump&&!lcd.active&&!lcd.pending);
  const auto cpu_end=bench_cpu_end;const auto submissions=lcd.submissions;
  const uint64_t expected_frame=hashBytes(lcd.image.data(),lcd.image.size()*sizeof(uint16_t));
  if(backpressure){
    for(unsigned n=0;n<40;++n)tick();
    CHECK(bench!=BenchState::Idle&&telemetry.dropped()==dropped_before&&app->frame()==30+count);
    CHECK(bench_dump<count); // Retryable backpressure does not discard samples.
    input_tail=0;input_head=2;
    input_queue[0]={true,true,300,10,millis()};input_queue[1]={true,false,300,10,millis()+1};
    Serial.write_limit=17;
  }
  firmware_model::advance(1000000); // Explicitly outside the saved CPU window.
  unsigned turns=0;while(bench!=BenchState::Idle){tick();CHECK(++turns<3000);}
  CHECK(lcd.submissions==submissions&&app->frame()==30+count&&app->paused()==paused_before);
  CHECK(app->modelName()==model_before);
  CHECK(bench_hash_ready&&bench_frame_hash==expected_frame);
  for(unsigned core=0;core<2;++core)CHECK(bench_cpu_end.total[core]==cpu_end.total[core]&&bench_cpu_end.busy[core]==cpu_end.busy[core]);
  CHECK(input_head==input_tail&&telemetry.dropped()==dropped_before);
  const auto rest=takeRecords();lines.insert(lines.end(),rest.begin(),rest.end());Serial.write_limit=128;
  CHECK(countType(lines,"sample")==count&&countType(lines,"bench_end")==1);
  Window result;unsigned index=0;
  for(const auto& line:lines)if(isType(line,"sample")){
    CHECK(field(line,"request_id")==std::to_string(id)&&field(line,"i")==std::to_string(index++));
    CHECK(field(line,"steps")=="1");result.transmitted+=std::stoull(field(line,"transmitted_pixels"));
  }
  const auto& end=record(lines,"bench_end");CHECK(field(end,"request_id")==std::to_string(id));
  CHECK(field(end,"external_commands")==std::to_string(external_status?1:0));
  CHECK(field(end,"frame_hash_scope")=="post-window-software-raster");
  CHECK(std::stoull(field(end,"frame_hash"),nullptr,16)==expected_frame);
  result.state_hash=field(end,"state_hash");result.frame_hash=field(end,"frame_hash");
  CHECK(field(record(lines,"status"),"request_id")==std::to_string(id));
  return result;
}

void checkFrameStatus(){
  configure("transport window");configure("damage 0");configure("pipeline 16");
  const auto id=++next_request;
  Serial.inject("@"+std::to_string(id)+" status\n");
  FrameStatus reply;
  serialInput(&reply);
  CHECK(reply.pending && telemetry.empty());
  const auto saved=last_stats;
  last_stats.transmitted_pixels=kWidth*(kHeight-16);
  service(&reply);CHECK(reply.pending && telemetry.empty());
  last_stats.transmitted_pixels=kWidth*kHeight;
  service(&reply);service(&reply);
  CHECK(!reply.pending && draining_status);
  const auto lines=takeRecords();
  for(const auto* tag:{"status","touch_status","resource_status"})
    CHECK(field(record(lines,tag),"request_id")==std::to_string(id));
  last_stats=saved;
  // A capped iteration never calls the display service.
  const auto next=++next_request;
  Serial.inject("@"+std::to_string(next)+" status\n");
  {FrameStatus capped;serialInput(&capped);CHECK(capped.pending);}
  CHECK(field(record(takeRecords(),"status"),"request_id")==std::to_string(next));
  for(const char* cmd:{"palette 2","params 0.5 0.5","cap 30","batch 1","pause 0","hud 0"}){
    const auto seq=++next_request;
    Serial.inject("@"+std::to_string(seq)+" "+cmd+"\n");
    serialInput(&reply);
    CHECK(reply.pending && !draining_status && telemetry.empty());
    reply.flush();
    CHECK(draining_status);
    CHECK(field(record(takeRecords(),"status"),"request_id")==std::to_string(seq));
  }
  // Earlier replies stay ordered, including mixed command bursts.
  const auto first=++next_request,second=++next_request;
  Serial.inject("@"+std::to_string(first)+" status\n@"+std::to_string(second)+" help\n");
  serialInput(&reply);CHECK(!reply.pending && !draining_status);
  const auto burst=takeRecords();
  CHECK(field(burst.front(),"request_id")==std::to_string(first));
  CHECK(field(burst.back(),"request_id")==std::to_string(second));
  configure("pipeline 8");
}

void checkPrepareControls(){
  CHECK(!pipeline.config().prepare_before_wait); // Live A/B defaults off.
  for(int i=0;i<3;++i){
    const auto lines=issue("status");
    const auto& snapshot=record(lines,"status");
    CHECK(field(snapshot,"request_id")==std::to_string(next_request));
    CHECK(field(snapshot,"flash_hz")=="40000000");
    CHECK(field(snapshot,"flash_bytes")=="4194304");
    CHECK(ESP.speed_reads==1 && ESP.size_reads==1);
  }
  CHECK(field(record(issue("status"),"status"),"prepare_before_wait")=="false");
  const auto generation=app->generation();
  for(const char* bad:{"prepare","prepare 2","prepare -1","prepare 1 extra"}) {
    CHECK(countType(issue(bad),"error")==1);CHECK(!pipeline.config().prepare_before_wait);
  }
  CHECK(app->generation()==generation);
  configure("prepare 1");CHECK(pipeline.config().prepare_before_wait);
  CHECK(field(record(issue("status"),"status"),"prepare_before_wait")=="true");
  for(const char* control:{"pipeline 4","pipeline 16","damage 1","damage 0","transport stream","transport window","pipeline 8"}) {
    configure(control);CHECK(pipeline.config().prepare_before_wait);
  }
  configure("scene gate");configure("preset 0");configure("palette 2");
  configure("params 0.5 0.5");configure("hud 0");configure("cap 0");configure("pause 0");
  configure("prepare 0");const Window legacy=runWindow(4);
  configure("prepare 1");const Window prepared=runWindow(4);
  CHECK(legacy.state_hash==prepared.state_hash&&legacy.frame_hash==prepared.frame_hash);
  CHECK(legacy.transmitted==prepared.transmitted&&prepared.transmitted==4u*320u*240u);
  for(unsigned phase=0;phase<3;++phase) {
    const auto begins=issue("bench 3");CHECK(field(record(begins,"bench_begin"),"prepare_before_wait")=="true");
    const unsigned turns=phase==0?5u:phase==1?31u:33u;
    for(unsigned n=0;n<turns;++n)tick();
    CHECK(bench==(phase==0?BenchState::Warmup:phase==1?BenchState::Collect:BenchState::Dump));
    const auto before=bench_external_commands;
    const auto denied=issue("prepare 0");
    CHECK(countType(denied,"busy")==1&&field(record(denied,"busy"),"request_id")==std::to_string(next_request));
    CHECK(pipeline.config().prepare_before_wait&&bench_external_commands==before+1);
    CHECK(countType(issue("stop"),"stopped")==1);CHECK(bench==BenchState::Idle&&pipeline.config().prepare_before_wait);
  }
  configure("prepare 0");CHECK(!pipeline.config().prepare_before_wait);
  passed_cases.push_back("live prepare parser/status, persistent pipeline mode, exact same-image A/B and warmup/collect/dump command isolation");
}

void checkBenchmarks(){
  configure("scene morphogen");configure("preset 1");configure("params 0.5 0.5");configure("palette 2");
  configure("pause 0");configure("parallel 0");configure("compute 0");
  const Window baseline=runWindow(12);CHECK(baseline.transmitted==12u*320u*240u);
  configure("parallel 1");configure("compute 1");configure("pipeline 4");configure("transport stream");
  const Window stream=runWindow(12,true);
  CHECK(stream.state_hash==baseline.state_hash&&stream.frame_hash==baseline.frame_hash);
  configure("transport window");configure("pipeline 16");configure("compute 0");
  const Window wide=runWindow(12);CHECK(wide.state_hash==baseline.state_hash&&wide.frame_hash==baseline.frame_hash);
  configure("parallel 0");configure("pipeline 1");configure("compute 1");
  const Window scanline=runWindow(12);CHECK(scanline.state_hash==baseline.state_hash&&scanline.frame_hash==baseline.frame_hash);
  configure("pipeline 8");configure("compute 0");configure("scene kaleido");configure("params 0.35 0.1");
  const Window full=runWindow(7);configure("damage 1");const Window sparse=runWindow(7);
  CHECK(full.state_hash==sparse.state_hash&&full.frame_hash==sparse.frame_hash);
  CHECK(sparse.transmitted<full.transmitted);
  configure("pause 1");tick();const auto frame=app->frame();tick();
  CHECK(app->frame()==frame&&last_stats.transmitted_pixels==0);
  configure("damage 0");configure("pause 0");runWindow(3,false,true);
  passed_cases.push_back("actual warmup/collection/dump, matched compute/render/transport images, sparse damage, post-window hash and UART backpressure");
}
void checkStopsAndGestures(){
  configure("pause 1");CHECK(countType(issue("stop"),"stopped")==1);CHECK(app->paused());
  for(unsigned phase=0;phase<3;++phase){
    issue("bench 3");
    const unsigned turns=phase==0?5u:phase==1?31u:33u;
    for(unsigned n=0;n<turns;++n)tick();
    CHECK(bench==(phase==0?BenchState::Warmup:phase==1?BenchState::Collect:BenchState::Dump));
    const auto index=app->index();CHECK(countType(issue("scene gate"),"busy")==1);CHECK(app->index()==index);
    CHECK(countType(issue("stop"),"stopped")==1);CHECK(bench==BenchState::Idle&&app->paused()&&accumulator_us==0);
    const auto frame=app->frame();tick();CHECK(app->frame()==frame);CHECK(countType(takeRecords(),"bench_end")==0);
  }
  configure("hud 1");configure("scene gate");
  const auto old_index=app->index();const auto old_generation=app->generation();
  input_tail=0;input_head=4;
  for(unsigned n=0;n<4;++n)input_queue[n]={true,(n&1u)==0,300,10,millis()+n};
  tick();CHECK(app->index()==(old_index+1)%sceneCount()&&app->generation()==old_generation+1);
  CHECK(input_head==input_tail); // A touch transition flushes the remaining gesture.
  input_tail=0;input_head=2;
  input_queue[0]={true,true,300,10,millis()};input_queue[1]={true,false,300,10,millis()+1};
  configure("scene gate");CHECK(input_head==input_tail);tick();CHECK(app->index()==static_cast<size_t>(findScene("gate")));
  firmware_model::touchPixel(300,10,true);configure("scene gate");
  for(unsigned n=0;n<3;++n)tick();
  CHECK(app->index()==static_cast<size_t>(findScene("gate")));
  firmware_model::touchPixel(300,10,false);tick();CHECK(!touch_needs_release);
  firmware_model::touchPixel(300,10,true);tick();firmware_model::touchPixel(300,10,false);tick();
  CHECK(app->index()==(static_cast<size_t>(findScene("gate"))+1)%sceneCount());
  cancelGestures();firmware_model::touchPixel(150,100,false);firmware_model::advance(9000);pollTouch();
  firmware_model::touchPixel(150,100,true);firmware_model::advance(9000);pollTouch();
  CHECK(last_input.down);const auto head=input_head;
  firmware_model::state().touch_x=-1;firmware_model::advance(9000);pollTouch();CHECK(input_head==head&&last_input.down);
  firmware_model::state().touch_down=false;firmware_model::advance(9000);pollTouch();CHECK(input_head!=head&&!last_input.down);
  cancelGestures();
  passed_cases.push_back("warmup/collect/dump stop, queued gesture cancellation, held-contact rearm and invalid acquisition");
}
void checkKernelRestoration(){
  CHECK(app->paused());
  const auto before=issue("status");const std::string saved=record(before,"status");
  const auto lines=issue("kernels 3");const auto& end=record(lines,"kernels_end");
  CHECK(field(end,"pass")=="true"&&field(end,"numerical_pass")=="true"&&field(end,"uart_completion_pass")=="true");
  CHECK(countType(lines,"kernel_result")==std::stoul(field(end,"cases")));
  CHECK(countType(lines,"kernel_sample")==3*countType(lines,"kernel_result"));
  CHECK(countType(lines,"kernel_check")==std::stoul(field(end,"checks")));
  CHECK(field(record(lines,"kernels_restore"),"pass")=="true");
  const auto& restored=record(lines,"status");
  for(const char* name:{"scene","model","preset","palette","seed","x","y","paused","hud","compute"})CHECK(field(saved,name)==field(restored,name));
  CHECK(app->frame()==0&&app->healthy()&&compute_enabled&&parallel_rows.ready());
  tick();CHECK(app->frame()==0&&!lcd.pending&&!lcd.active);
}
void checkModelsAndKernels(){
  configure("scene fluid");configure("hud 0");configure("pause 0");
  const auto fluid_generation=app->generation();
  CHECK(countType(issue("model float"),"error")==1);
  CHECK(countType(issue("model q15"),"error")==1);
  CHECK(app->generation()==fluid_generation&&std::string(app->modelName())=="maccormack");
  configure("model maccormack");const auto corrected=runWindow(3);
  configure("model default");const auto default_fluid=runWindow(3);
  CHECK(corrected.state_hash==default_fluid.state_hash&&corrected.frame_hash==default_fluid.frame_hash);
  configure("compute 1");const auto corrected_shared=runWindow(3);
  CHECK(corrected.state_hash==corrected_shared.state_hash&&corrected.frame_hash==corrected_shared.frame_hash);
  configure("compute 0");
  configure("model first-order");const auto first_order=runWindow(3);
  CHECK(corrected.state_hash!=first_order.state_hash&&corrected.frame_hash!=first_order.frame_hash);
  configure("compute 1");const auto first_shared=runWindow(3);
  CHECK(first_order.state_hash==first_shared.state_hash&&first_order.frame_hash==first_shared.frame_hash);
  configure("preset 2");CHECK(std::string(app->modelName())=="first-order");
  configure("reset");CHECK(std::string(app->modelName())=="first-order");
  configure("params 0.7 0.3");configure("pause 1");configure("palette 4");configure("compute 1");
  checkKernelRestoration();CHECK(std::string(app->modelName())=="first-order");
  configure("scene morphogen");configure("hud 0");configure("pause 0");configure("model q15");
  const auto chemistry_generation=app->generation();
  CHECK(countType(issue("model first-order"),"error")==1);
  CHECK(countType(issue("model maccormack"),"error")==1);CHECK(app->generation()==chemistry_generation);
  const auto q15=runWindow(3);configure("model default");const auto default_model=runWindow(3);
  CHECK(q15.state_hash==default_model.state_hash&&q15.frame_hash==default_model.frame_hash);
  configure("model float");runWindow(3);CHECK(std::string(app->modelName())=="float");
  configure("preset 2");CHECK(std::string(app->modelName())=="float");
  configure("params 0.25 0.75");configure("pause 1");configure("palette 3");configure("compute 1");
  checkKernelRestoration();CHECK(std::string(app->modelName())=="float");
  firmware_model::state().uart_ok=false;
  CHECK(countType(issue("kernels 3"),"error")==1);CHECK(!ready&&app->healthy());
  CHECK(lcd.messages.find("Kernel UART completion barrier failed")!=std::string::npos);
  const auto failed_status=issue("status");
  CHECK(field(record(failed_status,"status"),"ready")=="false");
  CHECK(field(record(failed_status,"status"),"failure")=="Kernel UART completion barrier failed");
  CHECK(countType(issue("pause 0"),"error")==1&&app->paused());
  passed_cases.push_back("scene-gated Q15/FP32/MacCormack/first-order controls, kernel restoration and persistent UART-failure diagnostics");
}
void cleanup(){
  CHECK(!lcd.active&&!lcd.pending);
  parallel_rows.end();delete app;app=nullptr;
  firmware_model::release(arena_memory);arena_memory=nullptr;
  for(auto& p:strips){firmware_model::release(p);p=nullptr;}
  CHECK(firmware_model::state().allocations.empty());
  CHECK(mock::live_tasks==0&&mock::live_semaphores==0);
}
void report(const char* path,const std::string& mode){
  if(!path)return;
  FILE* file=std::fopen(path,"wb");CHECK(file);
  std::fprintf(file,"{\"status\":\"PASS\",\"physical\":\"NOT-RUN\",\"evidence\":\"actual main/board/telemetry/display source under synthetic hardware boundaries\",\"clock\":\"deterministic software counter; not performance evidence\",\"mode\":\"%s\",\"checks\":[",mode.c_str());
  for(size_t i=0;i<passed_cases.size();++i)std::fprintf(file,"%s\"%s\"",i?",":"",passed_cases[i].c_str());
  std::fputs("],\"records\":[",file);
  for(size_t i=0;i<transcript.size();++i)std::fprintf(file,"%s%s",i?",":"",transcript[i].c_str());
  std::fputs("]}\n",file);CHECK(std::fclose(file)==0);
}
}
int main(int argc,char** argv){
  CHECK(std::setvbuf(stdout,nullptr,_IONBF,0)==0);
  if(argc>3)return 64;
  const std::string mode=argc>=2?argv[1]:"normal";
  if(mode!="normal"&&mode!="lcd-fail"&&mode!="heap-fail"&&mode!="touch-fail")return 64;
  if(mode=="lcd-fail")firmware_model::state().lcd_ok=false;
  if(mode=="heap-fail")firmware_model::state().fail_heap_after=0;
  if(mode=="touch-fail")firmware_model::state().touch_ok=false;
  setup();const auto boot=takeRecords();
  CHECK(Serial.baud==115200&&Serial.tx_buffer_bytes==0);
  if(mode=="lcd-fail"||mode=="heap-fail"){
    CHECK(!ready&&app==nullptr);CHECK(countType(boot,"error")==1);
    const auto diagnostics=issue("status");CHECK(countType(diagnostics,"status")==1);
    const auto& status_record=record(diagnostics,"status");CHECK(field(status_record,"ready")=="false"&&field(status_record,"scene")=="none");
    CHECK(field(status_record,"failure")== (mode=="lcd-fail"?"LCD initialization failed":"Internal SRAM allocation failed"));
    CHECK(field(status_record,"request_id")==std::to_string(next_request));
    CHECK(countType(issue("help"),"help")==1&&countType(issue("stop"),"stopped")==1);
    for(const char* unsafe:{"scene gate","bench 3","kernels 3"})CHECK(countType(issue(unsafe),"error")==1);
    passed_cases.push_back("failed boot remains available for serial identity/status diagnostics");
  }else{
    CHECK(ready&&app&&app->healthy());CHECK(touch_ready==(mode!="touch-fail"));
    for(unsigned n=0;n<4;++n)tick(40000);
    CHECK(lcd.submissions>0&&!lcd.active&&!lcd.pending);
    if(mode=="normal"){checkBoard();checkCommands();checkFrameStatus();checkPrepareControls();checkBenchmarks();checkStopsAndGestures();checkModelsAndKernels();}
    else passed_cases.push_back("unavailable touchscreen preserves standalone rendering");
  }
  cleanup();report(argc==3?argv[2]:nullptr,mode);
  std::printf("PASS actual firmware source model: %zu groups, %zu protocol records; physical NOT-RUN\n",passed_cases.size(),transcript.size());
}
