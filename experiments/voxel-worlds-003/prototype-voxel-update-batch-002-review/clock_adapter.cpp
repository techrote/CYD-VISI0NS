// Actual display worker implementation with one narrow RTOS completion double.
#include "clock_hooks.h"
#include "../../../tests/firmware/model.h"
#define xSemaphoreTake costed_semaphore_take
#include "../../../src/display/esp32.cpp"
#undef xSemaphoreTake
BaseType_t xSemaphoreTake(SemaphoreHandle_t semaphore,TickType_t ticks);
BaseType_t costed_semaphore_take(SemaphoreHandle_t semaphore,TickType_t ticks) {
  const auto result=xSemaphoreTake(semaphore,ticks);
  if(result==pdTRUE)firmware_model::advance(review_clock::semaphore_us.load());
  review_clock::last_semaphore_completed_us.store(firmware_model::state().now_us.load());
  return result;
}
