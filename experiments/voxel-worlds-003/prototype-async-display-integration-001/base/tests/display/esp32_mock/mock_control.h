#pragma once
#include <atomic>
namespace mock {
extern std::atomic<bool> fail_semaphore,fail_task,dma_capable;
extern std::atomic<unsigned> live_tasks,live_semaphores,notifications;
}
