#include "lcd_clock_trial.h"
#include <cassert>
#include <cstdio>
using namespace visions::board::lcd_trial;
int main(){
 Probe good;for(unsigned i=0;i<kPatterns;++i)good.reference_errors[i]=good.fast_errors[i]=0;good.return_errors=0;
 constexpr uint32_t t=0xfffff030;
 Guard w{true};assert(!w.enable(t));
 w.record(good,t);assert(w.qualified(t+3600000u));
 assert(w.enable(t)&&w.remaining(t)==90000&&!w.enable(t+1));
 assert(w.remaining(t+89999)==1&&!w.expired(t+89999));
 assert(w.remaining(t+90000)==0&&w.expired(t+90000));
 // The firmware caller has to apply the expiry/restore; the guard only signals.
 w.restore();assert(!w.active()&&w.remaining(t+90000)==0&&w.qualified(t+90000));
 assert(w.enable(t+90001));w.restore(); // interrupted bench: immediate restoration and fresh lease
 assert(w.enable(t+90002));w.restore();
 Probe fail=good;fail.return_errors=1;w.record(fail,t+90002);assert(!w.qualified(t+90003)&&!w.enable(t+90003));
 Guard rebooted{true};assert(!rebooted.qualified(t+90002)&&!rebooted.enable(t+90002));
 Guard historic;historic.record(good,t);assert(historic.qualified(t+599999)&&!historic.qualified(t+600000));
 std::puts("Boot-scope reuse, 90 s rollover expiry, interruption, failed return, reboot and historic timeout passed");
}
