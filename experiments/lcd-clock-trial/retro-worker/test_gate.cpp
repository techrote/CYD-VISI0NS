#include "lcd_clock_trial.h"
#include <cassert>
using namespace visions::board::lcd_trial;
int main(){
 Probe exact;for(unsigned i=0;i<kPatterns;++i)exact.reference_errors[i]=exact.fast_errors[i]=0;exact.return_errors=0;
 Guard worker{true}, historic;
 assert(!worker.enable(0));
 worker.record(exact,123);historic.record(exact,123);
 assert(!historic.qualified(123+kGateMs));
 const uint32_t after=123+3600000;
 assert(worker.enable(after));assert(!worker.enable(after+1));assert(!worker.expired(after+kLeaseMs-1));
 assert(worker.expired(after+kLeaseMs));worker.restore();assert(worker.enable(after+kLeaseMs));
 worker.restore();Probe bad=exact;bad.fast_errors[1]=1;worker.record(bad,after);
 assert(!worker.enable(after));Guard rebooted{true};assert(!rebooted.enable(after));return 0;
}
