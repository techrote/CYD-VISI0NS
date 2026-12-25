#include "Arduino.h"
#include "esp_heap_caps.h"
#include "esp_system.h"
#include "driver/uart.h"
#include "../../src/platform/esp32/profiler.h"
#include <cstdlib>
#include <thread>

FirmwareSerial Serial;
FirmwareEsp ESP;
namespace firmware_model {
State& state(){static State value;return value;}
void advance(uint64_t us){state().now_us.fetch_add(us,std::memory_order_relaxed);}
void release(void* memory){if(memory){state().allocations.erase(memory);std::free(memory);}}
void touchPixel(int x,int y,bool down){
  auto& s=state();s.touch_down=down;
  s.touch_y=200+(x*3700+318)/319;s.touch_x=3900-(y*3700+238)/239;s.touch_z=100;
}
}
int FirmwareSerial::read(){if(rx.empty())return -1;const int c=rx.front();rx.pop_front();return c;}
size_t FirmwareSerial::write(const uint8_t* bytes,size_t count){
  if(count>static_cast<size_t>(std::max(0,write_limit)))std::abort();
  tx.append(reinterpret_cast<const char*>(bytes),count);++writes;return count;
}
void FirmwareSerial::inject(const std::string& text){for(unsigned char c:text)rx.push_back(c);}
std::string FirmwareSerial::take(){std::string result;result.swap(tx);return result;}
int64_t esp_timer_get_time(){return static_cast<int64_t>(firmware_model::state().now_us.load(std::memory_order_relaxed));}
uint32_t millis(){return static_cast<uint32_t>(esp_timer_get_time()/1000);}
void delay(unsigned milliseconds){++firmware_model::state().delay_calls;firmware_model::advance(uint64_t(milliseconds)*1000);std::this_thread::yield();}
void pinMode(int,int){}
void digitalWrite(int,int){}
int digitalRead(int pin){if(pin!=0)std::abort();return firmware_model::state().boot_down?LOW:HIGH;}
void* heap_caps_malloc(size_t bytes,unsigned){
  auto& s=firmware_model::state();
  if(s.fail_heap_after==0){s.fail_heap_after=-1;return nullptr;}
  if(s.fail_heap_after>0)--s.fail_heap_after;
  void* p=std::malloc(bytes);if(p)s.allocations.emplace(p,bytes);return p;
}
uint32_t heap_caps_get_free_size(unsigned){
  size_t used=0;for(const auto& entry:firmware_model::state().allocations)used+=entry.second;
  return used<300000?static_cast<uint32_t>(300000-used):0;
}
uint32_t heap_caps_get_largest_free_block(unsigned flags){return heap_caps_get_free_size(flags);}
uint32_t heap_caps_get_minimum_free_size(unsigned flags){return heap_caps_get_free_size(flags);}
size_t heap_caps_get_allocated_size(const void* pointer){
  const auto& allocations=firmware_model::state().allocations;const auto found=allocations.find(pointer);
  // Ordinary C++ object allocation is outside this narrow capability model.
  return found==allocations.end()?0:found->second;
}
int esp_read_mac(uint8_t* address,int type){
  if(type!=ESP_MAC_WIFI_STA)std::abort();
  constexpr uint8_t fake[6]={2,0,0,0,0,1};std::copy(fake,fake+6,address);return ESP_OK;
}
int uart_wait_tx_done(int port,TickType_t){
  if(port!=UART_NUM_0)std::abort();
  ++firmware_model::state().uart_barriers;
  return firmware_model::state().uart_ok?ESP_OK:-1;
}
namespace visions::board {
bool startCpuSampler(){return true;}
CpuTicks cpuTicks(){const auto n=static_cast<uint32_t>(millis());return {{n,n},{n/2,n/3}};}
}
