#include "board.h"
#include "telemetry.h"
#include "profiler.h"
#include "visions/display/esp32.h"
#include "visions/kernels/benchmark.h"
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <cerrno>

using namespace visions;
namespace {
board::Display lcd;
board::Touch touch;
board::Telemetry telemetry;
display::LovyanSink sink(lcd);
display::Pipeline pipeline;
display::SerialRows serial_rows;
display::Esp32Rows parallel_rows;
display::FrameStats last_stats;
App* app=nullptr;
uint8_t* arena_memory=nullptr;
uint16_t* strips[2]={nullptr,nullptr};
constexpr unsigned kMaxRows=16,kBenchMax=128;
size_t arena_capacity=0;
bool ready=false,parallel=false,touch_ready=false,cpu_sampler=false;
unsigned cap_fps=30;
uint64_t previous_loop_us=0,accumulator_us=0,last_present_us=0,last_touch_us=0;
uint32_t dropped_steps=0,transition_us=0,input_drops=0;
uint64_t clamped_simulation_us=0;
uint32_t request_id=0;
bool touch_needs_release=false;
InputSample input_queue[24];unsigned input_head=0,input_tail=0;
InputSample last_input;
char command[160];unsigned command_size=0;bool command_overflow=false;

struct Overlay final:display::SpanCompositor {
  void compose(int x,int y,int n,uint16_t* p)const override{app->overlaySpan(x,y,n,p);}
} overlay;

struct Sample {
  uint32_t simulation,raster,compose,submit,wait,present,interval;
  uint32_t main_render,worker_render,join,service_gap,free_heap,largest_block,steps;
};
Sample samples[kBenchMax];
enum class BenchState {Idle,Warmup,Collect,Dump,Finish};
BenchState bench=BenchState::Idle;
unsigned bench_requested=0,bench_count=0,bench_warmup=0,bench_dump=0;
uint64_t bench_previous_us=0;
bool bench_previous_pause=false;
board::CpuTicks bench_cpu_begin{},bench_cpu_end{};

uint32_t heapFree(){return heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);}
uint32_t heapLargest(){return heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);}
void fail(const char* reason) {
  ready=false;lcd.fillScreen(TFT_BLACK);lcd.setTextColor(TFT_ORANGE);lcd.setCursor(8,20);lcd.setTextSize(1);
  lcd.println("CYD-VISI0NS");lcd.println(reason);lcd.println("Inspect serial status at 115200.");
  telemetry.line("{\"type\":\"error\",\"message\":\"%s\"}",reason);
}
void status() {
  char mac[20];uint8_t address[6];esp_read_mac(address,ESP_MAC_WIFI_STA);
  snprintf(mac,sizeof(mac),"%02x:%02x:%02x:%02x:%02x:%02x",address[0],address[1],address[2],address[3],address[4],address[5]);
  const auto cpu=board::cpuTicks();const auto params=app?app->parameters():Parameters{};
  telemetry.line("{\"type\":\"status\",\"schema\":1,\"request_id\":%u,\"source\":\"%s\","
    "\"board\":\"ESP32-2432S028R-ILI9341\",\"chip\":\"%s\",\"mac\":\"%s\","
    "\"cpu_mhz\":%u,\"flash_hz\":%u,\"flash_bytes\":%u,\"psram_bytes\":%u,\"lcd_hz\":%u,"
    "\"width\":320,\"height\":240,\"rotation\":5,\"scene\":\"%s\",\"preset\":%u,\"palette\":%u,"
    "\"seed\":%u,\"step\":%u,\"x\":%.5f,\"y\":%.5f,\"paused\":%s,\"hud\":%s,"
    "\"arena_capacity\":%u,\"arena_used\":%u,\"strip_bytes\":%u,\"heap_free\":%u,\"heap_min\":%u,"
    "\"largest_block\":%u,\"loop_stack_hwm_bytes\":%u,\"worker_stack_hwm_bytes\":%u,"
    "\"parallel\":%s,\"strip_rows\":%u,\"cap_fps\":%u,\"touch_ready\":%s,"
    "\"dropped_steps\":%u,\"clamped_simulation_us\":%llu,\"input_drops\":%u,\"telemetry_drops\":%u,"
    "\"transition_us\":%u,\"cpu_sampler\":%s,\"cpu_ticks\":[%u,%u,%u,%u]}",
    request_id,VISIONS_SOURCE_SHA,ESP.getChipModel(),mac,ESP.getCpuFreqMHz(),ESP.getFlashChipSpeed(),ESP.getFlashChipSize(),ESP.getPsramSize(),VISIONS_LCD_HZ,
    app&&app->scene()?app->scene()->info().id:"none",app?app->preset():0,app?app->paletteIndex():0,app?app->seed():0,app?app->frame():0,
    params.x,params.y,app&&app->paused()?"true":"false",app&&app->hud()?"true":"false",
    static_cast<unsigned>(arena_capacity),app?static_cast<unsigned>(app->arenaUsed()):0,static_cast<unsigned>(2*kWidth*kMaxRows*sizeof(uint16_t)),heapFree(),
    heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),heapLargest(),static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)),
    parallel_rows.stackHighWaterBytes(),parallel?"true":"false",pipeline.config().strip_rows,cap_fps,touch_ready?"true":"false",
    dropped_steps,static_cast<unsigned long long>(clamped_simulation_us),input_drops,telemetry.dropped(),transition_us,
    cpu_sampler?"true":"false",cpu.total[0],cpu.busy[0],cpu.total[1],cpu.busy[1]);
}
void pollTouch() {
  const uint64_t now=esp_timer_get_time();if(now-last_touch_us<8000)return;last_touch_us=now;
  const auto s=touch.sample();if(!s.valid)return;
  if(touch_needs_release){last_input=s;if(!s.down)touch_needs_release=false;return;}
  if(s.down==last_input.down && (!s.down || (s.x==last_input.x&&s.y==last_input.y)))return;
  const unsigned next=(input_head+1)%24;
  if(next==input_tail){++input_drops;return;}
  input_queue[input_head]=s;input_head=next;last_input=s;
}
void service(void*) {pollTouch();telemetry.service();}
void cancelGestures() {
  input_head=input_tail=0;touch_needs_release=true;
  if(app)app->cancelInput();
}
bool select(size_t index,unsigned preset,uint32_t seed=0) {
  const uint64_t start=esp_timer_get_time();const bool ok=app->select(index,preset,seed);
  transition_us=static_cast<uint32_t>(esp_timer_get_time()-start);pipeline.invalidate();
  accumulator_us=0;previous_loop_us=esp_timer_get_time();
  if(!ok)telemetry.line("{\"type\":\"error\",\"message\":\"%s\"}",app->error());
  return ok;
}
void startBench(unsigned count) {
  if(count<1||count>kBenchMax){telemetry.line("{\"type\":\"error\",\"message\":\"bench count must be 1..128\"}");return;}
  if(telemetry.free()<1600){telemetry.line("{\"type\":\"busy\",\"message\":\"wait for queued telemetry to drain\"}");return;}
  const auto params=app->parameters();bench_previous_pause=app->paused();
  if(!select(app->index(),app->preset(),app->seed()))return;
  app->setParameters(params.x,params.y);app->setPaused(false);
  bench_requested=count;bench_count=0;bench_warmup=30;bench_dump=0;bench_previous_us=0;
  bench=BenchState::Warmup;
  cancelGestures();
  telemetry.line("{\"type\":\"bench_begin\",\"request_id\":%u,\"scene\":\"%s\",\"preset\":%u,\"palette\":%u,\"seed\":%u,\"x\":%.6f,\"y\":%.6f,\"samples\":%u,\"warmup\":30,\"simulation\":\"one-fixed-step-per-present\",\"dt\":0.016666667,\"strip_rows\":%u,\"parallel\":%s,\"cap_fps\":%u}",
    request_id,app->scene()->info().id,app->preset(),app->paletteIndex(),app->seed(),params.x,params.y,count,pipeline.config().strip_rows,parallel?"true":"false",cap_fps);
}
void drainTelemetry() {
  while(!telemetry.empty()){telemetry.service();delay(1);}
}
void runKernels(unsigned repetitions) {
  if(repetitions<3||repetitions>101){telemetry.line("{\"type\":\"error\",\"message\":\"kernel repetitions must be 3..101\"}");return;}
  const size_t old_index=app->index();const unsigned old_preset=app->preset();const uint32_t old_seed=app->seed();
  const auto old_params=app->parameters();const bool old_pause=app->paused();
  cancelGestures();app->release();drainTelemetry();
  telemetry.line("{\"type\":\"kernels_begin\",\"request_id\":%u,\"source\":\"%s\",\"clock\":\"esp_timer_get_time_us_times_1000\",\"timer_resolution_ns\":1000,\"repetitions\":%u,\"arena_capacity\":%u}",request_id,VISIONS_SOURCE_SHA,repetitions,static_cast<unsigned>(arena_capacity));
  drainTelemetry();
  Arena workspace(arena_memory,arena_capacity);
  kernels::BenchmarkCallbacks callbacks{};
  callbacks.now_ns=[](void*)->uint64_t{return static_cast<uint64_t>(esp_timer_get_time())*1000u;};
  callbacks.check=[](void*,const char* name,bool pass,double observed,double limit){
    char value[40];if(std::isfinite(observed))snprintf(value,sizeof(value),"%.12g",observed);else strcpy(value,"null");
    telemetry.line("{\"type\":\"kernel_check\",\"name\":\"%s\",\"pass\":%s,\"observed\":%s,\"limit\":%.12g}",name,pass?"true":"false",value,limit);drainTelemetry();
  };
  callbacks.result=[](void*,const kernels::BenchmarkResult& result){
    telemetry.line("{\"type\":\"kernel_result\",\"id\":\"%s\",\"workload\":\"%s\",\"equivalence\":\"%s\",\"work_units\":%u,\"repetitions\":%u,\"median_ns\":%llu,\"p95_ns\":%llu,\"max_ns\":%llu,\"output_hash\":\"%016llx\"}",
      result.id,result.workload,result.equivalence,result.work_units,result.repetitions,static_cast<unsigned long long>(result.median_ns),static_cast<unsigned long long>(result.p95_ns),static_cast<unsigned long long>(result.maximum_ns),static_cast<unsigned long long>(result.output_hash));
    drainTelemetry();
    for(unsigned i=0;i<result.repetitions;++i){telemetry.line("{\"type\":\"kernel_sample\",\"id\":\"%s\",\"i\":%u,\"ns\":%llu}",result.id,i,static_cast<unsigned long long>(result.raw_ns[i]));drainTelemetry();}
  };
  callbacks.yield=[](void*){telemetry.service();delay(1);};
  const bool passed=kernels::runBenchmark(workspace,callbacks,repetitions);
  telemetry.line("{\"type\":\"kernels_end\",\"request_id\":%u,\"pass\":%s,\"arena_used\":%u,\"telemetry_drops\":%u}",request_id,passed?"true":"false",static_cast<unsigned>(workspace.used()),telemetry.dropped());
  select(old_index,old_preset,old_seed);app->setParameters(old_params.x,old_params.y);app->setPaused(old_pause);
  cancelGestures();status();
}
void commandLine(char* text) {
  request_id=0;
  if(text[0]=='@') {
    errno=0;char* end=nullptr;const unsigned long id=strtoul(text+1,&end,10);
    if(errno||end==text+1||*end!=' '||id>UINT32_MAX){telemetry.line("{\"type\":\"error\",\"message\":\"invalid request id\"}");return;}
    request_id=static_cast<uint32_t>(id);text=end+1;
  }
  if(!strcmp(text,"status")){status();return;}
  if(!strcmp(text,"stop")){
    if(bench!=BenchState::Idle){bench=BenchState::Idle;app->setPaused(bench_previous_pause);cancelGestures();accumulator_us=0;previous_loop_us=esp_timer_get_time();}
    telemetry.line("{\"type\":\"stopped\",\"request_id\":%u}",request_id);return;
  }
  if(bench!=BenchState::Idle){telemetry.line("{\"type\":\"busy\",\"message\":\"benchmark active; use stop\"}");return;}
  unsigned value=0;float x=0,y=0;char id[48];char extra;
  if(sscanf(text,"scene %47s %c",id,&extra)==1){const int i=findScene(id);if(i>=0)select(i,0);else telemetry.line("{\"type\":\"error\",\"message\":\"unknown scene\"}");}
  else if(sscanf(text,"preset %u %c",&value,&extra)==1&&value<kPresetCount)select(app->index(),value,app->seed());
  else if(sscanf(text,"palette %u %c",&value,&extra)==1&&value<kPaletteCount)app->setPalette(value);
  else if(sscanf(text,"params %f %f %c",&x,&y,&extra)==2&&std::isfinite(x)&&std::isfinite(y)&&x>=0&&x<=1&&y>=0&&y<=1)app->setParameters(x,y);
  else if(sscanf(text,"cap %u %c",&value,&extra)==1&&value<=60)cap_fps=value;
  else if(sscanf(text,"pipeline %u %c",&value,&extra)==1&&(value==1||value==4||value==8||value==16)) {
    display::Config config;config.mode=value==1?display::Mode::Scanline:display::Mode::Strips;config.strip_rows=value;
    if(!pipeline.configure(config,strips[0],strips[1],kWidth*kMaxRows))fail("Pipeline configuration failed");
  }
  else if(sscanf(text,"parallel %u %c",&value,&extra)==1&&value<=1) {
    if(value&&!parallel_rows.ready()&&!parallel_rows.begin())telemetry.line("{\"type\":\"error\",\"message\":\"worker allocation failed; serial retained\"}");
    else parallel=value==1;
  }
  else if(sscanf(text,"bench %u %c",&value,&extra)==1){startBench(value);return;}
  else if(sscanf(text,"kernels %u %c",&value,&extra)==1){runKernels(value);return;}
  else if(sscanf(text,"hud %u %c",&value,&extra)==1&&value<=1)app->setHud(value!=0);
  else if(sscanf(text,"pause %u %c",&value,&extra)==1&&value<=1)app->setPaused(value!=0);
  else if(!strcmp(text,"reset"))select(app->index(),app->preset(),app->seed());
  else if(!strcmp(text,"next"))select((app->index()+1)%sceneCount(),0);
  else if(!strcmp(text,"previous"))select((app->index()+sceneCount()-1)%sceneCount(),0);
  else if(!strcmp(text,"help")){telemetry.line("{\"type\":\"help\",\"commands\":\"status | scene ID | preset 0..2 | palette 0..7 | params X Y | pause 0/1 | hud 0/1 | reset | next | previous | cap 0..60 | pipeline 1/4/8/16 | parallel 0/1 | bench 1..128 | kernels 3..101 | stop\"}");return;}
  else{telemetry.line("{\"type\":\"error\",\"message\":\"invalid command; send help\"}");return;}
  status();
}
void serialInput() {
  unsigned budget=128;
  while(budget--&&Serial.available()) {
    const char c=static_cast<char>(Serial.read());
    if(c=='\r')continue;
    if(c=='\n') {
      if(command_overflow)telemetry.line("{\"type\":\"error\",\"message\":\"command too long\"}");
      else {command[command_size]='\0';if(command_size&&app)commandLine(command);}
      command_size=0;command_overflow=false;
    }else if(command_size<sizeof(command)-1)command[command_size++]=c;
    else command_overflow=true;
  }
}
void dumpBench() {
  if(bench==BenchState::Dump&&bench_dump<bench_count) {
    const auto& s=samples[bench_dump];
    if(telemetry.tryLine("{\"type\":\"sample\",\"i\":%u,\"sim_us\":%u,\"raster_us\":%u,\"compose_us\":%u,\"submit_us\":%u,\"wait_us\":%u,\"present_us\":%u,\"interval_us\":%u,\"main_render_us\":%u,\"worker_render_us\":%u,\"join_us\":%u,\"service_gap_us\":%u,\"heap_free\":%u,\"largest_block\":%u,\"steps\":%u}",
      bench_dump,s.simulation,s.raster,s.compose,s.submit,s.wait,s.present,s.interval,s.main_render,s.worker_render,s.join,s.service_gap,s.free_heap,s.largest_block,s.steps))++bench_dump;
  }
  if(bench==BenchState::Dump&&bench_dump==bench_count)bench=BenchState::Finish;
  if(bench==BenchState::Finish&&telemetry.free()>2000) {
    telemetry.line("{\"type\":\"bench_end\",\"samples\":%u,\"state_hash\":\"%016llx\",\"telemetry_drops\":%u,\"cpu_sampler\":%s,\"cpu_begin\":[%u,%u,%u,%u],\"cpu_end\":[%u,%u,%u,%u]}",
      bench_count,static_cast<unsigned long long>(app->scene()->stateHash()),telemetry.dropped(),cpu_sampler?"true":"false",
      bench_cpu_begin.total[0],bench_cpu_begin.busy[0],bench_cpu_begin.total[1],bench_cpu_begin.busy[1],
      bench_cpu_end.total[0],bench_cpu_end.busy[0],bench_cpu_end.total[1],bench_cpu_end.busy[1]);
    bench=BenchState::Idle;app->setPaused(bench_previous_pause);cancelGestures();accumulator_us=0;previous_loop_us=esp_timer_get_time();status();
  }
}
} // namespace

