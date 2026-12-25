#pragma once
#include <cstdint>
using BaseType_t=int;
using UBaseType_t=unsigned;
using TickType_t=uint32_t;
constexpr BaseType_t pdTRUE=1,pdFALSE=0,pdPASS=1,pdFAIL=0;
constexpr TickType_t portMAX_DELAY=0xffffffffu;
constexpr unsigned configMAX_PRIORITIES=25;
constexpr int portNUM_PROCESSORS=2;
