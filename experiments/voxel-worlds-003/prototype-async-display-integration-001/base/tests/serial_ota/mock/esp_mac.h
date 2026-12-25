#pragma once

#include <cstdint>

using esp_err_t = int32_t;
constexpr esp_err_t ESP_OK = 0;
constexpr esp_err_t ESP_FAIL = -1;

enum esp_mac_type_t : int { ESP_MAC_WIFI_STA = 0 };
esp_err_t esp_read_mac(uint8_t* mac, esp_mac_type_t type);
