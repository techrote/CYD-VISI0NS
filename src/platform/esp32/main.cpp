#include "board.h"
#include "telemetry.h"
#include "profiler.h"
#include "visions/display/esp32.h"
#include "visions/command.h"
#include "visions/presentation.h"
#include "visions/kernels/benchmark.h"
#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)
#include "serial_ota.h"
#include <esp_ota_ops.h>
// Arduino's weak C hook otherwise confirms a pending image in initArduino(),
// before setup(), allocations, touch or our first displayed frame can run.
// Keep rollback pending until confirmPendingOtaAfterFrame() accepts it.
extern "C" bool verifyRollbackLater(void) { return true; }
#if !defined(CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE) || !CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE
#error "Serial OTA experiment requires an ESP-IDF bootloader built with app rollback enabled"
#endif
#if !defined(VISIONS_SOURCE_TREE_SHA256)
#error "Serial OTA experiment requires an embedded source-tree fingerprint"
#endif
#if !defined(VISIONS_SOURCE_COMMIT)
#error "Serial OTA experiment requires a full 40-character Git source commit"
#endif
#endif
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <driver/uart.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#if defined(VISIONS_ASYNC_DISPLAY_EXPERIMENT)
#include "async_display/controller.h"
#if !defined(VISIONS_SERIAL_OTA_EXPERIMENT) && !defined(VISIONS_ASYNC_DISPLAY_HOST_MODEL)
#error "Finite display requires the preserved resident OTA lane"
#endif
#endif
#if defined(VISIONS_ASYNC_ADMISSION_EXPERIMENT)
#include "async_admission/probe.h"
#if !defined(VISIONS_SERIAL_OTA_EXPERIMENT) && !defined(VISIONS_ASYNC_ADMISSION_HOST_MODEL)
#error "Admission probe requires the preserved resident OTA lane"
#endif
#endif

using namespace visions;
namespace {
board::Display lcd;
board::Touch touch;
board::Telemetry telemetry;
display::LovyanSink sink(lcd);
display::LovyanStreamSink stream_sink(lcd);
display::Pipeline pipeline;
PresentationDamage presentation_damage;
display::SerialRows serial_rows;
display::Esp32Rows parallel_rows;
display::FrameStats last_stats;
App* app=nullptr;
uint8_t* arena_memory=nullptr;
uint16_t* strips[2]={nullptr,nullptr};
constexpr unsigned kMaxRows=16,kBenchMax=128;
size_t arena_capacity=0;
bool ready=false,parallel=false,touch_ready=false,cpu_sampler=false;
const char* failure_reason="";
bool stream_transport=false,damage_enabled=false,compute_enabled=false;
unsigned cap_fps=30;
bool batch_updates=false;unsigned bench_steps=1;
uint64_t previous_loop_us=0,accumulator_us=0,last_present_us=0,last_touch_us=0;
uint32_t dropped_steps=0,transition_us=0,input_drops=0;
uint32_t touch_gap_us_max=0,touch_acquire_us_max=0,touch_event_delay_ms_max=0,touch_queue_high_water=0;
uint64_t clamped_simulation_us=0;
uint32_t request_id=0;
bool touch_needs_release=false;
InputSample input_queue[24];unsigned input_head=0,input_tail=0;
InputSample last_input;
char command[160];unsigned command_size=0;bool command_overflow=false,command_invalid=false;
bool drainTelemetry();
#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)
const char* const kFirmwareBuildMarker = kBuildIdentity;
#endif

struct Overlay final:display::SpanCompositor {
  void compose(int x,int y,int n,uint16_t* p)const override{app->overlaySpan(x,y,n,p);}
} overlay;

struct Sample {
  uint32_t simulation,raster,compose,submit,wait,present,interval;
  uint32_t main_render,worker_render,join,service_gap,free_heap,largest_block,steps;
  uint32_t service,compare,transfer_ownership,completion_observed;
  uint32_t generated_pixels,transmitted_pixels,submissions,skipped_tiles,prepare;
};
Sample samples[kBenchMax];
enum class BenchState {Idle,Warmup,Collect,Dump,Finish};
BenchState bench=BenchState::Idle;
unsigned bench_requested=0,bench_count=0,bench_warmup=0,bench_dump=0;
uint32_t bench_request_id=0;
uint32_t bench_external_commands=0;
uint64_t bench_previous_us=0;
bool bench_previous_pause=false;
bool bench_trace=false;
uint32_t trace_app_step_collect_begin=0,trace_dropped_begin=0,trace_dropped_collect_begin=0;
uint64_t trace_clamped_begin=0,trace_clamped_collect_begin=0,trace_accumulator_collect_begin=0;
bool bench_hash_ready=false;
uint64_t bench_frame_hash=0;
board::CpuTicks bench_cpu_begin{},bench_cpu_end{};
#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)
board::SerialOtaReceiver serial_ota;
bool serial_ota_mode=false,serial_ota_previous_pause=false,first_frame_presented=false;

// Diagnostic snapshot only. Boot confirmation, loader and other safety
// checks always query the live partition state. No pointers are retained.
struct OtaStatus {
  uint32_t running=0,selected=0,inactive=0,slot_bytes=0;
  esp_ota_img_states_t image_state=ESP_OTA_IMG_UNDEFINED;
  esp_err_t result=ESP_FAIL;
};
OtaStatus stable_ota{};
bool ota_status_valid=false;
OtaStatus diagnosticOtaStatus(){
  if(ota_status_valid)return stable_ota;
  const auto* running=esp_ota_get_running_partition();
  const auto* selected=esp_ota_get_boot_partition();
  const auto* inactive=esp_ota_get_next_update_partition(nullptr);
  OtaStatus s{};
  if(running){
    s.running=running->address;
    s.result=esp_ota_get_state_partition(running,&s.image_state);
  }
  if(selected)s.selected=selected->address;
  if(inactive){s.inactive=inactive->address;s.slot_bytes=inactive->size;}
  // Keep pending, failed and transitional states live. Only the serial
  // loader changes the selected partition after first-frame acceptance.
  if(first_frame_presented && running && selected && inactive &&
     s.running==s.selected && s.result==ESP_OK && s.image_state==ESP_OTA_IMG_VALID){
    stable_ota=s;
    ota_status_valid=true;
  }
  return s;
}

bool pendingOtaVerification() {
  const esp_partition_t* running=esp_ota_get_running_partition();
  esp_ota_img_states_t state=ESP_OTA_IMG_UNDEFINED;
  return running&&esp_ota_get_state_partition(running,&state)==ESP_OK&&
    state==ESP_OTA_IMG_PENDING_VERIFY;
}
void rejectPendingOta(const char* reason) {
  if(!pendingOtaVerification())return;
  telemetry.line("{\"type\":\"ota_self_test\",\"pass\":false,\"reason\":\"%s\"}",reason);
  drainTelemetry();Serial.flush();
  if(esp_ota_mark_app_invalid_rollback_and_reboot()!=ESP_OK){delay(100);ESP.restart();}
}
void confirmPendingOtaAfterFrame() {
  if(!pendingOtaVerification())return;
#if defined(VISIONS_OTA_QUALIFICATION_REJECT)
  // Only the explicitly selected fault-test environment contains this path.
  rejectPendingOta("qualification fault: deliberate first-boot rejection");return;
#endif
  if(!ready||!touch_ready||!app||!app->scene()||!arena_memory||!strips[0]||!strips[1]){
    rejectPendingOta("display, touch, scene or internal-memory check failed");return;
  }
  if(!drainTelemetry()){
    rejectPendingOta("serial status output did not drain");return;
  }
  if(esp_ota_mark_app_valid_cancel_rollback()!=ESP_OK){
    rejectPendingOta("bootloader refused OTA confirmation");return;
  }
  telemetry.line("{\"type\":\"ota_self_test\",\"pass\":true,\"checks\":\"scene-allocation,lcd-frame,touch-ready,serial-drain\"}");
}
void startSerialOta() {
  if(!ready||!app||!app->scene()){
    telemetry.line("{\"type\":\"error\",\"message\":\"application unavailable; serial OTA not started\"}");return;
  }
  if(bench!=BenchState::Idle){
    telemetry.line("{\"type\":\"busy\",\"message\":\"benchmark active; stop it before serial OTA\"}");return;
  }
  if(!drainTelemetry()){
    telemetry.line("{\"type\":\"error\",\"message\":\"UART drain failed; serial OTA not started\"}");return;
  }
  ota_status_valid=false; // Invalidate before any loader write, including abort paths.
  serial_ota_previous_pause=app->paused();
  app->setPaused(true);
  if(!serial_ota.begin(Serial,"ESP32-2432S028R",VISIONS_SOURCE_COMMIT,VISIONS_SOURCE_TREE_SHA256)){
    app->setPaused(serial_ota_previous_pause);
    telemetry.line("{\"type\":\"error\",\"message\":\"serial OTA receiver initialization failed\"}");return;
  }
  serial_ota_mode=true;
}
#endif

uint32_t heapFree(){return heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);}
uint32_t heapLargest(){return heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);}
void fail(const char* reason) {
  ready=false;failure_reason=reason;lcd.fillScreen(TFT_BLACK);lcd.setTextColor(TFT_ORANGE);lcd.setCursor(8,20);lcd.setTextSize(1);
  lcd.println("CYD-VISI0NS");lcd.println(reason);lcd.println("Inspect serial status at 115200.");
  telemetry.line("{\"type\":\"error\",\"message\":\"%s\"}",reason);
#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)
  rejectPendingOta("application initialization failed");
#endif
}
void status() {
  // The flash header and chip ID cannot change during this boot.
  // Retry unsuccessful reads instead of retaining a transient zero.
  static uint32_t flash_hz=0,flash_bytes=0;
  if(!flash_hz)flash_hz=ESP.getFlashChipSpeed();
  if(!flash_bytes)flash_bytes=ESP.getFlashChipSize();
  char mac[20];uint8_t address[6];esp_read_mac(address,ESP_MAC_WIFI_STA);
  snprintf(mac,sizeof(mac),"%02x:%02x:%02x:%02x:%02x:%02x",address[0],address[1],address[2],address[3],address[4],address[5]);
  const auto cpu=board::cpuTicks();const auto params=app?app->parameters():Parameters{};
  telemetry.line("{\"type\":\"status\",\"schema\":1,\"request_id\":%u,\"source\":\"%s\","
    "\"source_dirty\":%s,\"build_identity\":\"%s\",\"ready\":%s,\"failure\":\"%s\","
    "\"board\":\"ESP32-2432S028R-ILI9341\",\"chip\":\"%s\",\"mac\":\"%s\","
    "\"cores\":%u,\"cpu_mhz\":%u,\"flash_hz\":%u,\"flash_bytes\":%u,\"psram_bytes\":%u,\"lcd_hz\":%u,"
    "\"width\":320,\"height\":240,\"rotation\":5,\"scene\":\"%s\",\"preset\":%u,\"model\":\"%s\",\"palette\":%u,"
    "\"seed\":%u,\"step\":%u,\"x\":%.5f,\"y\":%.5f,\"horizon_override_row\":%d,\"paused\":%s,\"hud\":%s,"
    "\"arena_capacity\":%u,\"arena_used\":%u,\"strip_bytes\":%u,\"heap_free\":%u,\"heap_min\":%u,"
    "\"largest_block\":%u,\"loop_stack_hwm_bytes\":%u,\"worker_stack_hwm_bytes\":%u,"
    "\"parallel\":%s,\"compute\":%s,\"strip_rows\":%u,\"transport\":\"%s\",\"damage\":%s,\"cap_fps\":%u,\"prepare_before_wait\":%s,\"batch_updates\":%s,\"bench_steps\":%u,\"touch_ready\":%s,"
    "\"dropped_steps\":%u,\"clamped_simulation_us\":%llu,\"input_drops\":%u,\"telemetry_drops\":%u,"
    "\"transition_us\":%u,\"cpu_sampler\":%s,\"cpu_ticks\":[%u,%u,%u,%u]}",
    request_id,VISIONS_SOURCE_SHA,VISIONS_SOURCE_DIRTY?"true":"false",kBuildIdentity,ready&&app&&app->scene()?"true":"false",failure_reason,ESP.getChipModel(),mac,static_cast<unsigned>(ESP.getChipCores()),ESP.getCpuFreqMHz(),flash_hz,flash_bytes,ESP.getPsramSize(),VISIONS_LCD_HZ,
    app&&app->scene()?app->scene()->info().id:"none",app?app->preset():0,app?app->modelName():"default",app?app->paletteIndex():0,app?app->seed():0,app?app->frame():0,
    params.x,params.y,app?app->horizonRow():-1,app&&app->paused()?"true":"false",app&&app->hud()?"true":"false",
    static_cast<unsigned>(arena_capacity),app?static_cast<unsigned>(app->arenaUsed()):0,static_cast<unsigned>(2*kWidth*kMaxRows*sizeof(uint16_t)),heapFree(),
    heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),heapLargest(),static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)),
    parallel_rows.stackHighWaterBytes(),parallel?"true":"false",compute_enabled?"true":"false",pipeline.config().strip_rows,stream_transport?"stream":"window",damage_enabled?"true":"false",cap_fps,pipeline.config().prepare_before_wait?"true":"false",batch_updates?"true":"false",bench_steps,touch_ready?"true":"false",
    dropped_steps,static_cast<unsigned long long>(clamped_simulation_us),input_drops,telemetry.dropped(),transition_us,
    cpu_sampler?"true":"false",cpu.total[0],cpu.busy[0],cpu.total[1],cpu.busy[1]);
  telemetry.line("{\"type\":\"touch_status\",\"request_id\":%u,\"poll_gap_us_max\":%u,\"acquisition_us_max\":%u,\"event_dispatch_ms_max\":%u,\"queue_high_water\":%u,\"input_drops\":%u,\"scope\":\"software-interactive-lifetime; physical-contact-latency-NOT-RUN\"}",
    request_id,touch_gap_us_max,touch_acquire_us_max,touch_event_delay_ms_max,touch_queue_high_water,input_drops);
  telemetry.line("{\"type\":\"resource_status\",\"request_id\":%u,\"scene\":\"%s\",\"scene_object_heap_bytes\":%u,\"app_object_heap_bytes\":%u,\"arena_heap_bytes\":%u,\"strip_heap_bytes\":[%u,%u],\"benchmark_static_bytes\":%u,\"uart_driver_tx_bytes\":0,\"compute_supported\":%s,\"scope\":\"live-allocator-block-sizes; driver-RTOS-overhead-additional\"}",
    request_id,app&&app->scene()?app->scene()->info().id:"none",
    app&&app->scene()?static_cast<unsigned>(heap_caps_get_allocated_size(app->scene())):0,
    app?static_cast<unsigned>(heap_caps_get_allocated_size(app)):0,
    arena_memory?static_cast<unsigned>(heap_caps_get_allocated_size(arena_memory)):0,
    strips[0]?static_cast<unsigned>(heap_caps_get_allocated_size(strips[0])):0,
    strips[1]?static_cast<unsigned>(heap_caps_get_allocated_size(strips[1])):0,static_cast<unsigned>(sizeof(samples)),app&&app->scene()&&app->scene()->supportsParallelUpdate()?"true":"false");
