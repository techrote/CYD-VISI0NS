#pragma once
#include <cstdint>
constexpr int ESP_MAC_WIFI_STA=0,ESP_OK=0;
int esp_read_mac(uint8_t* address,int type);
