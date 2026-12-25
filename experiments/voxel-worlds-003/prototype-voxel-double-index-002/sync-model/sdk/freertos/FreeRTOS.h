#pragma once
#define DOUBLE_INDEX_FAKE_SDK 1
// HOST TEST MODEL ONLY. Not an ESP32 SDK, kernel, allocator or size source.
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include <mutex>
#include <thread>
using BaseType_t=int;using UBaseType_t=unsigned;using TickType_t=uint32_t;
constexpr BaseType_t pdTRUE=1,pdFALSE=0,pdPASS=1,pdFAIL=0;
constexpr TickType_t portMAX_DELAY=UINT32_MAX;
namespace mock_rtos {
struct Task;
inline std::atomic<void(*)(void*)> beforeBlockingTake{nullptr};inline void* takeContext=nullptr;
inline std::atomic<unsigned> blockingTakes{0},drainedTokens{0},liveSemaphores{0};
struct Semaphore {std::mutex mutex;std::condition_variable changed;bool token=false,isMutex=false,deleted=false;unsigned waiters=0;};
}
using StaticSemaphore_t=mock_rtos::Semaphore;using SemaphoreHandle_t=StaticSemaphore_t*;
using TaskHandle_t=mock_rtos::Task*;
struct StaticTask_t {uint8_t test_model_only[8];};