#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)
  const auto ota=diagnosticOtaStatus();
  telemetry.line("{\"type\":\"ota_status\",\"request_id\":%u,\"source_commit\":\"%s\",\"source_tree_sha256\":\"%s\",\"running_offset\":%u,\"selected_offset\":%u,\"inactive_offset\":%u,\"slot_bytes\":%u,\"image_state\":%d,\"state_result\":%d,\"qualification_reject\":%s}",
    request_id,VISIONS_SOURCE_COMMIT,VISIONS_SOURCE_TREE_SHA256,
    ota.running,ota.selected,ota.inactive,ota.slot_bytes,
    static_cast<int>(ota.image_state),static_cast<int>(ota.result),
#if defined(VISIONS_OTA_QUALIFICATION_REJECT)
    "true"
#else
    "false"
#endif
  );
#endif
}
void pollTouch() {
  const uint64_t now=esp_timer_get_time();if(now-last_touch_us<8000)return;
  if(last_touch_us&&bench==BenchState::Idle)touch_gap_us_max=std::max(touch_gap_us_max,static_cast<uint32_t>(std::min<uint64_t>(UINT32_MAX,now-last_touch_us)));
  last_touch_us=now;
  const auto s=touch.sample();
  if(bench==BenchState::Idle)touch_acquire_us_max=std::max(touch_acquire_us_max,static_cast<uint32_t>(esp_timer_get_time()-now));
  if(!s.valid)return;
  if(touch_needs_release){last_input=s;if(!s.down)touch_needs_release=false;return;}
  if(s.down==last_input.down && (!s.down || (s.x==last_input.x&&s.y==last_input.y)))return;
  const unsigned next=(input_head+1)%24;
  if(next==input_tail){++input_drops;return;}
  input_queue[input_head]=s;input_head=next;last_input=s;
  touch_queue_high_water=std::max(touch_queue_high_water,(input_head+24-input_tail)%24);
}
// Accelerate only replies formatted after simulation. Keep synchronous
// scene and preset acknowledgments on their original path.
bool draining_status=false;
// Lifetime is one loop iteration. Never retain a pointer beyond present().
struct FrameStatus {
  bool pending=false;
  void flush(){
    if(!pending)return;
    pending=false;
    status();
    draining_status=true;
  }
  ~FrameStatus(){flush();} // Also reply on capped iterations and early exits.
};
void service(void* context) {
  pollTouch();
  // Last full-width strip is in flight. It has no successor to render,
  // so use the otherwise idle DMA wait for the complete status snapshot.
  if(context && last_stats.transmitted_pixels==unsigned(kWidth*kHeight))
    static_cast<FrameStatus*>(context)->flush();
  // Trace collection is silent even if an external command queues a response.
  if(!(bench_trace&&bench==BenchState::Collect))telemetry.service();
}
void cancelGestures() {
  input_head=input_tail=0;touch_needs_release=true;
  last_touch_us=esp_timer_get_time();
  if(app)app->cancelInput();
}
void invalidateDisplay(){pipeline.invalidate();presentation_damage.invalidate();}
bool configurePipeline(unsigned rows,bool damage) {
  display::Config config=pipeline.config();config.mode=damage?display::Mode::Damage:rows==1?display::Mode::Scanline:display::Mode::Strips;config.strip_rows=rows;
  if(!pipeline.configure(config,strips[0],strips[1],kWidth*kMaxRows)){fail("Pipeline configuration failed");return false;}
  invalidateDisplay();return true;
}
bool select(size_t index,unsigned preset,uint32_t seed=0,SceneModel model=SceneModel::Default) {
  cancelGestures();
  const uint64_t start=esp_timer_get_time();const bool ok=app->select(index,preset,seed,model);
  transition_us=static_cast<uint32_t>(esp_timer_get_time()-start);invalidateDisplay();
  accumulator_us=0;previous_loop_us=esp_timer_get_time();
  if(!ok)telemetry.line("{\"type\":\"error\",\"message\":\"%s\"}",app->error());
  return ok;
}
void startBench(unsigned count,bool trace_mode=false) {
  if(count<1||count>kBenchMax){telemetry.line("{\"type\":\"error\",\"message\":\"bench count must be 1..128\"}");return;}
  if(telemetry.free()<1600){telemetry.line("{\"type\":\"busy\",\"message\":\"wait for queued telemetry to drain\"}");return;}
  const auto params=app->parameters();bench_previous_pause=app->paused();
  if(!select(app->index(),app->preset(),app->seed(),app->model()))return;
  app->setParameters(params.x,params.y);app->setPaused(false);
  bench_requested=count;bench_count=0;bench_warmup=30;bench_dump=0;bench_previous_us=0;bench_hash_ready=false;
  bench_trace=trace_mode;
  trace_dropped_begin=dropped_steps;trace_clamped_begin=clamped_simulation_us;
  trace_app_step_collect_begin=0;trace_dropped_collect_begin=0;
  trace_clamped_collect_begin=0;trace_accumulator_collect_begin=0;
  bench_request_id=request_id;
  bench_external_commands=0;
  bench=BenchState::Warmup;
  cancelGestures();
  if(bench_trace) {
    telemetry.line("{\"type\":\"trace_begin\",\"request_id\":%u,\"source\":\"%s\",\"scene\":\"%s\",\"preset\":%u,\"model\":\"%s\",\"palette\":%u,\"seed\":%u,\"x\":%.6f,\"y\":%.6f,\"horizon_override_row\":%d,\"hud\":%s,\"samples\":%u,\"warmup\":30,\"simulation\":\"interactive-accumulator\",\"dt\":0.016666667,\"strip_rows\":%u,\"parallel\":%s,\"compute\":%s,\"transport\":\"%s\",\"damage\":%s,\"cap_fps\":%u,\"prepare_before_wait\":%s,\"batch_updates\":%s,\"bench_steps\":%u,\"app_step_begin\":%u,\"dropped_steps_begin\":%u,\"clamped_simulation_us_begin\":%llu,\"accumulator_us_begin\":%llu}",
      bench_request_id,VISIONS_SOURCE_SHA,app->scene()->info().id,app->preset(),app->modelName(),app->paletteIndex(),app->seed(),params.x,params.y,app->horizonRow(),app->hud()?"true":"false",count,pipeline.config().strip_rows,parallel?"true":"false",compute_enabled?"true":"false",stream_transport?"stream":"window",damage_enabled?"true":"false",cap_fps,pipeline.config().prepare_before_wait?"true":"false",batch_updates?"true":"false",bench_steps,app->frame(),trace_dropped_begin,static_cast<unsigned long long>(trace_clamped_begin),static_cast<unsigned long long>(accumulator_us));
    // Header transmission is outside the initial ordinary elapsed context.
    // Collection later excludes only its own UART pause duration.
    if(!drainTelemetry()){bench=BenchState::Idle;app->setPaused(bench_previous_pause);fail("Trace header UART completion barrier failed");return;}
    previous_loop_us=esp_timer_get_time();last_present_us=0;
    return;
  }
  telemetry.line("{\"type\":\"bench_begin\",\"request_id\":%u,\"source\":\"%s\",\"scene\":\"%s\",\"preset\":%u,\"model\":\"%s\",\"palette\":%u,\"seed\":%u,\"x\":%.6f,\"y\":%.6f,\"horizon_override_row\":%d,\"hud\":%s,\"samples\":%u,\"warmup\":30,\"simulation\":\"%s\",\"dt\":0.016666667,\"strip_rows\":%u,\"parallel\":%s,\"compute\":%s,\"transport\":\"%s\",\"damage\":%s,\"cap_fps\":%u,\"prepare_before_wait\":%s,\"batch_updates\":%s,\"bench_steps\":%u,\"steps_per_present\":%u}",
    bench_request_id,VISIONS_SOURCE_SHA,app->scene()->info().id,app->preset(),app->modelName(),app->paletteIndex(),app->seed(),params.x,params.y,app->horizonRow(),app->hud()?"true":"false",count,bench_steps==1?"one-fixed-step-per-present":"fixed-steps-per-present",pipeline.config().strip_rows,parallel?"true":"false",compute_enabled?"true":"false",stream_transport?"stream":"window",damage_enabled?"true":"false",cap_fps,pipeline.config().prepare_before_wait?"true":"false",batch_updates?"true":"false",bench_steps,bench_steps);
}
bool drainTelemetry() {
  // Serial has no software TX buffer. Fitting service writes enter the FIFO;
  // this bounded driver barrier then waits for its final physical UART byte.
  // Application-ring emptiness alone is not a timing-isolation guarantee.
  const uint64_t deadline=esp_timer_get_time()+1000000;
  while(!telemetry.empty()){
    if(static_cast<uint64_t>(esp_timer_get_time())>=deadline)return false;
    telemetry.service();delay(1);
  }
  return uart_wait_tx_done(UART_NUM_0,pdMS_TO_TICKS(1000))==ESP_OK;
}
void runKernels(unsigned repetitions) {
  if(repetitions<3||repetitions>101){telemetry.line("{\"type\":\"error\",\"message\":\"kernel repetitions must be 3..101\"}");return;}
  const size_t old_index=app->index();const unsigned old_preset=app->preset();const uint32_t old_seed=app->seed();
  const auto old_params=app->parameters();const auto old_model=app->model();const bool old_pause=app->paused();
  cancelGestures();
  if(!drainTelemetry()){fail("Kernel UART completion barrier failed");return;}
  app->release();
  telemetry.line("{\"type\":\"kernels_begin\",\"request_id\":%u,\"source\":\"%s\",\"clock\":\"esp_timer_get_time_us_times_1000\",\"timer_resolution_ns\":1000,\"repetitions\":%u,\"arena_capacity\":%u,\"core\":%u,\"task_priority\":%u,\"cpu_sampler\":%s,\"display_active\":false,\"simulation_active\":false,\"uart_driver_tx_bytes\":0,\"uart_barrier\":\"uart_wait_tx_done_after_unbuffered_writes\"}",
    request_id,VISIONS_SOURCE_SHA,repetitions,static_cast<unsigned>(arena_capacity),static_cast<unsigned>(xPortGetCoreID()),static_cast<unsigned>(uxTaskPriorityGet(nullptr)),cpu_sampler?"true":"false");
  struct KernelContext {bool tx_ok=true;unsigned checks=0,cases=0;} context;
  context.tx_ok=drainTelemetry();
  Arena workspace(arena_memory,arena_capacity);
  kernels::BenchmarkCallbacks callbacks{};
  callbacks.context=&context;
  callbacks.now_ns=[](void*)->uint64_t{return static_cast<uint64_t>(esp_timer_get_time())*1000u;};
  callbacks.check=[](void* pointer,const char* name,bool pass,double observed,double limit){
    auto& state=*static_cast<KernelContext*>(pointer);++state.checks;if(!state.tx_ok)return;
    char value[40];if(std::isfinite(observed))snprintf(value,sizeof(value),"%.12g",observed);else strcpy(value,"null");
    telemetry.line("{\"type\":\"kernel_check\",\"name\":\"%s\",\"pass\":%s,\"observed\":%s,\"limit\":%.12g}",name,pass?"true":"false",value,limit);state.tx_ok=drainTelemetry();
  };
  callbacks.result=[](void* pointer,const kernels::BenchmarkResult& result){
    auto& state=*static_cast<KernelContext*>(pointer);++state.cases;if(!state.tx_ok)return;
    telemetry.line("{\"type\":\"kernel_result\",\"id\":\"%s\",\"workload\":\"%s\",\"equivalence\":\"%s\",\"work_units\":%u,\"repetitions\":%u,\"median_ns\":%llu,\"p95_ns\":%llu,\"max_ns\":%llu,\"output_hash\":\"%016llx\"}",
      result.id,result.workload,result.equivalence,result.work_units,result.repetitions,static_cast<unsigned long long>(result.median_ns),static_cast<unsigned long long>(result.p95_ns),static_cast<unsigned long long>(result.maximum_ns),static_cast<unsigned long long>(result.output_hash));
    state.tx_ok=drainTelemetry();
    for(unsigned i=0;i<result.repetitions&&state.tx_ok;++i){telemetry.line("{\"type\":\"kernel_sample\",\"id\":\"%s\",\"i\":%u,\"ns\":%llu}",result.id,i,static_cast<unsigned long long>(result.raw_ns[i]));state.tx_ok=drainTelemetry();}
  };
  callbacks.yield=[](void*){telemetry.service();delay(1);};
  const bool passed=kernels::runBenchmark(workspace,callbacks,repetitions);
  telemetry.line("{\"type\":\"kernels_end\",\"request_id\":%u,\"pass\":%s,\"numerical_pass\":%s,\"uart_completion_pass\":%s,\"checks\":%u,\"cases\":%u,\"rx_pending_bytes\":%u,\"arena_used\":%u,\"telemetry_drops\":%u,\"scene_restore\":\"pending\"}",
    request_id,passed&&context.tx_ok&&Serial.available()==0?"true":"false",passed?"true":"false",context.tx_ok?"true":"false",context.checks,context.cases,static_cast<unsigned>(Serial.available()),static_cast<unsigned>(workspace.used()),telemetry.dropped());
  const bool restored=select(old_index,old_preset,old_seed,old_model);
  telemetry.line("{\"type\":\"kernels_restore\",\"request_id\":%u,\"pass\":%s,\"history\":\"reset-to-seed\"}",request_id,restored?"true":"false");
  if(!restored){fail("Kernel scene restoration failed");return;}
  app->setParameters(old_params.x,old_params.y);app->setPaused(old_pause);
  cancelGestures();status();
}
#if defined(VISIONS_ASYNC_ADMISSION_EXPERIMENT)
// Included only by the explicitly gated main.cpp overlay, after drainTelemetry.
// No display or App callback executes from the producer; it never owns SPI.
void runAsyncAdmission() {
  namespace aa=visions::async_admission;
  if(!ready||!app||!app->healthy()||bench!=BenchState::Idle){
    telemetry.line("{\"type\":\"async_probe_reject\",\"request_id\":%u,\"reason\":\"application-not-idle-ready\"}",request_id);return;
  }
#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)
  const auto* running=esp_ota_get_running_partition();const auto* selected=esp_ota_get_boot_partition();
  esp_ota_img_states_t state=ESP_OTA_IMG_UNDEFINED;
  if(serial_ota_mode||!first_frame_presented||!touch_ready||!running||!selected||running->address!=selected->address||
     esp_ota_get_state_partition(running,&state)!=ESP_OK||state!=ESP_OTA_IMG_VALID){
    telemetry.line("{\"type\":\"async_probe_reject\",\"request_id\":%u,\"reason\":\"normal-selected-VALID-first-frame-required\"}",request_id);return;
  }
#endif
  if(!drainTelemetry())return;
  const auto sizes=aa::targetDriver().sizes();const auto drops_before=telemetry.dropped();
  if(!telemetry.tryLine("{\"type\":\"async_probe_begin\",\"request_id\":%u,\"source\":\"%s\",\"build_identity\":\"%s\",\"scope\":\"admission-lifecycle-no-display-no-FPS\",\"scene\":\"%s\",\"prior_step\":%u,\"primary_bytes\":%u,\"back_request_bytes\":%u,\"engine_static_bytes\":%u,\"driver_static_bytes\":%u,\"control_request_bytes\":%u,\"control_alignment\":%u,\"producer_stack_request_bytes\":%u,\"tcb_api_bytes\":%u,\"producer_core\":0,\"owner_core\":1,\"contexts\":3,\"strategy\":\"batched-final-only\",\"hash_audit\":false}",
    request_id,VISIONS_SOURCE_SHA,kBuildIdentity,app->scene()->info().id,app->frame(),unsigned(aa::kPrimaryBytes),unsigned(aa::kBackBytes),unsigned(sizes.engine),unsigned(sizes.driver_static),unsigned(sizes.control),unsigned(sizes.alignment),unsigned(sizes.stack_request),unsigned(sizes.tcb_api))||!drainTelemetry())return;
  cancelGestures();
  aa::Hooks hooks;
  hooks.drain_display_and_uart=[](void*){return sink.wait()&&stream_sink.wait()&&drainTelemetry();};
  hooks.allocate_back=[](void*,size_t n)->void*{return heap_caps_malloc(n,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);};
  hooks.free_back=[](void*,void* p){heap_caps_free(p);};
  hooks.observe=[](void*,aa::Stage phase){
    const bool queued=telemetry.tryLine("{\"type\":\"async_probe_resource\",\"request_id\":%u,\"phase\":\"%s\",\"free_internal8\":%u,\"largest_internal8\":%u,\"minimum_internal8\":%u,\"owner_stack_hwm_bytes\":%u,\"rx_pending_bytes\":%u,\"rtos_reclamation\":\"not-proven\"}",
      request_id,aa::stageName(phase),heapFree(),heapLargest(),unsigned(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),unsigned(uxTaskGetStackHighWaterMark(nullptr)),unsigned(Serial.available()));
    return queued&&drainTelemetry();
  };
  // A bounded observation opportunity, not proof that both idle tasks reclaimed
  // all deferred RTOS resources. Compare actual snapshots across repeated probes.
  hooks.idle_grace=[](void*){delay(20);};
  hooks.invalidate=[](void*){invalidateDisplay();cancelGestures();accumulator_us=0;previous_loop_us=esp_timer_get_time();last_present_us=0;};
  struct ClockReset {~ClockReset(){cancelGestures();accumulator_us=0;previous_loop_us=esp_timer_get_time();last_present_us=0;}} clock_reset;
  auto result=aa::run(*app,arena_memory,arena_capacity,compute_enabled?static_cast<ComputeExecutor*>(&parallel_rows):nullptr,aa::targetDriver(),hooks);
  const unsigned rx_pending=Serial.available();
  result.pass=result.pass&&rx_pending==0&&telemetry.dropped()==drops_before;
  // Closure is queued only after the complete loan/cleanup/restore boundary.
  // Serial input is not serviced anywhere inside it. Existing UART/OTA behavior
  // resumes after return; operator must wait for this end and correlated quartet.
  if(result.released&&!result.restored){ready=false;failure_reason="Async probe synchronous scene restoration failed";}
  if(!drainTelemetry())return;
  if(!telemetry.tryLine("{\"type\":\"async_probe_end\",\"request_id\":%u,\"pass\":%s,\"outcome\":\"%s\",\"released\":%s,\"back_allocated\":%s,\"started\":%s,\"submitted\":%s,\"stopped\":%s,\"restored\":%s,\"arena_quarantined\":%s,\"telemetry_ok\":%s,\"telemetry_drops_before\":%u,\"telemetry_drops_end\":%u,\"rx_pending_bytes\":%u,\"job_info_valid\":%s,\"job_counter_scope\":\"after-joined-stop-or-pre-stop-quarantine\",\"accepted_jobs\":%llu,\"completed_jobs\":%llu,\"completed_contexts\":%llu,\"promoted_jobs\":%llu,\"front_sequence\":%llu,\"prepared_frame\":%u,\"prepared_not_displayed\":true,\"producer_stack_hwm_bytes\":%u,\"sync_errors\":%u,\"scene\":\"%s\",\"saved_model_enum\":%u,\"saved_paused\":%s,\"saved_hud\":%s,\"preset\":%u,\"palette\":%u,\"seed\":%u,\"x\":%.6f,\"y\":%.6f,\"horizon_override_row\":%d,\"prior_step\":%u,\"restored_step\":%u,\"history\":\"restart-frame0-force-horizon-refresh\",\"rtos_reclamation\":\"not-proven\"}",
    request_id,result.pass?"true":"false",result.outcome,result.released?"true":"false",result.back_allocated?"true":"false",result.started?"true":"false",result.submitted?"true":"false",result.stopped?"true":"false",result.restored?"true":"false",result.arena_owned?"true":"false",result.telemetry_ok?"true":"false",drops_before,telemetry.dropped(),rx_pending,result.job_info_valid?"true":"false",
    static_cast<unsigned long long>(result.job.accepted),static_cast<unsigned long long>(result.job.completed),static_cast<unsigned long long>(result.job.contexts),static_cast<unsigned long long>(result.job.promoted),static_cast<unsigned long long>(result.job.sequence),result.job.prepared_frame,unsigned(result.job.worker_stack_hwm_bytes),result.job.sync_errors,result.saved.scene,unsigned(result.saved.model),result.saved.paused?"true":"false",result.saved.hud?"true":"false",result.saved.preset,result.saved.palette,result.saved.seed,result.saved.params.x,result.saved.params.y,result.saved.horizon,result.saved.prior_step,app?app->frame():0))return;
  // Drain closure before the existing quartet so output ring bounds remain
  // independent; no normal input is parsed until both have been queued/drained.
  if(!drainTelemetry())return;status();drainTelemetry();
}

