#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
namespace review_clock {
// Synthetic boundary costs only; never ESP32 timing measurements.
inline std::atomic<uint64_t> semaphore_us{0},uart_barrier_us{0};
inline std::atomic<uint64_t> last_semaphore_completed_us{0};
inline void (*uart_write_hook)(const uint8_t*,size_t)=nullptr;
}
