#pragma once
#include "FreeRTOS.h"
inline SemaphoreHandle_t xSemaphoreCreateMutexStatic(StaticSemaphore_t* s){s->isMutex=true;++mock_rtos::liveSemaphores;return s;}
inline SemaphoreHandle_t xSemaphoreCreateBinaryStatic(StaticSemaphore_t* s){s->isMutex=false;s->token=false;++mock_rtos::liveSemaphores;return s;}
inline BaseType_t xSemaphoreTake(SemaphoreHandle_t s,TickType_t ticks){
  if(!s||s->deleted)std::abort();
  if(s->isMutex){if(ticks==0)return s->mutex.try_lock()?pdTRUE:pdFALSE;s->mutex.lock();return pdTRUE;}
  if(ticks){++mock_rtos::blockingTakes;if(auto hook=mock_rtos::beforeBlockingTake.exchange(nullptr))hook(mock_rtos::takeContext);}
  std::unique_lock<std::mutex> lock(s->mutex);
  if(!ticks){if(!s->token)return pdFALSE;s->token=false;++mock_rtos::drainedTokens;return pdTRUE;}
  ++s->waiters;const bool woke=s->changed.wait_for(lock,std::chrono::seconds(5),[&]{return s->token;});--s->waiters;
  if(woke)s->token=false;return woke?pdTRUE:pdFALSE;
}
inline BaseType_t xSemaphoreGive(SemaphoreHandle_t s){
  if(!s||s->deleted)std::abort();if(s->isMutex){s->mutex.unlock();return pdTRUE;}
  std::lock_guard<std::mutex> lock(s->mutex);if(s->token)return pdFALSE;s->token=true;s->changed.notify_one();return pdTRUE;
}
inline void vSemaphoreDelete(SemaphoreHandle_t s){if(s->waiters)std::abort();s->deleted=true;--mock_rtos::liveSemaphores;}