#endif
#if defined(VISIONS_ASYNC_DISPLAY_EXPERIMENT)
// Gated finite transaction; no normal App/input/OTA service while Scene is lent.
visions::async_display::Session async_display_session;
void runAsyncDisplay(const visions::async_display::Request& request){
 namespace ad=visions::async_display;
 if(!ready||!app||!app->healthy()||bench!=BenchState::Idle||async_display_session.active()||async_display_session.quarantined()){
  telemetry.line("{\"type\":\"async_display_reject\",\"request_id\":%u,\"reason\":\"application-not-idle-ready\"}",request.id);return;
 }
#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)
 const auto* running=esp_ota_get_running_partition();const auto* selected=esp_ota_get_boot_partition();esp_ota_img_states_t state=ESP_OTA_IMG_UNDEFINED;
 if(serial_ota_mode||!first_frame_presented||!touch_ready||!running||!selected||running->address!=selected->address||esp_ota_get_state_partition(running,&state)!=ESP_OK||state!=ESP_OTA_IMG_VALID){
  telemetry.line("{\"type\":\"async_display_reject\",\"request_id\":%u,\"reason\":\"normal-selected-VALID-first-frame-required\"}",request.id);return;
 }
#endif
 if(!drainTelemetry())return;const auto drops_before=telemetry.dropped();
 if(!telemetry.tryLine("{\"type\":\"async_display_begin\",\"request_id\":%u,\"source\":\"%s\",\"build_identity\":\"%s\",\"scene\":\"async-amber002\",\"kernel\":\"frozen-Engine002-current-M-not-Amber003\",\"samples\":%u,\"warmup\":0,\"contexts_per_job\":%u,\"private_seed\":1095582290,\"preset\":%u,\"palette\":%u,\"x\":%.6f,\"y\":%.6f,\"horizon_override_row\":%d,\"strip_rows\":16,\"prepare_before_wait\":true,\"raster\":\"serial-owner-core1\",\"producer_core\":0,\"transport\":\"%s\",\"sample_storage_bytes\":%u,\"additional_sample_array\":false,\"clock\":\"esp_timer_get_time-us\",\"interval_scope\":\"owner-cycle;display-final-wait-interval-separate\",\"phase_scope\":\"overlapping;do-not-sum;no-projection-CPU-timer\",\"revision_scope\":\"per-job-fixed-controls\"}",
 request.id,VISIONS_SOURCE_SHA,kBuildIdentity,request.presents,request.steps,app->preset(),app->paletteIndex(),app->parameters().x,app->parameters().y,app->horizonRow(),stream_transport?"stream":"window",unsigned(sizeof(samples)))||!drainTelemetry())return;
 cancelGestures();
 struct ClockReset {~ClockReset(){cancelGestures();accumulator_us=0;previous_loop_us=esp_timer_get_time();last_present_us=0;}} clock_reset;
 ad::Hooks hooks;
 hooks.drain=[](void*){return sink.wait()&&stream_sink.wait()&&drainTelemetry();};
 hooks.allocate_back=[](void*,size_t bytes)->void*{return heap_caps_malloc(bytes,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);};
 hooks.free_back=[](void*,void* memory){heap_caps_free(memory);};
 hooks.observe=[](void*,ad::Stage phase){
  return telemetry.tryLine("{\"type\":\"async_display_resource\",\"request_id\":%u,\"phase\":\"%s\",\"free_internal8\":%u,\"largest_internal8\":%u,\"minimum_internal8\":%u,\"owner_stack_hwm_bytes\":%u,\"rx_pending_bytes\":%u,\"rtos_reclamation\":\"not-proven\"}",request_id,ad::stageName(phase),heapFree(),heapLargest(),unsigned(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),unsigned(uxTaskGetStackHighWaterMark(nullptr)),unsigned(Serial.available()))&&drainTelemetry();
 };
 hooks.sample=[](void*,unsigned i,const ad::Metric& metric){
  if(i>=kBenchMax)return false;const auto& f=metric.frame;const auto& p=f.pipeline;
  const uint64_t bounded[]={metric.queue_us,metric.advance_outside_present_us,metric.owner_cycle_us,metric.display_interval_us,p.raster_us,p.submit_us,p.wait_us,p.present_us,p.main_render_us,p.prepare_us,p.transfer_ownership_us,p.completion_observed_us,f.presented_sequence,f.prepared_sequence,f.presented_revision,f.prepared_revision};
  for(auto value:bounded)if(value>UINT32_MAX)return false;
  // FIELDWISE borrowed Sample, a distinct schema: serial-only/overlay-free
  // fields store explicit metadata, never labelled projection/worker CPU time.
  samples[i]={uint32_t(metric.queue_us),uint32_t(p.raster_us),uint32_t(metric.advance_outside_present_us),uint32_t(p.submit_us),uint32_t(p.wait_us),uint32_t(p.present_us),uint32_t(metric.owner_cycle_us),uint32_t(p.main_render_us),uint32_t(f.presented_sequence),uint32_t(f.prepared_sequence),f.presented_scene_frame,heapFree(),heapLargest(),uint32_t(f.prepared_revision),f.prepared_scene_frame,uint32_t(metric.display_interval_us),uint32_t(p.transfer_ownership_us),uint32_t(p.completion_observed_us),p.generated_pixels,p.transmitted_pixels,p.submissions,uint32_t(f.presented_revision),uint32_t(p.prepare_us)};
  return true;
 };
 hooks.yield_frame=[](void*){delay(1);};hooks.idle_grace=[](void*){delay(20);};
 hooks.invalidate=[](void*){invalidateDisplay();cancelGestures();accumulator_us=0;previous_loop_us=esp_timer_get_time();last_present_us=0;};
 auto& selected_sink=stream_transport?static_cast<display::Sink&>(stream_sink):static_cast<display::Sink&>(sink);
 const auto result=ad::run(*app,arena_memory,arena_capacity,compute_enabled?static_cast<ComputeExecutor*>(&parallel_rows):nullptr,async_display_session,selected_sink,strips[0],strips[1],kWidth*kMaxRows,request,hooks,{display::esp32Micros,nullptr});
 const unsigned rx_after_loan=Serial.available();
 if(result.released&&!result.restored){ready=false;failure_reason="Async display synchronous restoration failed";}
 // Rows emit only after stop/free/restore, or the explicit quarantine outcome.
 for(unsigned i=0;i<result.recorded;++i){const auto& s=samples[i];
  if(!telemetry.tryLine("{\"type\":\"async_display_sample\",\"request_id\":%u,\"i\":%u,\"queue_us\":%u,\"raster_us\":%u,\"advance_outside_present_us\":%u,\"submit_us\":%u,\"dma_wait_us\":%u,\"present_us\":%u,\"owner_cycle_us\":%u,\"owner_render_us\":%u,\"presented_sequence\":%u,\"prepared_sequence\":%u,\"presented_frame\":%u,\"prepared_frame\":%u,\"presented_revision\":%u,\"prepared_revision\":%u,\"prepared_valid\":%s,\"display_interval_us\":%u,\"submitted_contexts\":%u,\"heap_free\":%u,\"largest_block\":%u,\"transfer_ownership_us\":%u,\"completion_observed_us\":%u,\"generated_pixels\":%u,\"transmitted_pixels\":%u,\"submissions\":%u,\"prepare_us\":%u}",
   request.id,i,s.simulation,s.raster,s.compose,s.submit,s.wait,s.present,s.interval,s.main_render,s.worker_render,s.join,s.service_gap,s.service,s.skipped_tiles,s.steps,s.join?"true":"false",s.compare,request.steps,s.free_heap,s.largest_block,s.transfer_ownership,s.completion_observed,s.generated_pixels,s.transmitted_pixels,s.submissions,s.prepare)||!drainTelemetry())return;
 }
 const unsigned rx_pending=Serial.available();const bool passed=result.pass&&rx_after_loan==0&&rx_pending==0&&telemetry.dropped()==drops_before;
 if(!telemetry.tryLine("{\"type\":\"async_display_end\",\"request_id\":%u,\"pass\":%s,\"outcome\":\"%s\",\"displayed\":%u,\"recorded\":%u,\"queued\":%u,\"contexts_per_job\":%u,\"released\":%s,\"back_allocated\":%s,\"started\":%s,\"stopped\":%s,\"restored\":%s,\"arena_quarantined\":%s,\"metadata_ok\":%s,\"observations_ok\":%s,\"job_info_valid\":%s,\"accepted_jobs\":%llu,\"completed_jobs\":%llu,\"completed_contexts\":%llu,\"promoted_jobs\":%llu,\"sync_errors\":%u,\"producer_stack_hwm_bytes\":%u,\"last_displayed_sequence\":%llu,\"last_displayed_frame\":%u,\"last_displayed_revision\":%llu,\"final_prepared_sequence\":%llu,\"final_prepared_frame\":%u,\"final_unshown_verified\":%s,\"prepared_scope\":\"last-promoted-front\",\"saved_scene\":\"%s\",\"restored_step\":%u,\"history\":\"restart-frame0-force-horizon-refresh\",\"telemetry_drops_before\":%u,\"telemetry_drops_end\":%u,\"rx_after_loan\":%u,\"rx_pending_bytes\":%u,\"rtos_reclamation\":\"not-proven\"}",
  request.id,passed?"true":"false",result.outcome,result.displayed,result.recorded,result.queued,request.steps,result.released?"true":"false",result.back_allocated?"true":"false",result.started?"true":"false",result.stopped?"true":"false",result.restored?"true":"false",result.arena_quarantined?"true":"false",result.metadata_ok?"true":"false",result.observations_ok?"true":"false",result.job_info_valid?"true":"false",static_cast<unsigned long long>(result.actor.accepted_jobs),static_cast<unsigned long long>(result.actor.completed_jobs),static_cast<unsigned long long>(result.actor.completed_contexts),static_cast<unsigned long long>(result.actor.promoted_jobs),result.actor.sync_errors,unsigned(result.actor.worker_stack_hwm_bytes),static_cast<unsigned long long>(result.last_displayed_sequence),result.last_displayed_frame,static_cast<unsigned long long>(result.last_displayed_revision),static_cast<unsigned long long>(result.final_prepared_sequence),result.final_prepared_frame,result.pass?"true":"false",result.saved.scene,app?app->frame():0,drops_before,telemetry.dropped(),rx_after_loan,rx_pending)||!drainTelemetry())return;
 status();drainTelemetry();
}

