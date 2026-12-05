#include "freertos/semphr.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "mock_control.h"
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <mutex>
#include <thread>

namespace mock {
std::atomic<bool> fail_semaphore{false},fail_task{false},dma_capable{true};
std::atomic<unsigned> live_tasks{0},live_semaphores{0},notifications{0};
}
struct MockSemaphore {std::mutex mutex;std::condition_variable cv;bool value=false;};
struct MockTask {
  std::mutex mutex;std::condition_variable cv;
  std::thread thread;uint32_t notifications=0;bool deleted=false;unsigned stack=0;
};
namespace {thread_local MockTask* self_task=nullptr;}
SemaphoreHandle_t xSemaphoreCreateBinary(){
  if(mock::fail_semaphore.exchange(false))return nullptr;
  auto* s=new MockSemaphore;++mock::live_semaphores;return s;
}
BaseType_t xSemaphoreTake(SemaphoreHandle_t s,TickType_t ticks){
  std::unique_lock<std::mutex> lock(s->mutex);
  if(ticks==portMAX_DELAY)s->cv.wait(lock,[&]{return s->value;});
  else if(!s->cv.wait_for(lock,std::chrono::milliseconds(ticks),[&]{return s->value;}))return pdFALSE;
  s->value=false;return pdTRUE;
}
BaseType_t xSemaphoreGive(SemaphoreHandle_t s){
  {std::lock_guard<std::mutex> lock(s->mutex);s->value=true;}
  s->cv.notify_one();return pdTRUE;
}
void vSemaphoreDelete(SemaphoreHandle_t s){delete s;--mock::live_semaphores;}
BaseType_t xTaskCreatePinnedToCore(void(*fn)(void*),const char*,unsigned stack,void* arg,unsigned,
                                  TaskHandle_t* output,int){
  if(mock::fail_task.exchange(false)){*output=nullptr;return pdFAIL;}
  auto* t=new MockTask;t->stack=stack;
  try{t->thread=std::thread([t,fn,arg]{self_task=t;fn(arg);self_task=nullptr;});}
  catch(...){delete t;*output=nullptr;return pdFAIL;}
  *output=t;++mock::live_tasks;return pdPASS;
}
void xTaskNotifyGive(TaskHandle_t t){
  {std::lock_guard<std::mutex> lock(t->mutex);++t->notifications;}
  ++mock::notifications;t->cv.notify_one();
}
uint32_t ulTaskNotifyTake(BaseType_t clear,TickType_t){
  auto* t=self_task;if(!t)std::abort();
  std::unique_lock<std::mutex> lock(t->mutex);t->cv.wait(lock,[&]{return t->notifications!=0;});
  const uint32_t n=t->notifications;if(clear)t->notifications=0;else --t->notifications;return n;
}
void vTaskSuspend(TaskHandle_t t){
  if(!t)t=self_task;
  if(!t)std::abort();
  std::unique_lock<std::mutex> lock(t->mutex);t->cv.wait(lock,[&]{return t->deleted;});
}
void vTaskDelete(TaskHandle_t t){
  if(!t||t==self_task)std::abort();
  {std::lock_guard<std::mutex> lock(t->mutex);t->deleted=true;}
  t->cv.notify_all();t->thread.join();delete t;--mock::live_tasks;
}
UBaseType_t uxTaskGetStackHighWaterMark(TaskHandle_t t){return t?t->stack-512:0;}
int64_t esp_timer_get_time(){return std::chrono::duration_cast<std::chrono::microseconds>(
  std::chrono::steady_clock::now().time_since_epoch()).count();}
