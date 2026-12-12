#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
enum class End : uint8_t { Present, Capped, Reset, Aborted };
struct Row {
 uint32_t id, enter, sampled, simDone, presentDone, tail;
 End end;
};
static_assert(sizeof(Row)==28);
template<size_t N> struct Capture{
 std::array<Row,N> rows{};
 uint32_t epoch=0, count=0, dropped=0;
 bool live=false;
 void arm(uint32_t e){assert(!live);epoch=e;count=dropped=0;live=true;}
 void append(Row v){if(!live)return; if(count==N){++dropped;return;} rows[count++]=v;}
 void stop(){live=false;}
 bool usable(uint32_t e)const{
  if(live||epoch!=e||dropped||count<2)return false;
  for(uint32_t i=0;i<count;i++){
   auto r=rows[i]; if(r.end!=End::Present&&r.end!=End::Capped)return false;
   if(!(r.sampled-r.enter<1000000u && r.simDone-r.sampled<1000000u &&
        r.presentDone-r.simDone<1000000u && r.tail-r.presentDone<1000000u))return false;
   if(r.end==End::Capped&&(r.sampled!=r.simDone||r.sampled!=r.presentDone))return false;
   if(i&&(r.id!=rows[i-1].id+1 || r.enter-rows[i-1].tail>=1000000u))return false;
  }
  return true;
 }
};
static Row fast(uint32_t id,uint32_t t){return {id,t,t+9,t+15,t+31,t+33,End::Present};}
int main(){
 Capture<64> c;
 c.arm(4);c.append(fast(0,100)); c.append({1,144,155,155,155,190,End::Capped});c.append(fast(2,192));assert(!c.usable(4));c.stop();
 assert(c.usable(4)&&!c.usable(3));
 auto first=c.rows[0], capped=c.rows[1], last=c.rows[2];
 assert((capped.sampled-first.sampled)==(first.simDone-first.sampled)+(first.presentDone-first.simDone)+(first.tail-first.presentDone)+(capped.enter-first.tail)+(capped.sampled-capped.enter));
 assert((last.sampled-capped.sampled)==(capped.tail-capped.sampled)+(last.enter-capped.tail)+(last.sampled-last.enter));
 c.arm(5);c.append(fast(UINT32_MAX,UINT32_MAX-16));c.append(fast(0,26));c.stop();assert(c.usable(5));
 c.arm(6);for(unsigned i=0;i<65;i++)c.append(fast(i,40*i));c.stop();assert(c.dropped==1&&!c.usable(6));
 c.arm(7);c.append(fast(0,100));c.append(fast(2,150));c.stop();assert(!c.usable(7));
 c.arm(8);c.append(fast(0,100));auto a=fast(1,150);a.end=End::Reset;c.append(a);c.stop();assert(!c.usable(8));
 c.arm(9);c.append(fast(0,100));a=fast(1,150);a.end=End::Capped;c.append(a);c.stop();assert(!c.usable(9));
 c.arm(10);c.append(fast(0,100));a=fast(1,150);a.presentDone=a.simDone-1;c.append(a);c.stop();assert(!c.usable(10));
 std::cout<<"PASS rows=64 record_bytes="<<sizeof(Row)<<" total_capture_bytes="<<sizeof(c)<<" epoch loss wrap cap reset ordering checked\n";
}
