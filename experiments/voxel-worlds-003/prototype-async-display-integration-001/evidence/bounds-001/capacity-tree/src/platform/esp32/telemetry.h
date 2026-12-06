#pragma once
#include <Arduino.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace visions::board {
// A bounded transmit ring, drained only up to available UART capacity.
// Observed sample collection never waits for serial transmission.
class Telemetry {
 public:
  bool line(const char* format,...) __attribute__((format(printf,2,3))) {
    va_list args;va_start(args,format);const bool ok=formatted(format,args,true);va_end(args);return ok;
  }
  bool tryLine(const char* format,...) __attribute__((format(printf,2,3))) {
    va_list args;va_start(args,format);const bool ok=formatted(format,args,false);va_end(args);return ok;
  }
  void service() {
    const int available=Serial.availableForWrite();if(available<=0)return;
    size_t n=std::min(static_cast<size_t>(available),used());
    n=std::min(n,kCapacity-tail_);
    if(n){const size_t sent=Serial.write(reinterpret_cast<const uint8_t*>(buffer_+tail_),n);tail_=(tail_+sent)%kCapacity;}
  }
  bool empty() const {return head_==tail_;}
  size_t used() const {return (head_+kCapacity-tail_)%kCapacity;}
  size_t free() const {return kCapacity-1-used();}
  uint32_t dropped()const{return dropped_;}
 private:
  bool formatted(const char* format,va_list args,bool discard_on_full) {
    char text[1536];const int n=vsnprintf(text,sizeof(text),format,args);
    if(n<0||static_cast<size_t>(n)>=sizeof(text)-1){++dropped_;return false;}
    if(static_cast<size_t>(n)+1>free()){if(discard_on_full)++dropped_;return false;}
    for(int i=0;i<n;++i)put(text[i]);put('\n');return true;
  }
  static constexpr size_t kCapacity=4096;
  void put(char c){buffer_[head_]=c;head_=(head_+1)%kCapacity;}
  char buffer_[kCapacity]{};size_t head_=0,tail_=0;uint32_t dropped_=0;
};
} // namespace visions::board
