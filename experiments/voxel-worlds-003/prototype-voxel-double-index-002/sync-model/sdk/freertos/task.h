#pragma once
#include "FreeRTOS.h"
namespace mock_rtos {
struct Deleted {};
struct Task {std::thread thread;std::mutex mutex;std::condition_variable changed;bool deleteEntered=false,allowCleanup=false;};
inline thread_local Task* current=nullptr;
inline Task* last=nullptr;inline bool failStart=false,completeBeforeReturn=false;
inline unsigned requestedStack=0,requestedCore=99,requestedPriority=99;
constexpr unsigned hwmSentinel=0xb7e3; // test sentinel, never a measured stack value.
inline void cleanup(Task* task){{std::lock_guard<std::mutex> lock(task->mutex);task->allowCleanup=true;task->changed.notify_all();}task->thread.join();delete task;last=nullptr;}
}
using TaskFunction_t=void(*)(void*);
inline BaseType_t xTaskCreatePinnedToCore(TaskFunction_t function,const char*,uint32_t stack,void* argument,unsigned priority,TaskHandle_t* handle,BaseType_t core){
  if(mock_rtos::failStart){mock_rtos::failStart=false;return pdFAIL;}
  auto* task=new mock_rtos::Task;mock_rtos::last=task;mock_rtos::requestedStack=stack;mock_rtos::requestedCore=core;mock_rtos::requestedPriority=priority;
  task->thread=std::thread([=]{mock_rtos::current=task;try{function(argument);}catch(const mock_rtos::Deleted&){}catch(...){std::abort();}});
  if(mock_rtos::completeBeforeReturn){std::unique_lock<std::mutex> lock(task->mutex);if(!task->changed.wait_for(lock,std::chrono::seconds(5),[&]{return task->deleteEntered;}))std::abort();}
  *handle=task;return pdPASS;
}
inline TaskHandle_t xTaskGetCurrentTaskHandle(){if(mock_rtos::current)return mock_rtos::current;static thread_local int marker;return reinterpret_cast<TaskHandle_t>(&marker);}
inline unsigned xPortGetCoreID(){return mock_rtos::current?0:1;}
inline void vTaskDelay(unsigned){std::this_thread::yield();}
inline unsigned uxTaskGetStackHighWaterMark(TaskHandle_t){if(!mock_rtos::current)std::abort();return mock_rtos::hwmSentinel;}
[[noreturn]] inline void vTaskDelete(TaskHandle_t handle){if(handle||!mock_rtos::current)std::abort();auto* task=mock_rtos::current;
  std::unique_lock<std::mutex> lock(task->mutex);task->deleteEntered=true;task->changed.notify_all();
  if(!task->changed.wait_for(lock,std::chrono::seconds(5),[&]{return task->allowCleanup;}))std::abort();throw mock_rtos::Deleted{};
}
