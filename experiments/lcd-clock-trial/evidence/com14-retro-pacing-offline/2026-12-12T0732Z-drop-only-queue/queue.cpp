#include <array>
#include <atomic>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <thread>
struct Record{uint32_t epoch, seq, phase, micros;};
template<uint32_t N> class OptionalTrace{
 static_assert(N&&!(N&(N-1)));
 std::array<Record,N> ring{};
 alignas(64) std::atomic<uint32_t> head, tail;
public:
 // Sole producer owns dropped; read only after both sides stop.
 uint32_t dropped=0;
 OptionalTrace(uint32_t start=0):head(start),tail(start){}
 bool push(Record r){
  auto h=head.load(std::memory_order_relaxed);
  if(h-tail.load(std::memory_order_acquire)==N){++dropped;return false;}
  ring[h&(N-1)]=r;
  head.store(h+1,std::memory_order_release);
  return true;
 }
 bool pop(Record& r){
  auto t=tail.load(std::memory_order_relaxed);
  if(t==head.load(std::memory_order_acquire))return false;
  r=ring[t&(N-1)];
  tail.store(t+1,std::memory_order_release);return true;
 }
};
static_assert(std::atomic<uint32_t>::is_always_lock_free);
int main(){
 OptionalTrace<16> full(UINT32_MAX-2);
 Record r;
 for(uint32_t i=0;i<16;i++)assert(full.push({4,i,i%3,i*7}));
 assert(!full.push({4,16,1,128}) && full.dropped==1);
 for(uint32_t i=0;i<16;i++)assert(full.pop(r)&&r.seq==i);
 assert(!full.pop(r));assert(full.push({4,17,2,119}));assert(full.pop(r)&&r.seq==17);
 OptionalTrace<64> q;std::atomic<bool> done{false};uint32_t count=0,last=0;
 std::thread worker([&]{auto verify=[&](){
   assert(r.epoch==21&&r.phase==r.seq%3&&r.micros==r.seq*7&&(!count||r.seq>last));
   last=r.seq;++count;
  };
  while(!done.load(std::memory_order_acquire)){
   if(q.pop(r))verify();else std::this_thread::yield();
  }
  while(q.pop(r))verify();
 });
 for(uint32_t i=0;i<1000000;i++)q.push({21,i,i%3,i*7});
 done.store(true,std::memory_order_release);worker.join();
 assert(count&&count+q.dropped==1000000);
 std::cout<<"PASS bounded memory bytes="<<sizeof(q)<<" counted accepted+drop="<<(count+q.dropped)<<" host scheduling dependent\n";
}
