// Reuse the exact semaphore/task model already qualified by display tests.
// Its real-time helper is not used by this deterministic orchestration model.
#define esp_timer_get_time firmware_unused_realtime_clock
#include "../display/esp32_mock/freertos_mock.cpp"
#undef esp_timer_get_time
#include "freertos/task.h"
int xPortGetCoreID(){return 1;}
UBaseType_t uxTaskPriorityGet(TaskHandle_t){return 1;}
