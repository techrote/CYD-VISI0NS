# COM14 spare core · bounded frame pacing diagnostics

04:32 UTC · Draft/HOLD software proof, not integrated firmware. [Physical Diamond Sun](https://github.com/techrote/CYD-VISI0NS/blob/d147c612df597e856370d591aa15cff5e15bfadc/experiments/lcd-clock-trial/evidence/com14-retro-pacing/2026-12-12T0417Z-diamond-sun.md) did not gain with split raster. The pinned exact worker `e17f005369fea167f882cbb3eb4d90b88bc69881` is unchanged. This uses the spare core for a different job: build a histogram and late-frame flags without making the display owner wait.

**Design:** every finished present produces an 8-byte tuple (uint32 sequence, modulo-32-bit microseconds) and conditionally publishes it in a 64-entry single-producer/single-consumer ring, by two bounded index reads, one data copy and one release store. Drop diagnostic samples on full; a missing sequence is not interpreted as a lost display frame. Store producer drops locally; consumer bins real consecutive intervals, counts known gaps, and is drained or snapshotted only off the display path. Fixed host queue footprint 640 bytes, digest 1,052 bytes, excluding tasks/stacks. No pixels, DMA buffers, LCD transactions, transfer options or qualification touched by this isolated harness. This is not an image equality measurement because it does not run the firmware renderer.

**Executed:** GCC 14.2.0 O2, and address/undefined sanitizers (leak detector disabled because the host sandbox disallows the required ptrace mechanism; no LeakSanitizer pass claimed). Modulo index and timestamps cross wrap, full queue rejects ten arrivals with FIFO unchanged, service resumes after drain, same-time samples rejected, diagnostic gaps excluded from statistics. Synthetic 120 records produced 119 valid intervals, one intentional late interval and zero capture gaps. Two-million-record threaded stress accounts for every accepted/dropped tuple, verifies order and payload, and completes under artificial overload by dropping diagnostics; that drop rate is not modelled as normal firmware operation. Batched host call+drain microbench is included as a sanity measurement only, not display performance or input responsiveness.

**How to integrate for a separate draft only:** pinned `experiments/physical-envelope-001/src/retro_showcase_main.cpp` has an existing `done` timestamp after present+task yield around lines 413–420. Reuse that value first (call the result present-loop interval, not DMA-complete or optical). Optionally add actual DMA-fence observation labels in a later separate trial only where firmware already observes completion; never block or add an extra `waitDMA` merely to get a timestamp. Allocate a statically sized ring and consumer on the otherwise unused core, do not enable split rows simultaneously in the first comparison. Prove atomics are lock free on Xtensa, inspect stack use, verify overflow/intentional miss before proposing flash. On future separately authorized COM14 A/B, match CORE0, 80 MHz lease, scene #106, frame count, transport, warm-up, no mid-window print, and frame/pixel hash. Record consumer records/s, true drop counters, B-A p50/p95 and service gaps/CPU budget; restored 40 MHz via existing guard. Firmware, physical tests and optical results not run in this helper.

```text
paced_replay=120 records,119 valid intervals,1 late,0 gaps (synthetic, no real-time claim)
stress_accepted=205994 diagnostic_drops=1794006 gaps=49626
ring_size=640 digest_size=1052
without 1.626 ns/event
with 2.993 ns/event
with 2.969 ns/event
without 1.431 ns/event
paced_replay=120 records,119 valid intervals,1 late,0 gaps (synthetic, no real-time claim)
stress_accepted=47085 diagnostic_drops=1952915 gaps=9617
ring_size=640 digest_size=1052
without 1.461 ns/event
with 11.561 ns/event
with 11.178 ns/event
without 2.248 ns/event
```

<details><summary>Reproducible host prototype (save as pacing.cpp)</summary>

Run `g++ -std=c++17 -O2 -Wall -Wextra -Werror -pthread pacing.cpp -o pacing && ./pacing`.

```cpp
#include <array>
#include <atomic>
#include <cassert>
#include <chrono>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <thread>
#include <vector>
struct Sample {uint32_t seq,complete_us;};
struct alignas(64) Counter {std::atomic<uint32_t> value;};
struct Ring {
 static constexpr uint32_t N=64;
 static_assert(std::atomic<uint32_t>::is_always_lock_free,"gate platform separately");
 Counter w{},r{};
 std::array<Sample,N> slots{};
 // Entire producer path: fixed two index reads, one element copy/store.
 // Full returns immediately. The producer may increment its own local drop count.
 bool record(Sample s){
  auto x=w.value.load(std::memory_order_relaxed);
  if(x-r.value.load(std::memory_order_acquire)==N)return false;
  slots[x&(N-1)]=s;
  w.value.store(x+1,std::memory_order_release);return true;
 }
 bool read(Sample& s){
  auto x=r.value.load(std::memory_order_relaxed);
  if(x==w.value.load(std::memory_order_acquire))return false;
  s=slots[x&(N-1)];r.value.store(x+1,std::memory_order_release);return true;
 }
};
struct Digest {
 std::array<uint32_t,256> bin{}; // 0..254 in 125 us bins, last = overflow
 uint32_t count=0, gaps=0, late=0, accepted=0;
 bool have=false; Sample prev{};
 void use(const Sample s){
  ++accepted;
  if(have){
   const uint32_t step=s.seq-prev.seq, dt=s.complete_us-prev.complete_us;
   // A missing trace record is not necessarily a dropped frame. A missing
   // record cannot be used to infer a single-frame interval.
   if(step!=1)++gaps;
   else if(dt>0&&dt<1000000u){
    ++bin[std::min(255u,dt/125u)];++count;late+=dt>17000;
   }
  }
  prev=s;have=true;
 }
};
using Clock=std::chrono::steady_clock;
using Fn=uint32_t(*)(Ring&,uint32_t);
[[gnu::noinline]] uint32_t without(Ring&,uint32_t i){return i&1;}
[[gnu::noinline]] uint32_t with(Ring& q,uint32_t i){return (i&1)+!q.record({i,i*15404u});}
void controls(){
 Ring q;q.w.value=UINT32_MAX-2;q.r.value=UINT32_MAX-2;
 for(uint32_t i=0;i<64;++i)assert(q.record({i,UINT32_MAX-14000u+i*15404u}));
 for(uint32_t i=0;i<10;++i)assert(!q.record({i+64,0}));
 Digest d;Sample s;
 for(uint32_t i=0;i<64;++i){assert(q.read(s)&&s.seq==i);d.use(s);}
 assert(!q.read(s)&&d.count==63&&d.bin[123]==63&&d.gaps==0&&d.late==0);
 d.use({70,s.complete_us+7*15404u}); // skip capture gap
 d.use({71,d.prev.complete_us+18123u});
 d.use({72,d.prev.complete_us}); // same-time invalid interval
 assert(d.gaps==1&&d.late==1&&d.count==64);
 assert(q.record({81,123})&&q.read(s)&&s.seq==81);
}
void stress(){
 Ring q;std::atomic<bool> done{false};Digest d;
 uint32_t sent=0,dropped=0,read=0;bool inOrder=true;
 std::thread t([&]{uint32_t last=0;Sample s;for(;;){
  if(q.read(s)){inOrder&=s.seq>last&&s.complete_us==s.seq*15404u;last=s.seq;++read;d.use(s);}
  else if(done.load(std::memory_order_acquire)){if(!q.read(s))break;inOrder&=s.seq>last&&s.complete_us==s.seq*15404u;last=s.seq;++read;d.use(s);}
  else std::this_thread::yield();
 }});
 for(uint32_t i=1;i<=2000000;i++)if(q.record({i,i*15404u}))++sent;else ++dropped;
 done.store(true,std::memory_order_release);t.join();
 assert(inOrder&&sent==read&&sent+dropped==2000000u&&read>0);
 printf("stress_accepted=%u diagnostic_drops=%u gaps=%u\n",read,dropped,d.gaps);
}
double timing(Fn f){
 Ring q;Sample s;uint32_t n=0;
 const auto t=Clock::now();
 for(uint32_t j=0;j<400000;j+=40){
  for(uint32_t i=j;i<j+40;i++)n+=f(q,i);
  while(q.read(s))n+=(s.seq&1);
 }
 volatile auto keep=n;(void)keep;
 return std::chrono::duration<double,std::nano>(Clock::now()-t).count()/400000;
}
void paced_model(){
 Ring q;Digest d;Sample s;
 uint32_t now=0;
 for(uint32_t i=0;i<120;++i){
  now+=i==60?18000:15404;
  assert(q.record({i,now}));
  if(i%8==7)while(q.read(s))d.use(s);
 }
 assert(d.accepted==120&&d.count==119&&d.late==1&&d.gaps==0&&d.bin[123]==118&&d.bin[144]==1);
 puts("paced_replay=120 records,119 valid intervals,1 late,0 gaps (synthetic, no real-time claim)");
}
int main(){controls();paced_model();stress();printf("ring_size=%zu digest_size=%zu\n",sizeof(Ring),sizeof(Digest));
 // Batch-drained microbenchmark is a producer+drain proxy, not frame pacing.
 for(auto f:{without,with,with,without})printf("%s %.3f ns/event\n",f==with?"with":"without",timing(f));
}

```
</details>
