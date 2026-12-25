#pragma once

#include "esp_mac.h"

#include <cstddef>
#include <cstdint>

constexpr uint8_t ESP_PARTITION_TYPE_APP = 0;
constexpr uint8_t ESP_PARTITION_SUBTYPE_APP_OTA_MIN = 0x10;
constexpr uint8_t ESP_PARTITION_SUBTYPE_APP_OTA_MAX = 0x20;

struct esp_partition_t {
  uint8_t type;
  uint8_t subtype;
  uint32_t address;
  uint32_t size;
};

using esp_ota_handle_t = uint32_t;

const esp_partition_t* esp_ota_get_next_update_partition(const esp_partition_t* start_from);
const esp_partition_t* esp_ota_get_running_partition();
esp_err_t esp_ota_begin(const esp_partition_t* partition, size_t image_size,
                        esp_ota_handle_t* out_handle);
esp_err_t esp_ota_write(esp_ota_handle_t handle, const void* data, size_t size);
esp_err_t esp_ota_end(esp_ota_handle_t handle);
esp_err_t esp_ota_abort(esp_ota_handle_t handle);
esp_err_t esp_ota_set_boot_partition(const esp_partition_t* partition);
