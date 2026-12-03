#pragma once
#include <freertos/FreeRTOS.h>
using esp_err_t=int;
using esp_freertos_tick_cb_t=void(*)();
constexpr esp_err_t ESP_OK=0;
esp_err_t esp_register_freertos_tick_hook_for_cpu(esp_freertos_tick_cb_t,UBaseType_t);
void esp_deregister_freertos_tick_hook_for_cpu(esp_freertos_tick_cb_t,UBaseType_t);
