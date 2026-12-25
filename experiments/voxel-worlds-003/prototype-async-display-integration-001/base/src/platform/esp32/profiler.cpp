#include "profiler.h"
#include <Arduino.h>
#include <atomic>
#include <esp_freertos_hooks.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
namespace visions::board {
namespace {
static_assert(ATOMIC_INT_LOCK_FREE==2,"Tick sampler requires lock-free 32-bit atomics");
struct Counters {std::atomic<uint32_t> generation{0},total{0},busy{0};};
Counters counters[2];TaskHandle_t idle[2]={nullptr,nullptr};
void IRAM_ATTR tick(unsigned core) {
  auto& c=counters[core];c.generation.fetch_add(1,std::memory_order_acq_rel);
  c.total.fetch_add(1,std::memory_order_relaxed);
  if(xTaskGetCurrentTaskHandle()!=idle[core])c.busy.fetch_add(1,std::memory_order_relaxed);
  c.generation.fetch_add(1,std::memory_order_release);
}
void IRAM_ATTR tick0(){tick(0);}
void IRAM_ATTR tick1(){tick(1);}
}
bool startCpuSampler() {
  idle[0]=xTaskGetIdleTaskHandleForCPU(0);idle[1]=xTaskGetIdleTaskHandleForCPU(1);
  if(!idle[0]||!idle[1])return false;
  if(esp_register_freertos_tick_hook_for_cpu(tick0,0)!=ESP_OK)return false;
  if(esp_register_freertos_tick_hook_for_cpu(tick1,1)!=ESP_OK){esp_deregister_freertos_tick_hook_for_cpu(tick0,0);return false;}
  return true;
}
CpuTicks cpuTicks() {
  CpuTicks result{};
  for(unsigned core=0;core<2;++core) {
    const auto& c=counters[core];
    for(;;){const auto before=c.generation.load(std::memory_order_acquire);if(before&1u)continue;
      result.total[core]=c.total.load(std::memory_order_relaxed);result.busy[core]=c.busy.load(std::memory_order_relaxed);
      if(c.generation.load(std::memory_order_acquire)==before)break;
    }
  }
  return result;
}
} // namespace visions::board
