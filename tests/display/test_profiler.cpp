#include "profiler.h"
#include <esp_freertos_hooks.h>
#include <freertos/task.h>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <thread>

#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL CPU sampler source model line %d: %s\n",__LINE__,#x);std::abort();}}while(0)
namespace {
int idle_objects[2]{},worker_objects[2]{};
esp_freertos_tick_cb_t callbacks[2]={nullptr,nullptr};
int missing_idle=-1,failed_registration=-1;
unsigned registrations=0,deregistrations=0;
thread_local TaskHandle_t interrupted_task=nullptr;
}
TaskHandle_t xTaskGetIdleTaskHandleForCPU(UBaseType_t core){
  CHECK(core<2);return static_cast<int>(core)==missing_idle?nullptr:&idle_objects[core];
}
TaskHandle_t xTaskGetCurrentTaskHandle(){return interrupted_task;}
esp_err_t esp_register_freertos_tick_hook_for_cpu(esp_freertos_tick_cb_t callback,UBaseType_t core){
  CHECK(core<2);++registrations;
  if(static_cast<int>(core)==failed_registration)return 1;
  CHECK(!callbacks[core]);callbacks[core]=callback;return ESP_OK;
}
void esp_deregister_freertos_tick_hook_for_cpu(esp_freertos_tick_cb_t callback,UBaseType_t core){
  CHECK(core<2&&callbacks[core]==callback);callbacks[core]=nullptr;++deregistrations;
}
int main(){
  using namespace visions::board;
  missing_idle=0;CHECK(!startCpuSampler());CHECK(registrations==0);missing_idle=-1;
  failed_registration=0;CHECK(!startCpuSampler());CHECK(!callbacks[0]&&!callbacks[1]);
  failed_registration=1;CHECK(!startCpuSampler());CHECK(!callbacks[0]&&!callbacks[1]&&deregistrations==1);
  failed_registration=-1;CHECK(startCpuSampler());CHECK(callbacks[0]&&callbacks[1]);
  constexpr uint32_t Ticks=250000;
  std::atomic<unsigned> done{0};
  auto generate=[&](unsigned core){
    const auto callback=callbacks[core];
    for(uint32_t tick=0;tick<Ticks;++tick){
      const bool busy=core==0?tick%4!=0:tick%5!=0;
      interrupted_task=busy?static_cast<void*>(&worker_objects[core]):static_cast<void*>(&idle_objects[core]);
      callback();
    }
    done.fetch_add(1,std::memory_order_release);
  };
  std::thread first(generate,0),second(generate,1);
  CpuTicks previous{};unsigned snapshots=0;
  do{
    const auto sample=cpuTicks();
    for(unsigned core=0;core<2;++core){
      CHECK(sample.total[core]>=previous.total[core]&&sample.total[core]<=Ticks);
      CHECK(sample.busy[core]>=previous.busy[core]&&sample.busy[core]<=sample.total[core]);
    }
    previous=sample;++snapshots;
    if(snapshots%256==0)std::this_thread::yield();
  }while(done.load(std::memory_order_acquire)!=2);
  first.join();second.join();
  const auto final=cpuTicks();
  CHECK(final.total[0]==Ticks&&final.total[1]==Ticks);
  CHECK(final.busy[0]==Ticks*3/4&&final.busy[1]==Ticks*4/5);
  std::printf("PASS CPU sampler source model: registration rollback, 500000 concurrent tick calls, %u coherent snapshots, exact 75%%/80%% task attribution; physical occupancy NOT-RUN\n",snapshots);
}