#endif
void commandLine(std::string_view text,FrameStatus* reply=nullptr) {
  draining_status=false;
#if defined(VISIONS_ASYNC_DISPLAY_EXPERIMENT)
  visions::async_display::Request display_request;bool display_recognized=false;
  const bool valid_display=visions::async_display::parse(text,display_request,display_recognized);
  if(display_recognized){
    if(!valid_display){telemetry.line("{\"type\":\"error\",\"message\":\"expected @ID asyncdisplay COUNT1..128 N1|4\"}");return;}
    request_id=display_request.id;runAsyncDisplay(display_request);return;
  }
#endif

#if defined(VISIONS_ASYNC_ADMISSION_EXPERIMENT)
  uint32_t probe_request=0;bool probe_recognized=false;
  const bool valid_probe=visions::async_admission::parse(text,probe_request,probe_recognized);
  if(probe_recognized){
    if(!valid_probe){telemetry.line("{\"type\":\"error\",\"message\":\"expected @ID asyncprobe 1\"}");return;}
    request_id=probe_request;runAsyncAdmission();return;
  }
#endif
#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)
  if(text=="upload 1"){startSerialOta();return;}
  if(text=="reboot 1"){
    if(bench!=BenchState::Idle){telemetry.line("{\"type\":\"busy\",\"message\":\"benchmark active\"}");return;}
    if(!drainTelemetry())return;
    Serial.flush();delay(20);ESP.restart();return;
  }
#endif
  Command parsed;const char* error=nullptr;request_id=0;
  if(!parseCommand(text,parsed,error)){telemetry.line("{\"type\":\"error\",\"message\":\"%s\"}",error);return;}
  request_id=parsed.request_id;const auto value=parsed.value;
  auto frameReply=[&](){
    // Only the final request in an interactive RX burst can move. No
    // later command can change request_id or overtake this reply.
    if(reply && !Serial.available() && ready && app && app->scene() &&
       bench==BenchState::Idle && !stream_transport &&
       pipeline.config().mode==display::Mode::Strips && pipeline.config().strip_rows==16)
      reply->pending=true;
    else status();
  };
  if(parsed.kind==CommandKind::Status){frameReply();return;}
  if(parsed.kind==CommandKind::Help){
#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)
    telemetry.line("{\"type\":\"help\",\"request_id\":%u,\"commands\":\"status | scene ID | preset 0..2 | palette 0..7 | params X Y | horizon auto|32..144 | pause 0/1 | hud 0/1 | reset | next | previous | cap 0..60 | pipeline 1/4/8/16 | prepare 0/1 | parallel 0/1 | compute 0/1 | model default/q15/float/maccormack/first-order | transport window/stream | damage 0/1 | batch 0/1 | benchsteps 1..4 | bench 1..128 | trace 1..128 | kernels 3..101 | stop | upload 1 | reboot 1\"}",request_id);return;
#else
    telemetry.line("{\"type\":\"help\",\"request_id\":%u,\"commands\":\"status | scene ID | preset 0..2 | palette 0..7 | params X Y | horizon auto|32..144 | pause 0/1 | hud 0/1 | reset | next | previous | cap 0..60 | pipeline 1/4/8/16 | prepare 0/1 | parallel 0/1 | compute 0/1 | model default/q15/float/maccormack/first-order | transport window/stream | damage 0/1 | batch 0/1 | benchsteps 1..4 | bench 1..128 | trace 1..128 | kernels 3..101 | stop\"}",request_id);return;
#endif
  }
  if(parsed.kind==CommandKind::Stop){
    if(bench!=BenchState::Idle){bench=BenchState::Idle;if(app)app->setPaused(bench_previous_pause);cancelGestures();accumulator_us=0;previous_loop_us=esp_timer_get_time();}
    telemetry.line("{\"type\":\"stopped\",\"request_id\":%u}",request_id);return;
  }
  if(!ready||!app||!app->scene()){
    telemetry.line("{\"type\":\"error\",\"request_id\":%u,\"message\":\"application unavailable; inspect status and restart\"}",request_id);return;
  }
  if(bench!=BenchState::Idle){telemetry.line("{\"type\":\"busy\",\"request_id\":%u,\"message\":\"benchmark active; use stop\"}",request_id);return;}
  switch(parsed.kind) {
    case CommandKind::Scene: {
      const int index=findScene(parsed.scene);
      if(index<0){telemetry.line("{\"type\":\"error\",\"message\":\"unknown scene\"}");return;}
      if(!select(static_cast<size_t>(index),0))return;break;
    }
    case CommandKind::Preset:if(!select(app->index(),value,app->seed(),app->model()))return;break;
    // Apply immediately, then share the same DMA formatting window as status.
    case CommandKind::Palette:app->setPalette(value);frameReply();return;
    case CommandKind::Parameters:app->setParameters(parsed.x,parsed.y);frameReply();return;
    case CommandKind::Horizon:
      if(!app->setHorizonRow(value?static_cast<int>(value):-1)){
        telemetry.line("{\"type\":\"error\",\"request_id\":%u,\"message\":\"horizon must be auto or a row from 32 through 144\"}",request_id);return;
      }
      invalidateDisplay();
      break;
    case CommandKind::Cap:cap_fps=value;frameReply();return;
    case CommandKind::Batch:batch_updates=value!=0;frameReply();return;
    case CommandKind::BenchSteps:bench_steps=value;frameReply();return;
    case CommandKind::Prepare: {
      // The benchmark gate above rejects this command while a cohort is active.
      // Configuration changes occur between fully drained frames.
      auto config=pipeline.config();config.prepare_before_wait=value!=0;
      if(!pipeline.configure(config,strips[0],strips[1],kWidth*kMaxRows)){
        telemetry.line("{\"type\":\"error\",\"request_id\":%u,\"message\":\"prepare configuration rejected\"}",request_id);return;
      }
      invalidateDisplay();break;
    }
    case CommandKind::Pipeline:
      if(damage_enabled&&value==1){telemetry.line("{\"type\":\"error\",\"message\":\"disable damage before selecting blocking scanline\"}");return;}
      if(!configurePipeline(value,damage_enabled))return;break;
    case CommandKind::Parallel:
      if(value&&!parallel_rows.ready()&&!parallel_rows.begin()){telemetry.line("{\"type\":\"error\",\"message\":\"worker allocation failed; serial retained\"}");return;}
      parallel=value==1;break;
    case CommandKind::Model: {
      const bool chemistry=std::strcmp(app->scene()->info().id,"morphogen")==0;
      const bool fluid=std::strcmp(app->scene()->info().id,"fluid")==0;
      if((!chemistry&&!fluid)||((value==1||value==3)&&!chemistry)||((value==2||value==4)&&!fluid)){
        telemetry.line("{\"type\":\"error\",\"message\":\"numerical model unavailable for selected scene\"}");return;
      }
      const auto params=app->parameters();
      const auto model=value==1?SceneModel::Float:value==2?SceneModel::FirstOrder:SceneModel::Default;
      if(!select(app->index(),app->preset(),app->seed(),model))return;
      app->setParameters(params.x,params.y);break;
    }
    case CommandKind::Compute:
      if(value&&!parallel_rows.ready()&&!parallel_rows.begin()){telemetry.line("{\"type\":\"error\",\"message\":\"worker allocation failed; serial simulation retained\"}");return;}
      compute_enabled=value==1;app->setComputeExecutor(compute_enabled?&parallel_rows:nullptr);break;
    case CommandKind::Transport:
      if(value&&damage_enabled){telemetry.line("{\"type\":\"error\",\"message\":\"stream transport requires damage 0\"}");return;}
      stream_transport=value==1;invalidateDisplay();break;
    case CommandKind::Damage:
      if(value&&(stream_transport||pipeline.config().strip_rows==1)){telemetry.line("{\"type\":\"error\",\"message\":\"damage requires window transport and strip rows 4, 8 or 16\"}");return;}
      if(!configurePipeline(pipeline.config().strip_rows,value!=0))return;damage_enabled=value!=0;break;
    case CommandKind::Bench:startBench(value);return;
    case CommandKind::Trace:startBench(value,true);return;
    case CommandKind::Kernels:runKernels(value);return;
    case CommandKind::Hud:app->setHud(value!=0);frameReply();return;
    case CommandKind::Pause:app->setPaused(value!=0);frameReply();return;
    case CommandKind::Reset:if(!select(app->index(),app->preset(),app->seed(),app->model()))return;break;
    case CommandKind::Next:if(!select((app->index()+1)%sceneCount(),0))return;break;
    case CommandKind::Previous:if(!select((app->index()+sceneCount()-1)%sceneCount(),0))return;break;
    case CommandKind::Help:case CommandKind::Status:case CommandKind::Stop:break;
  }
  status();
}
void serialInput(FrameStatus* reply=nullptr) {
#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)
  if(serial_ota_mode)return;
#endif
  unsigned budget=128;
  while(budget--&&Serial.available()) {
    const char c=static_cast<char>(Serial.read());
    if(c=='\r')continue;
    if(c=='\n') {
      if(bench!=BenchState::Idle&&(command_size||command_overflow||command_invalid))++bench_external_commands;
      if(command_overflow)telemetry.line("{\"type\":\"error\",\"message\":\"command too long\"}");
      else if(command_invalid)telemetry.line("{\"type\":\"error\",\"message\":\"command must be printable ASCII\"}");
      else if(command_size)commandLine(std::string_view(command,command_size),reply);
      command_size=0;command_overflow=false;command_invalid=false;
      if(reply && reply->pending)break;
#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)
      if(serial_ota_mode)break;
#endif
    }else if((static_cast<unsigned char>(c)<32&&c!='\t')||static_cast<unsigned char>(c)>126)command_invalid=true;
    else if(command_size<sizeof(command)-1)command[command_size++]=c;
    else command_overflow=true;
  }
}
void dumpBench() {
  if(bench==BenchState::Dump&&!bench_hash_ready) {
    // A complete software image oracle, computed after all timed work and DMA
    // ownership has ended. Reuse one strip; this is not a physical LCD capture.
    const auto context=app->renderContext();bench_frame_hash=14695981039346656037ull;
    for(int y=0;y<kHeight;++y) {
      app->scene()->renderSpan(0,y,kWidth,strips[0],context);
      app->overlaySpan(0,y,kWidth,strips[0]);
      bench_frame_hash=hashBytes(strips[0],kWidth*sizeof(uint16_t),bench_frame_hash);
      if((y&7)==7)service(nullptr);
    }
    bench_hash_ready=true;
  }
  if(bench==BenchState::Dump&&bench_dump<bench_count) {
    const auto& s=samples[bench_dump];
    if(telemetry.tryLine("{\"type\":\"sample\",\"request_id\":%u,\"i\":%u,\"sim_us\":%u,\"raster_us\":%u,\"compose_us\":%u,\"submit_us\":%u,\"wait_us\":%u,\"present_us\":%u,\"interval_us\":%u,\"main_render_us\":%u,\"worker_render_us\":%u,\"join_us\":%u,\"service_gap_us\":%u,\"heap_free\":%u,\"largest_block\":%u,\"steps\":%u,\"service_us\":%u,\"compare_us\":%u,\"transfer_ownership_us\":%u,\"completion_observed_us\":%u,\"generated_pixels\":%u,\"transmitted_pixels\":%u,\"submissions\":%u,\"skipped_tiles\":%u,\"prepare_us\":%u}",
      bench_request_id,bench_dump,s.simulation,s.raster,s.compose,s.submit,s.wait,s.present,s.interval,s.main_render,s.worker_render,s.join,s.service_gap,s.free_heap,s.largest_block,s.steps,
      s.service,s.compare,s.transfer_ownership,s.completion_observed,s.generated_pixels,s.transmitted_pixels,s.submissions,s.skipped_tiles,s.prepare))++bench_dump;
  }
  if(bench==BenchState::Dump&&bench_dump==bench_count)bench=BenchState::Finish;
  if(bench==BenchState::Finish&&telemetry.free()>3400) {
      bool queued=false;
      if(bench_trace) {
        queued=telemetry.tryLine("{\"type\":\"trace_end\",\"request_id\":%u,\"samples\":%u,\"state_hash\":\"%016llx\",\"frame_hash\":\"%016llx\",\"frame_hash_scope\":\"post-window-software-raster\",\"telemetry_drops\":%u,\"external_commands\":%u,\"cpu_sampler\":%s,\"cpu_begin\":[%u,%u,%u,%u],\"cpu_end\":[%u,%u,%u,%u],\"simulation\":\"interactive-accumulator\",\"batch_updates\":%s,\"bench_steps\":%u,\"app_step_collect_begin\":%u,\"app_step_end\":%u,\"dropped_steps_collect_begin\":%u,\"dropped_steps_end\":%u,\"clamped_simulation_us_collect_begin\":%llu,\"clamped_simulation_us_end\":%llu,\"accumulator_us_collect_begin\":%llu,\"accumulator_us_end\":%llu}",
          bench_request_id,bench_count,static_cast<unsigned long long>(app->scene()->stateHash()),static_cast<unsigned long long>(bench_frame_hash),telemetry.dropped(),bench_external_commands,cpu_sampler?"true":"false",
          bench_cpu_begin.total[0],bench_cpu_begin.busy[0],bench_cpu_begin.total[1],bench_cpu_begin.busy[1],
          bench_cpu_end.total[0],bench_cpu_end.busy[0],bench_cpu_end.total[1],bench_cpu_end.busy[1],batch_updates?"true":"false",bench_steps,
          trace_app_step_collect_begin,app->frame(),trace_dropped_collect_begin,dropped_steps,
          static_cast<unsigned long long>(trace_clamped_collect_begin),static_cast<unsigned long long>(clamped_simulation_us),
          static_cast<unsigned long long>(trace_accumulator_collect_begin),static_cast<unsigned long long>(accumulator_us));
      } else {
        queued=telemetry.tryLine("{\"type\":\"bench_end\",\"request_id\":%u,\"samples\":%u,\"state_hash\":\"%016llx\",\"frame_hash\":\"%016llx\",\"frame_hash_scope\":\"post-window-software-raster\",\"telemetry_drops\":%u,\"external_commands\":%u,\"cpu_sampler\":%s,\"cpu_begin\":[%u,%u,%u,%u],\"cpu_end\":[%u,%u,%u,%u],\"batch_updates\":%s,\"bench_steps\":%u,\"steps_per_present\":%u,\"app_step_end\":%u}",
          bench_request_id,bench_count,static_cast<unsigned long long>(app->scene()->stateHash()),static_cast<unsigned long long>(bench_frame_hash),telemetry.dropped(),bench_external_commands,cpu_sampler?"true":"false",
          bench_cpu_begin.total[0],bench_cpu_begin.busy[0],bench_cpu_begin.total[1],bench_cpu_begin.busy[1],
          bench_cpu_end.total[0],bench_cpu_end.busy[0],bench_cpu_end.total[1],bench_cpu_end.busy[1],batch_updates?"true":"false",bench_steps,bench_steps,app->frame());
      }
    if(!queued)return;
    // Bound the complete end+status burst before admitting it. Idle is restored
    // before service can transmit bench_end, preserving legacy host readiness.
    bench=BenchState::Idle;app->setPaused(bench_previous_pause);cancelGestures();accumulator_us=0;previous_loop_us=esp_timer_get_time();request_id=bench_request_id;status();
  }
}
} // namespace

