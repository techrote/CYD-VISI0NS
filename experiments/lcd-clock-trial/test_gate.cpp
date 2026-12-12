#include "src/platform/esp32/lcd_clock_trial.h"
#include <cassert>
#include <cstdio>

using namespace visions::board::lcd_trial;
int main(){
  Guard gate;
  Probe probe;
  assert(!gate.enable(100)&&!probe.passed());
  for(unsigned i=0;i<kPatterns;++i)probe.reference_errors[i]=0;
  assert(Probe::exact(probe.reference_errors)&&!probe.passed());
  for(unsigned i=0;i<kPatterns;++i)probe.fast_errors[i]=0;
  assert(!probe.passed());
  probe.return_errors=0;
  assert(probe.passed());
  const uint32_t start=UINT32_MAX-100; // Cross millis() rollover.
  gate.record(probe,start);
  assert(gate.enable(start)&&gate.remaining(start)==kLeaseMs);
  assert(!gate.enable(start+1)&&gate.active());
  assert(!gate.expired(start+kLeaseMs-1)&&gate.remaining(start+kLeaseMs-1)==1);
  assert(gate.expired(start+kLeaseMs)&&gate.remaining(start+kLeaseMs)==0);
  gate.restore();
  assert(!gate.active()&&gate.enable(start+kGateMs-1));
  gate.restore();
  assert(!gate.enable(start+kGateMs));
  for(unsigned phase=0;phase<kPatterns;++phase){
    probe.fast_errors[phase]=1;
    gate.record(probe,150);
    assert(!gate.enable(150));
    probe.fast_errors[phase]=0;
    probe.reference_errors[phase]=1;
    gate.record(probe,150);
    assert(!gate.enable(150));
    probe.reference_errors[phase]=0;
  }
  probe.return_errors=1;
  gate.record(probe,150);
  assert(!gate.enable(150));
  for(unsigned y=0;y<240;++y)for(unsigned x=0;x<320;++x)
    for(unsigned a=0;a<7;++a)for(unsigned b=0;b<a;++b)
      assert(pattern(x,y,a)!=pattern(x,y,b));
  std::puts("LCD clock trial gate and unique stale-pixel sentinels: PASS");
}
