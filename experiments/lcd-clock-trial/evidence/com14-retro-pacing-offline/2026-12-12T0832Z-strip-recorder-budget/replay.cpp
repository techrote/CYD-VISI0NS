#include "queue.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <chrono>
#include <vector>
using namespace std::chrono;
static uint64_t checksum(const Record* r, uint32_t n) {
 uint64_t v=14695981039346656037ull;
 for(uint32_t i=0;i<n;i++){
   v=(v^r[i].seq)*1099511628211ull;
   v=(v^r[i].phase)*1099511628211ull;
   v=(v^r[i].micros)*1099511628211ull;
 }
 return v;
}
constexpr uint32_t kStripCount=15;
struct Packet {
 uint32_t epoch,first,strip_count,clock_hz,core,pipelined,rows;
 uint32_t oracle;
};
static bool matches(const Packet& p,const Record* r,uint32_t n,uint32_t losses) {
 if(losses || n!=kStripCount || p.strip_count!=n || p.clock_hz!=80000000 ||
    p.rows!=16 || p.pipelined!=1 || p.core!=0 || p.oracle!=0x8aa6c62e) return false;
 for(uint32_t j=0;j<n;j++)
   if(r[j].epoch!=p.epoch || r[j].seq!=p.first+j || r[j].phase!=j ||
     (j && r[j].micros-r[j-1].micros>=20000u))return false;
 return true;
}
int main(){
 std::array<Record,kStripCount> x;
 Packet p{7,UINT32_MAX-6,kStripCount,80000000,0,1,16,0x8aa6c62e};
 for(uint32_t i=0;i<kStripCount;i++)x[i]={p.epoch,p.first+i,i,UINT32_MAX-7000+i*1024};
 assert(matches(p,x.data(),x.size(),0));
 assert(!matches(p,x.data(),x.size()-1,0));
 assert(!matches(p,x.data(),x.size(),1));
 Packet bad=p;bad.rows=8;assert(!matches(bad,x.data(),x.size(),0));
 bad=p;bad.clock_hz=40000000;assert(!matches(bad,x.data(),x.size(),0));
 bad=p;bad.oracle^=1;assert(!matches(bad,x.data(),x.size(),0));
 auto y=x;y[8].phase=4;assert(!matches(p,y.data(),x.size(),0));
 y=x;y[8].epoch++;assert(!matches(p,y.data(),x.size(),0));
 y=x;y[8].micros=y[7].micros-100;assert(!matches(p,y.data(),x.size(),0));
 OptionalTrace<64> q;
 std::vector<uint64_t> off,on;
 uint64_t sum=0;
 // Timed producer burst only; drain outside sample. Not a simulation of Xtensa scheduling.
 for(unsigned block=0;block<4;block++){
  for(unsigned j=0;j<50000;j++){
   bool enabled=block==0||block==3;
   auto t=steady_clock::now();
   if(enabled)for(auto r:x) q.push(r);
   auto e=steady_clock::now();
   (enabled?on:off).push_back(duration_cast<nanoseconds>(e-t).count());
   if(enabled){
    unsigned k=0;while(k<kStripCount && q.pop(y[k]))k++;
    assert(matches(p,y.data(),k,q.dropped));
    sum=(sum^checksum(y.data(),k))*1099511628211ull+static_cast<uint64_t>(j+1);
   }
  }
 }
 auto qtls=[](auto& z){std::sort(z.begin(),z.end());return std::array<uint64_t,3>{z[z.size()/2],z[z.size()*95/100],z[z.size()*99/100]};};
 auto a=qtls(off),b=qtls(on);
 std::cout<<"PASS matched wrap and 8 rejection cases; processed "<<15*on.size()<<" records; loss "<<q.dropped<<" checksum "<<std::hex<<sum<<std::dec<<"\n";
 std::cout<<"host 15-record producer burst OFF p50/p95/p99 "<<a[0]<<"/"<<a[1]<<"/"<<a[2]<<" ns ON "<<b[0]<<"/"<<b[1]<<"/"<<b[2]<<" ns\n";
}
