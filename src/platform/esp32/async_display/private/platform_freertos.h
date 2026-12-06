#pragma once
#include <atomic>
#include <cstddef>
#include <cstdlib>
#include <new>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#include "soc/soc_memory_types.h"
namespace async_display_kernel::double_index::platform {
using ThreadId=TaskHandle_t;
constexpr unsigned kProducerStackBytes=8192,kProducerPriority=1,kProducerCore=0,kDisplayCore=1,kWaiterCapacity=4;
inline ThreadId currentThread(){return xTaskGetCurrentTaskHandle();}
inline bool beginOnDisplayCore(){return xPortGetCoreID()==kDisplayCore;}
inline bool displayOwner(ThreadId owner){return beginOnDisplayCore()&&currentThread()==owner;}
inline bool admitStorage(const void* memory,size_t bytes){const auto* end=static_cast<const uint8_t*>(memory)+bytes-1;
  return esp_ptr_internal(memory)&&esp_ptr_internal(end)&&esp_ptr_byte_accessible(memory)&&esp_ptr_byte_accessible(end);}
inline void pause(){vTaskDelay(1);}
class Mutex {
 public:Mutex():handle_(xSemaphoreCreateMutexStatic(&storage_)){}
  Mutex(const Mutex&)=delete;Mutex& operator=(const Mutex&)=delete;
  ~Mutex(){if(handle_)vSemaphoreDelete(handle_);}bool valid()const{return handle_!=nullptr;}
  void lock(){if(xSemaphoreTake(handle_,portMAX_DELAY)!=pdTRUE)std::abort();}void unlock(){if(xSemaphoreGive(handle_)!=pdTRUE)std::abort();}
 private:StaticSemaphore_t storage_{};SemaphoreHandle_t handle_=nullptr;
};
// All registration/notification operations run under the same actor data
// mutex. Each waiter owns a binary semaphore; no notification can be lost
// between registration and blocking. Reused slots drain stale tokens first.
class Condition {
  struct Waiter {StaticSemaphore_t storage{};SemaphoreHandle_t handle=nullptr;bool waiting=false;};
 public:Condition(){for(auto& waiter:waiters_)waiter.handle=xSemaphoreCreateBinaryStatic(&waiter.storage);}
  Condition(const Condition&)=delete;Condition& operator=(const Condition&)=delete;
  ~Condition(){for(auto& waiter:waiters_){if(waiter.waiting)std::abort();if(waiter.handle)vSemaphoreDelete(waiter.handle);}}
  bool valid()const{for(const auto& w:waiters_)if(!w.handle)return false;return true;}
  template<class Lock,class Predicate>bool wait(Lock& lock,Predicate predicate){
    while(!predicate()){
      Waiter* slot=nullptr;for(auto& w:waiters_)if(!w.waiting){slot=&w;break;}
      if(!slot)return false; // bounded exhaustion is handled by actor quarantine/drain.
      while(xSemaphoreTake(slot->handle,0)==pdTRUE){}slot->waiting=true;
      lock.unlock();const bool woke=xSemaphoreTake(slot->handle,portMAX_DELAY)==pdTRUE;lock.lock();
      slot->waiting=false;if(!woke)return false;
    }return true;
  }
  void notify_all(){for(auto& waiter:waiters_)if(waiter.waiting)xSemaphoreGive(waiter.handle);}
  friend struct ConditionTestAccess;
 private:Waiter waiters_[kWaiterCapacity];
};
class Worker {
 public:using Entry=void(*)(void*);
  bool start(Entry entry,void* context){entry_=entry;context_=context;complete_.store(false,std::memory_order_relaxed);
    return xTaskCreatePinnedToCore(trampoline,"amber-producer",kProducerStackBytes,this,kProducerPriority,&handle_,kProducerCore)==pdPASS;}
  bool joinable()const{return handle_!=nullptr;}
  void join(){while(!complete_.load(std::memory_order_acquire))vTaskDelay(1);handle_=nullptr;}
  void observeStack(){stackHighWater_.store(uxTaskGetStackHighWaterMark(nullptr),std::memory_order_relaxed);}
  size_t stackHighWater()const{return stackHighWater_.load(std::memory_order_relaxed);}
 private:
  static void trampoline(void* context){
    auto* self=static_cast<Worker*>(context);const Entry entry=self->entry_;void* argument=self->context_;
    auto* const complete=&self->complete_;auto* const hwm=&self->stackHighWater_;
    entry(argument); // every callback lock/guard is destroyed before completion.
    hwm->store(uxTaskGetStackHighWaterMark(nullptr),std::memory_order_relaxed);
    complete->store(true,std::memory_order_release); // FINAL access to owner memory.
    vTaskDelete(nullptr); // RTOS owns stack/TCB; idle cleanup may happen later.
    for(;;)vTaskDelay(1); // defensive: never return from a FreeRTOS task.
  }
  Entry entry_=nullptr;void* context_=nullptr;TaskHandle_t handle_=nullptr;
  std::atomic<bool> complete_{false};std::atomic<size_t> stackHighWater_{0};
};
inline void afterJob(){vTaskDelay(1);} // permit core0 idle/watchdog service; part of real future cadence.
template<class F>bool guarded(F function){return function();} // target build disables C++ exceptions.
template<class T>T* create(){void* memory=heap_caps_aligned_alloc(alignof(T),sizeof(T),MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);return memory?new(memory)T:nullptr;}
template<class T>void destroy(T* pointer){if(pointer){pointer->~T();heap_caps_free(pointer);}}
} // namespace
