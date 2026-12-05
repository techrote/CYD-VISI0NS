#pragma once

#include <cstddef>
#include <cstdint>

namespace serial_ota_test {
extern uint32_t fake_millis;
}

inline uint32_t millis() { return serial_ota_test::fake_millis; }

class Stream {
 public:
  virtual ~Stream() = default;
  virtual int available() = 0;
  virtual int read() = 0;
  virtual size_t write(const uint8_t* data, size_t length) = 0;
};
