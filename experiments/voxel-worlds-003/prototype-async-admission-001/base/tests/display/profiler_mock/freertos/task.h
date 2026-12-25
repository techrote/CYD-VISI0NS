#pragma once
#include "FreeRTOS.h"
TaskHandle_t xTaskGetIdleTaskHandleForCPU(UBaseType_t core);
TaskHandle_t xTaskGetCurrentTaskHandle();
