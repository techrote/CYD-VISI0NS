#pragma once
#include <cstdint>

namespace visions::board::lcd_trial {
constexpr unsigned kReferenceHz = 40000000;
constexpr unsigned kFastHz = 80000000;
constexpr unsigned kReadHz = 4000000;
constexpr uint32_t kLeaseMs = 90000;
constexpr uint32_t kGateMs = 600000;
constexpr unsigned kPatterns = 3;
constexpr uint32_t kNotRun = UINT32_MAX;

struct Probe {
  uint32_t reference_errors[kPatterns]{kNotRun,kNotRun,kNotRun};
  uint32_t fast_errors[kPatterns]{kNotRun,kNotRun,kNotRun};
  uint32_t return_errors=kNotRun;
  uint32_t reference_us[kPatterns]{};
  uint32_t fast_us[kPatterns]{};
  uint32_t return_us=0;

  static constexpr bool exact(const uint32_t (&errors)[kPatterns]) {
    for(auto count:errors)if(count)return false;
    return true;
  }
  constexpr bool passed()const {
    return exact(reference_errors)&&exact(fast_errors)&&return_errors==0;
  }
};

struct Guard {
  explicit constexpr Guard(bool boot_scope=false):boot_scope_(boot_scope){}
  void record(const Probe& probe,uint32_t now) { passed_=probe.passed();tested_at_=now; }
  bool qualified(uint32_t now)const { return passed_&&(boot_scope_||uint32_t(now-tested_at_)<kGateMs); }
  bool enable(uint32_t now) {
    if(!qualified(now)||fast_)return false;
    fast_=true;enabled_at_=now;return true;
  }
  void restore(){fast_=false;}
  bool active()const{return fast_;}
  bool expired(uint32_t now)const{return fast_&&uint32_t(now-enabled_at_)>=kLeaseMs;}
  uint32_t remaining(uint32_t now)const{return fast_&&!expired(now)?kLeaseMs-uint32_t(now-enabled_at_):0;}
 private:
  uint32_t tested_at_=0,enabled_at_=0;
  bool passed_=false,fast_=false;
 const bool boot_scope_;
};

constexpr uint16_t pattern(unsigned x,unsigned y,unsigned phase) {
  uint32_t v=x*16777619u ^ y*2654435761u;
  v=(v^(v>>15))*2246822519u;
  // Separate XOR masks guarantee no stale pixel from a previous phase matches,
  // including when a whole write was silently lost.
  return static_cast<uint16_t>(v^(v>>13))^static_cast<uint16_t>((phase+1)*44021u);
}
} // namespace visions::board::lcd_trial