void setup() {
  Serial.setTxBufferSize(1024);Serial.begin(115200);pinMode(0,INPUT_PULLUP);
  pinMode(21,OUTPUT);digitalWrite(21,LOW);
  if(!lcd.init()){telemetry.line("{\"type\":\"error\",\"message\":\"LCD initialization failed\"}");return;}
  lcd.setRotation(5);lcd.setColorDepth(16);lcd.setSwapBytes(false);lcd.fillScreen(TFT_BLACK);digitalWrite(21,HIGH);
  if(lcd.width()!=kWidth||lcd.height()!=kHeight){fail("Unexpected display dimensions");return;}
  // LovyanGFX 1.2.32 exposes initDMA as void; driver failures cannot be
  // inferred from a fabricated boolean return value.
  lcd.initDMA();
  touch_ready=touch.begin();cpu_sampler=board::startCpuSampler();
  for(size_t i=0;i<sceneCount();++i)arena_capacity=std::max(arena_capacity,sceneInfo(i).state_bytes);
  if(arena_capacity>kSceneArenaCapacity){fail("Scene resource budget exceeds target limit");return;}
  arena_memory=static_cast<uint8_t*>(heap_caps_malloc(arena_capacity,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
  for(auto& p:strips)p=static_cast<uint16_t*>(heap_caps_malloc(kWidth*kMaxRows*sizeof(uint16_t),MALLOC_CAP_DMA|MALLOC_CAP_INTERNAL));
  if(!arena_memory||!strips[0]||!strips[1]){fail("Internal SRAM allocation failed");return;}
  app=new(std::nothrow) App(arena_memory,arena_capacity);
  if(!app){fail("Application allocation failed");return;}
  display::Config cfg;cfg.strip_rows=VISIONS_DEFAULT_STRIP_ROWS;
  if(!pipeline.configure(cfg,strips[0],strips[1],kWidth*kMaxRows)){fail("Pipeline initialization failed");return;}
  const int initial=findScene("gate");
  if(!select(initial>=0?static_cast<size_t>(initial):0,0)){fail("Initial scene failed");return;}
  app->setHud(true);ready=true;previous_loop_us=esp_timer_get_time();status();
}
void loop() {
  telemetry.service();serialInput();
  if(!ready||!app||!app->scene()){delay(5);return;}
  if(bench==BenchState::Dump||bench==BenchState::Finish){dumpBench();delay(1);return;}
  pollTouch();
  while(input_tail!=input_head) {
    if(bench==BenchState::Idle) {
      const auto generation=app->generation();const uint64_t began=esp_timer_get_time();
      app->input(input_queue[input_tail]);
      if(app->generation()!=generation) {
        transition_us=static_cast<uint32_t>(esp_timer_get_time()-began);accumulator_us=0;previous_loop_us=esp_timer_get_time();pipeline.invalidate();
      }
      if(!app->scene()){fail("Touch scene transition failed");return;}
    }
    input_tail=(input_tail+1)%24;
  }
  static bool boot_raw=false,boot_stable=false;static uint32_t boot_changed_ms=0;
  const bool boot=digitalRead(0)==LOW;
  if(boot!=boot_raw){boot_raw=boot;boot_changed_ms=millis();}
  if(boot_stable!=boot_raw&&millis()-boot_changed_ms>=30){boot_stable=boot_raw;if(boot_stable&&bench==BenchState::Idle)app->action(Action::Hud);}
  const uint64_t now=esp_timer_get_time();
  const uint64_t elapsed=now-previous_loop_us;previous_loop_us=now;
  if(bench==BenchState::Idle){accumulator_us+=std::min<uint64_t>(elapsed,100000);if(elapsed>100000)clamped_simulation_us+=elapsed-100000;}
  if(cap_fps&&now-last_present_us<1000000u/cap_fps){delay(1);return;}
  const uint64_t sim_start=esp_timer_get_time();unsigned steps=0;
  if(bench!=BenchState::Idle){app->step();steps=1;}
  else {
    while(accumulator_us>=16667&&steps<4){app->step();accumulator_us-=16667;++steps;}
    if(accumulator_us>=16667){dropped_steps+=static_cast<uint32_t>(accumulator_us/16667);accumulator_us%=16667;}
  }
  const uint32_t sim_us=static_cast<uint32_t>(esp_timer_get_time()-sim_start);
  display::RowExecutor& rows=parallel?static_cast<display::RowExecutor&>(parallel_rows):static_cast<display::RowExecutor&>(serial_rows);
  if(!pipeline.present(*app->scene(),app->renderContext(),sink,rows,last_stats,{display::esp32Micros,nullptr},&overlay,{service,nullptr})) {
    fail("Display submission failed");return;
  }
  const uint64_t completed=esp_timer_get_time();
  if(bench==BenchState::Warmup) {
    if(--bench_warmup==0){bench=BenchState::Collect;bench_previous_us=completed;bench_cpu_begin=board::cpuTicks();}
  } else if(bench==BenchState::Collect) {
    auto& s=samples[bench_count++];
    s={sim_us,static_cast<uint32_t>(last_stats.raster_us),static_cast<uint32_t>(last_stats.compose_us),static_cast<uint32_t>(last_stats.submit_us),
      static_cast<uint32_t>(last_stats.wait_us),static_cast<uint32_t>(last_stats.present_us),static_cast<uint32_t>(completed-bench_previous_us),
      static_cast<uint32_t>(last_stats.main_render_us),static_cast<uint32_t>(last_stats.worker_render_us),static_cast<uint32_t>(last_stats.worker_join_us),
      static_cast<uint32_t>(last_stats.max_service_gap_us),heapFree(),heapLargest(),steps};
    bench_previous_us=completed;if(bench_count==bench_requested){bench_cpu_end=board::cpuTicks();bench=BenchState::Dump;}
  }
  last_present_us=now;
  delay(1); // Give idle/watchdog and input tasks explicit scheduling opportunities.
}
