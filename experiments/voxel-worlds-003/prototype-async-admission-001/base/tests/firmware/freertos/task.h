#pragma once
#include "FreeRTOS.h"
#include "../../display/esp32_mock/freertos/task.h"
int xPortGetCoreID();
UBaseType_t uxTaskPriorityGet(TaskHandle_t);
