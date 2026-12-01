#include "../src/vcr_pipeline.h"
#include "../src/vcr_gesture.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>
namespace {
void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"FAIL,vcr-pipeline,%s\n",why);std::exit(1);}}
constexpr int W=320,H=240,N=W*16;
uint16_t pixel(int x,int y){return static_cast<uint16_t>(x*7919+y*4153+17);}
struct Rig {
 uint64_t time=0,ready=0;uint32_t cost=20,wire=100;uint16_t *borrow=nullptr;int y=0,rows=0;
 bool active=false,swap=false,split=false,fail_begin=false,fail_wait=false;
 int fail_submit=-1;unsigned begins=0,ends=0,submits=0,waits=0,renders=0;
 std::vector<uint16_t> copy,frame=std::vector<uint16_t>(W*H,0);
 static uint64_t now(void *p){return static_cast<Rig *>(p)->time;}
 static vl::vcr::WorkTimes render(void *p,uint16_t *dst,int y,int rows){
  auto &r=*static_cast<Rig *>(p);check(dst!=r.borrow,"unborrowed render storage");
  if(r.borrow)check(std::equal(r.copy.begin(),r.copy.end(),r.borrow),"in-flight bytes stable");
  auto draw=[&](int a,int b){for(int yy=a;yy<b;++yy)for(int x=0;x<W;++x)dst[yy*W+x]=pixel(x,y+yy);};
  if(r.split&&rows>=2){int half=(rows+1)/2;std::thread t(draw,half,rows);draw(0,half);t.join();}else draw(0,rows);
  ++r.renders;r.time+=r.cost;
  return r.split&&rows>=2?vl::vcr::WorkTimes{r.cost-2,r.cost-3,2,1}:vl::vcr::WorkTimes{r.cost,0,0,0};
 }
 static bool begin(void *p){auto &r=*static_cast<Rig *>(p);check(!r.active&&!r.borrow,"begin ownership");++r.begins;if(r.fail_begin)return false;r.active=true;r.time+=3;return true;}
 static bool submit(void *p,uint16_t *dst,int y,int rows){
  auto &r=*static_cast<Rig *>(p);check(r.active&&!r.borrow,"one outstanding submission");r.time+=11;
  if(static_cast<int>(r.submits)==r.fail_submit)return false;
  r.borrow=dst;r.y=y;r.rows=rows;++r.submits;
  if(r.swap)for(int i=0;i<W*rows;++i)dst[i]=static_cast<uint16_t>((dst[i]>>8)|(dst[i]<<8));
  r.copy.assign(dst,dst+W*rows);r.ready=r.time+r.wire;return true;
 }
 static bool wait(void *p){
  auto &r=*static_cast<Rig *>(p);check(r.borrow,"wait owns buffer");check(std::equal(r.copy.begin(),r.copy.end(),r.borrow),"DMA bytes stable");
  r.time=std::max(r.time,r.ready);++r.waits;
  for(int i=0;i<W*r.rows;++i){uint16_t q=r.borrow[i];r.frame[r.y*W+i]=r.swap?static_cast<uint16_t>((q>>8)|(q<<8)):q;}
  r.borrow=nullptr;return !r.fail_wait;
 }
 static void end(void *p){auto &r=*static_cast<Rig *>(p);check(r.active&&!r.borrow,"end drained");r.active=false;++r.ends;r.time+=5;}
 vl::vcr::TileOps ops(){return {this,now,render,begin,submit,wait,end};}
};
}
int main(){
 using G=vl::vcr::Gesture;vl::vcr::TouchGesture g;
 check(g.update(true,0)==G::None&&g.update(false,100)==G::None,"held startup ignored");
 g.update(true,200);g.update(false,280);check(g.update(false,300)==G::None&&g.update(false,310)==G::NextVariant,"debounced tap");
 check(g.update(false,400)==G::None,"one action per release");g.update(true,500);g.update(false,1400);check(g.update(false,1430)==G::NextPreset,"hold preset");
 g.update(true,1500);g.update(false,1510);check(g.update(false,1540)==G::None,"noise ignored");
 g.update(true,1600);g.update(false,1660);g.update(true,1670);g.update(false,1700);check(g.update(false,1730)==G::NextVariant,"bounce coalesced");
 g.reset();g.update(false,0xfffffff0U);g.update(true,0xfffffff5U);g.update(false,70);check(g.update(false,100)==G::NextVariant,"millis rollover");
 alignas(4)std::array<uint16_t,N+4>a{},b{};unsigned cases=0;
 for(int rows:{1,3,4,7,8,15,16})for(bool split:{false,true})for(bool swap:{false,true})for(uint32_t cost:{5U,100U,500U})for(bool display:{false,true}){
  a.fill(0xa55a);b.fill(0x5aa5);Rig r;r.cost=cost;r.split=split;r.swap=swap;
  auto out=vl::vcr::renderTiles(a.data()+2,b.data()+2,N,W,H,rows,display,r.ops());
  check(out.completed&&!r.active&&!r.borrow,"completed without ownership");check(out.generated_pixels==W*H&&out.raster_us==r.renders*cost,"coverage and accounting");
  check(out.join_us<=out.raster_us&&out.worker_us<=out.raster_us,"nested scopes");
  check(a[0]==0xa55a&&a[1]==0xa55a&&a[N+2]==0xa55a&&a[N+3]==0xa55a,"first guards");
  check(b[0]==0x5aa5&&b[1]==0x5aa5&&b[N+2]==0x5aa5&&b[N+3]==0x5aa5,"second guards");
  if(display){
   check(out.transmitted_pixels==W*H&&out.submissions==r.submits,"wire coverage");check(r.begins==1&&r.ends==1&&r.waits==r.submits,"balanced lifetime");
   check(out.ownership_us>=out.wait_us&&out.submit_us==r.submits*11U,"transfer scopes");
   for(int y=0;y<H;++y)for(int x=0;x<W;++x)check(r.frame[y*W+x]==pixel(x,y),"exact display image");
  }else check(!r.begins&&!r.submits&&!r.waits&&!r.ends&&!out.submit_us&&!out.wait_us&&!out.ownership_us&&!out.transmitted_pixels,"zero LCD calls");
  ++cases;
 }
 for(int f=0;f<4;++f){Rig r;r.fail_begin=f==0;r.fail_wait=f==1;r.fail_submit=f==2?0:f==3?1:-1;
  auto out=vl::vcr::renderTiles(a.data()+2,b.data()+2,N,W,H,8,true,r.ops());check(!out.completed&&!r.active&&!r.borrow,"failure releases");check(r.ends==(f==0?0U:1U),"failure balances end");++cases;}
 for(int i=0;i<8;++i){Rig r;auto ops=r.ops();if(i==5)ops.wait=nullptr;auto *first=i==0?nullptr:a.data()+2;auto *second=i==1?first:b.data()+2;
  auto out=vl::vcr::renderTiles(first,second,i==2?2:N,i==6?2147483647:W,i==7?2147483647:H,i==3?0:i==4?241:8,true,ops);
  check(!out.completed&&!r.begins&&!r.renders,"invalid has no side effects");++cases;}
 std::printf("PASS,vcr-pipeline,cases=%u,scope=native_scheduler_and_borrow_model,physical=NOT-RUN\n",cases);
}
