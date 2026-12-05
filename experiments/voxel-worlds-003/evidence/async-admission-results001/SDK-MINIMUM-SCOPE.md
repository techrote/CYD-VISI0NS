# Minimum-free API interpretation

The actual admission observer calls `heap_caps_get_minimum_free_size` with
`MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT`. The matched local Arduino SDK header is
`C:/Users/_/.platformio/packages/framework-arduinoespressif32/tools/sdk/esp32/include/heap/include/esp_heap_caps.h`,
API documentation at lines 187–196. The new image manifest pins Arduino-ESP32
4.20017.260907+sha.dcc1105b / ESP-IDF v4.4.7. The header hash is recorded in the
report validation receipt.

This function adds the historical low-watermarks of matching heap regions.
Each region can reach its low at a different time. Consequently the reported
sum can be smaller than the actual simultaneous global all-time minimum.
It supplies a conservative historical memory indicator, rather than a directly
sampled global peak-use measurement.

The physical value 33,816 B is therefore a **sum of per-region low-watermarks**.
The 39,648 B active-phase free observation is a separate directly sampled
current-free value. Do not subtract 33,816 from a baseline and label the result
an observed simultaneous peak, or combine it with largest-block/stack readings
from different times. CSV field names preserve the original telemetry API
names for reproducibility; generated tables use “Regional low sum B”.
