#include "queue.hpp"
#include <algorithm>
#include <chrono>
#include <vector>
using namespace std::chrono;
struct Summary {uint32_t count=0,maxgap=0,elapsed=0,first=0,prev=0;void add(uint32_t t){if(count==0)first=t;else maxgap=std::max(maxgap,t-prev);prev=t;elapsed=t-first;++count;}};
int main(){
 constexpr uint32_t frames=20000, strips=15, burst=8;
 OptionalTrace<64> raw(UINT32_MAX-10), reduced(UINT32_MAX-10);
 std::vector<uint64_t> off,on;unsigned gotRaw=0,gotReduced=0;
 uint32_t time=UINT32_MAX-15000;Record a;
 for(uint32_t f=0;f<frames;++f){
  std::array<uint32_t,strips> sample{};
  for(uint32_t i=0;i<strips;++i){time+=1000u+(i*37u+f*7u)%90u; sample[i]=time;}
  Summary s;
  for(uint32_t i=0;i<strips;++i)raw.push({1,f*strips+i,i,sample[i]});
  const auto start=steady_clock::now();
  for(auto t:sample)s.add(t);
  assert(reduced.push({1,f,s.maxgap,s.elapsed}));
  on.push_back(duration_cast<nanoseconds>(steady_clock::now()-start).count());
  // Comparator reconstructs maximum and elapsed independently, including unsigned time wrap.
  uint32_t peak=0; for(uint32_t i=1;i<strips;++i)peak=std::max(peak,sample[i]-sample[i-1]);
  assert(s.count==strips&&peak==s.maxgap&&s.elapsed==sample.back()-sample.front());
  const auto t0=steady_clock::now(); const volatile auto control_tick=sample.back(); (void)control_tick;
  off.push_back(duration_cast<nanoseconds>(steady_clock::now()-t0).count());
  if(f%burst==burst-1){
   while(raw.pop(a))++gotRaw;
   while(reduced.pop(a)){assert(a.seq==gotReduced++);assert(a.phase>=1000&&a.phase<=1089);assert(a.micros>=14000&&a.micros<=15246);}
  }
 }
 assert(gotRaw+raw.dropped==frames*strips&&raw.dropped>0&&gotReduced==frames&&!reduced.dropped);
 auto p95=[](auto& x){auto p=x.begin()+x.size()*95/100;std::nth_element(x.begin(),p,x.end());return *p;};
 std::cout<<"frames "<<frames<<" producer records raw "<<frames*strips<<" reduced "<<frames<<" ring_bytes "<<sizeof(raw)<<"\n";
 std::cout<<"raw retained "<<gotRaw<<" dropped "<<raw.dropped<<"; reduced retained "<<gotReduced<<" dropped "<<reduced.dropped<<"\n";
 std::cout<<"uncontended host p95 off "<<p95(off)<<" ns on "<<p95(on)<<" ns\n";
}
