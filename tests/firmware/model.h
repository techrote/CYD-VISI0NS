#pragma once
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <string>
#include <unordered_map>

namespace firmware_model {
// Synthetic state only; these values do not model electrical or timing limits.
struct State {
  std::atomic<uint64_t> now_us{1000000};
  bool lcd_ok=true,touch_ok=true,uart_ok=true,boot_down=false,touch_down=false;
  int touch_x=200,touch_y=200,touch_z=100;
  int touch_cs=-1,touch_rotation=-1,spi_host=-1;
  std::array<int,4> touch_pins{};
  unsigned uart_barriers=0,delay_calls=0,lcd_initializations=0,dma_initializations=0;
  int fail_heap_after=-1;
  std::unordered_map<const void*,size_t> allocations;
};
State& state();
void advance(uint64_t microseconds);
void release(void* memory);
void touchPixel(int x,int y,bool down);
}

class FirmwareSerial {
 public:
  size_t setTxBufferSize(size_t n){tx_buffer_bytes=n;return n;}
  void begin(unsigned n){baud=n;}
  int available()const{return static_cast<int>(rx.size());}
  int read();
  int availableForWrite()const{return write_limit;}
  size_t write(const uint8_t* bytes,size_t count);
  void inject(const std::string& text);
  std::string take();
  unsigned baud=0;size_t tx_buffer_bytes=99;int write_limit=128;
  std::deque<unsigned char> rx;
  std::string tx;
  size_t writes=0;
};
extern FirmwareSerial Serial;
struct FirmwareEsp {
  const char* getChipModel()const{return "ESP32-D0WD-V3";}
  unsigned getChipCores()const{return 2;}
  unsigned getCpuFreqMHz()const{return 240;}
  mutable unsigned speed_reads=0,size_reads=0;
  unsigned getFlashChipSpeed()const{++speed_reads;return 40000000;}
  unsigned getFlashChipSize()const{++size_reads;return 4u*1024u*1024u;}
  unsigned getPsramSize()const{return 0;}
};
extern FirmwareEsp ESP;