void setup() {
  Serial.setTxBufferSize(0);Serial.begin(115200);pinMode(0,INPUT_PULLUP);
  pinMode(21,OUTPUT);digitalWrite(21,LOW);
  if(!lcd.init()){
    failure_reason="LCD initialization failed";
    telemetry.line("{\"type\":\"error\",\"message\":\"LCD initialization failed\"}");
#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)
    rejectPendingOta("LCD initialization failed");
#endif
    return;
  }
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
#if defined(VISIONS_AMBER003_BOOT_SELF_TEST)
#if !defined(VISIONS_AMBER003_EXPERIMENT)
#error "Amber003 boot smoke requires the experimental aliases"
#endif
  const int initial=findScene("amber003-worker");
#else
  const int initial=findScene("gate");
#endif
  if(!select(initial>=0?static_cast<size_t>(initial):0,0)){fail("Initial scene failed");return;}
#if defined(VISIONS_AMBER003_BOOT_SELF_TEST)
  if(initial<0||!app->scene()->supportsParallelUpdate()||!parallel_rows.begin()){
    fail("Amber003 compute smoke initialization failed");return;
  }
  compute_enabled=true;app->setComputeExecutor(&parallel_rows);app->setHud(false);
  app->step(); // Synchronous compute path finishes before ready/first LCD frame.
  if(!app->healthy()||app->frame()!=1){fail("Amber003 compute smoke update failed");return;}
#else
  app->setHud(true);
#endif
  ready=true;previous_loop_us=esp_timer_get_time();
#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)
  telemetry.line("{\"type\":\"build_marker\",\"value\":\"%s\"}",kFirmwareBuildMarker);
#endif
  status();
}
void loop() {
  if(!(bench_trace&&bench==BenchState::Collect))telemetry.service();
#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)
  if(serial_ota_mode){
    const auto result=serial_ota.poll();
    if(result==board::SerialOtaReceiver::Result::RestartReady){
      Serial.flush();delay(100);ESP.restart();return;
    }
    if(result==board::SerialOtaReceiver::Result::Aborted||
       result==board::SerialOtaReceiver::Result::Error){
      const bool aborted=result==board::SerialOtaReceiver::Result::Aborted;
      serial_ota.stop();serial_ota_mode=false;
      if(app)app->setPaused(serial_ota_previous_pause);
      cancelGestures();accumulator_us=0;previous_loop_us=esp_timer_get_time();
      telemetry.line("{\"type\":\"ota_session\",\"state\":\"%s\",\"boot_selection_changed\":false}",aborted?"aborted":"error");
      status();
    }
    delay(1);return;
  }
#endif
  if(telemetry.empty())draining_status=false;
  FrameStatus reply;
  serialInput(&reply);
#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)
  if(serial_ota_mode){delay(1);return;}
#endif
  if(!ready||!app||!app->scene()){delay(5);return;}
  if(bench==BenchState::Dump||bench==BenchState::Finish){dumpBench();delay(1);return;}
  pollTouch();
  // Acknowledge the serial state before a queued gesture can change it.
  if(input_tail!=input_head)reply.flush();
  while(input_tail!=input_head) {
    const auto input=input_queue[input_tail];input_tail=(input_tail+1)%24;
    if(bench==BenchState::Idle) {
      touch_event_delay_ms_max=std::max(touch_event_delay_ms_max,static_cast<uint32_t>(millis()-input.time_ms));
      const auto generation=app->generation();const uint64_t began=esp_timer_get_time();
      app->input(input);
      if(app->generation()!=generation) {
        transition_us=static_cast<uint32_t>(esp_timer_get_time()-began);accumulator_us=0;previous_loop_us=esp_timer_get_time();invalidateDisplay();cancelGestures();
      }
      if(!app->scene()){fail("Touch scene transition failed");return;}
    }
  }
  static bool boot_raw=false,boot_stable=false;static uint32_t boot_changed_ms=0;
  const bool boot=digitalRead(0)==LOW;
  if(boot!=boot_raw){boot_raw=boot;boot_changed_ms=millis();}
  if(boot_stable!=boot_raw&&millis()-boot_changed_ms>=30){boot_stable=boot_raw;if(boot_stable&&bench==BenchState::Idle)app->action(Action::Hud);}
  const uint64_t now=esp_timer_get_time();
  const uint64_t elapsed=now-previous_loop_us;previous_loop_us=now;
  const bool ordinary_updates=bench==BenchState::Idle||bench_trace;
  if(ordinary_updates){accumulator_us+=std::min<uint64_t>(elapsed,100000);if(elapsed>100000)clamped_simulation_us+=elapsed-100000;}
  if(cap_fps&&now-last_present_us<1000000u/cap_fps){delay(1);return;}
  const uint64_t sim_start=esp_timer_get_time();unsigned steps=0;
  if(!ordinary_updates){
    steps=bench_steps;
    if(batch_updates)app->stepBatch(steps);
    else for(unsigned i=0;i<steps;++i)app->step();
  }
  else {
    while(accumulator_us>=16667&&steps<4){accumulator_us-=16667;++steps;}
    const bool drain_tx=draining_status && steps && compute_enabled && bench==BenchState::Idle && !telemetry.empty();
    if(drain_tx)parallel_rows.setComputeService({[](void*){telemetry.service();},nullptr});
    if(batch_updates)app->stepBatch(steps);
    else for(unsigned i=0;i<steps;++i)app->step();
    if(drain_tx)parallel_rows.setComputeService({});
    if(accumulator_us>=16667){dropped_steps+=static_cast<uint32_t>(accumulator_us/16667);accumulator_us%=16667;}
  }
  const uint32_t sim_us=static_cast<uint32_t>(esp_timer_get_time()-sim_start);
  display::RowExecutor& rows=parallel?static_cast<display::RowExecutor&>(parallel_rows):static_cast<display::RowExecutor&>(serial_rows);
  display::Sink& selected_sink=stream_transport?static_cast<display::Sink&>(stream_sink):static_cast<display::Sink&>(sink);
  const auto damage=damage_enabled?presentation_damage.prepare(*app):PresentationDamage::List{};
  if(!pipeline.present(*app->scene(),app->renderContext(),selected_sink,rows,last_stats,{display::esp32Micros,nullptr},&overlay,{service,&reply},damage.rectangles,damage.count)) {
    fail("Display submission failed");return;
  }
#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)
  if(!first_frame_presented){first_frame_presented=true;confirmPendingOtaAfterFrame();}
#endif
  if(damage_enabled)presentation_damage.commit();
  const uint64_t completed=esp_timer_get_time();
  uint64_t excluded_uart_pause_us=0;
  if(bench==BenchState::Warmup) {
    if(--bench_warmup==0){
      const uint64_t barrier_start=esp_timer_get_time();
      if(!drainTelemetry()){bench=BenchState::Idle;app->setPaused(bench_previous_pause);fail("Benchmark UART completion barrier failed");return;}
      const uint64_t barrier_end=esp_timer_get_time();
      if(bench_trace) {
        // Preserve the last warmup's work in normal elapsed time. Shifting
        // anchors by only the UART pause avoids deleting that work or counting
        // header transmission as simulated time. The remainder is untouched.
        excluded_uart_pause_us=barrier_end-barrier_start;
        previous_loop_us+=excluded_uart_pause_us;
        trace_app_step_collect_begin=app->frame();
        trace_dropped_collect_begin=dropped_steps;
        trace_clamped_collect_begin=clamped_simulation_us;
        trace_accumulator_collect_begin=accumulator_us;
      }
      bench=BenchState::Collect;bench_previous_us=barrier_end;bench_cpu_begin=board::cpuTicks();
    }
  } else if(bench==BenchState::Collect) {
    auto& s=samples[bench_count++];
    s={sim_us,static_cast<uint32_t>(last_stats.raster_us),static_cast<uint32_t>(last_stats.compose_us),static_cast<uint32_t>(last_stats.submit_us),
      static_cast<uint32_t>(last_stats.wait_us),static_cast<uint32_t>(last_stats.present_us),static_cast<uint32_t>(completed-bench_previous_us),
      static_cast<uint32_t>(last_stats.main_render_us),static_cast<uint32_t>(last_stats.worker_render_us),static_cast<uint32_t>(last_stats.worker_join_us),
      static_cast<uint32_t>(last_stats.max_service_gap_us),heapFree(),heapLargest(),steps,
      static_cast<uint32_t>(last_stats.service_us),static_cast<uint32_t>(last_stats.compare_us),static_cast<uint32_t>(last_stats.transfer_ownership_us),static_cast<uint32_t>(last_stats.completion_observed_us),
      last_stats.generated_pixels,last_stats.transmitted_pixels,last_stats.submissions,last_stats.skipped_tiles,static_cast<uint32_t>(last_stats.prepare_us)};
    bench_previous_us=completed;if(bench_count==bench_requested){bench_cpu_end=board::cpuTicks();bench=BenchState::Dump;}
  }
  last_present_us=now+excluded_uart_pause_us;
  delay(1); // Give idle/watchdog and input tasks explicit scheduling opportunities.
}
