#include "lumen_marsh.h"
#include "visions/population/common.h"
#include "visions/population/voxel_projection.h"
#include <algorithm>
#include <array>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
using namespace visions;using namespace visions::population;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL lumen line%d: %s\n",__LINE__,#x);std::abort();}}while(0)
class Rows final:public ComputeExecutor {
 public:
  Rows(){thread_=std::thread([this]{worker();});}
  ~Rows(){{std::lock_guard<std::mutex> lock(mutex_);stop_=true;}wake_.notify_one();thread_.join();}
  void forRows(unsigned rows,Function fn,void* context)override{
   const unsigned split[]={1,rows/2,rows-1,rows/3};const unsigned mid=split[calls%4];
   {std::lock_guard<std::mutex> lock(mutex_);CHECK(!pending_);fn_=fn;context_=context;begin_=mid;end_=rows;done_=false;pending_=true;}
   wake_.notify_one();fn(context,0,mid);std::unique_lock<std::mutex> lock(mutex_);finish_.wait(lock,[this]{return done_;});++calls;
  }unsigned calls=0;
 private:
  void worker(){for(;;){Function fn;void* context;unsigned b,e;
   {std::unique_lock<std::mutex> lock(mutex_);wake_.wait(lock,[this]{return stop_||pending_;});if(stop_)return;fn=fn_;context=context_;b=begin_;e=end_;pending_=false;}
   fn(context,b,e);{std::lock_guard<std::mutex> lock(mutex_);done_=true;}finish_.notify_one();}}
  std::mutex mutex_;std::condition_variable wake_,finish_;std::thread thread_;bool stop_=false,pending_=false,done_=false;Function fn_=nullptr;void* context_=nullptr;unsigned begin_=0,end_=0;
};
class ReverseRows final:public ComputeExecutor{public:void forRows(unsigned n,Function fn,void* p)override{const unsigned c=n/3;fn(p,c*2,n);fn(p,c,c*2);fn(p,0,c);++calls;}unsigned calls=0;};
struct Instance{
 std::unique_ptr<Scene> scene;std::vector<uint8_t> memory;
 Instance(bool oracle,unsigned preset,uint32_t seed,LumenWork* work=nullptr):scene(makeLumenMarsh(oracle,work)),memory(101376+64,0xa5){CHECK(scene&&scene->info().state_bytes==101376);Arena a(memory.data()+32,101376);CHECK(scene->init(a,seed,preset)&&a.used()==101376);guard();}
 void guard()const{for(unsigned i=0;i<32;++i)CHECK(memory[i]==0xa5&&memory[memory.size()-1-i]==0xa5);}
};
std::vector<uint16_t> render(const Scene& scene,const Palette& p,unsigned pattern=0){
 std::vector<uint16_t> pixels(76800);const auto before=scene.stateHash();RenderContext r{p};
 for(int y=0;y<240;++y){int x=0;while(x<320){const int n=std::min(320-x,1+int((unsigned(x)*13u+unsigned(y)*7u+pattern)%67u));scene.renderSpan(x,y,n,pixels.data()+y*320+x,r);x+=n;}}
 CHECK(scene.stateHash()==before);return pixels;
}
void exact(){Rows worker;ReverseRows reverse;unsigned groups=0,states=0,frames=0;
 for(unsigned preset=0;preset<3;++preset)for(uint32_t seed:{0x4c554d4eu,1u,0xfefd1234u}){
  Instance a(true,preset,seed),b(false,preset,seed),c(false,preset,seed),d(false,preset,seed);auto palette=lumenMarshPalette(preset);CHECK(a.scene->stateHash()==b.scene->stateHash());unsigned step=0;
  for(unsigned group=0;group<32;++group){std::array<FrameContext,4> contexts{};const unsigned count=1+group%4;
   for(unsigned i=0;i<count;++i){auto& f=contexts[i];f.frame=++step;f.time_ms=step*17u;f.params={float((group*29+i*7)%101)/100,float((group*19+i*11)%101)/100};const int horizons[]={-1,32,94,144,25,200};f.horizon_row=int16_t(horizons[(group+i)%6]);
    a.scene->update(f);b.scene->update(f);f.compute=&worker;c.scene->update(f);f.compute=&reverse;CHECK(a.scene->stateHash()==b.scene->stateHash());CHECK(a.scene->stateHash()==c.scene->stateHash());states+=2;}
   d.scene->updateBatch(contexts.data(),count);CHECK(a.scene->stateHash()==d.scene->stateHash());++states;
   auto image=render(*a.scene,palette,group);CHECK(image==render(*b.scene,palette,group+1));CHECK(image==render(*c.scene,palette,group+2));CHECK(image==render(*d.scene,palette,group+3));frames+=3;
   for(auto* instance:{&a,&b,&c,&d}){instance->guard();LumenView v;CHECK(lumenMarshView(instance->scene.get(),v));CHECK(v.eye>v.route_height&&v.route_height==12&&v.horizon>=32&&v.horizon<=144);}
   const auto h=d.scene->stateHash();d.scene->updateBatch(nullptr,0);CHECK(h==d.scene->stateHash());++groups;
  }
  for(int horizon:{32,58,94,144,-1,300}){Parameters p{.75f,.23f};LumenView before,after;CHECK(lumenMarshView(b.scene.get(),before));a.scene->setHorizonRow(int16_t(horizon),p);b.scene->setHorizonRow(int16_t(horizon),p);CHECK(lumenMarshView(b.scene.get(),after));CHECK(before.frame==after.frame&&before.camera_x_q8==after.camera_x_q8&&before.camera_y_q8==after.camera_y_q8);CHECK(a.scene->stateHash()==b.scene->stateHash());CHECK(render(*a.scene,palette)==render(*b.scene,palette));++states;++frames;}
 }CHECK(worker.calls>0&&reverse.calls>0);std::printf("PASS exact groups=%u state_pairs=%u full_RGB565_pairs=%u persistent_worker_calls=%u reverse_partition_calls=%u\n",groups,states,frames,worker.calls,reverse.calls);
}
void math(){uint64_t checks=0;for(unsigned z=3;z<=108;z+=3)for(int n=-16320;n<=16320;++n){CHECK(voxelDivideByDepth(n,z,65536u/z)==n/int(z));++checks;}
 for(int h:{32,94,144})for(int ceiling=1;ceiling<=240;++ceiling)for(unsigned z=3;z<=108;z+=3)for(int n=-16320;n<=16320;n+=127){CHECK(voxelVisible(n,int(z),ceiling-h)==(std::max(0,h+n/int(z))<ceiling));++checks;}
 std::printf("PASS quotient_and_visibility_cases=%llu\n",static_cast<unsigned long long>(checks));}
void guards(){for(size_t bytes:{size_t(0),size_t(16384),size_t(24576),size_t(101375)}){std::vector<uint8_t> memory(bytes+64,0xa5);std::unique_ptr<Scene> s(makeLumenMarsh());Arena arena(memory.data()+32,bytes);CHECK(!s->init(arena,1,0));for(unsigned i=0;i<32;++i)CHECK(memory[i]==0xa5&&memory[memory.size()-1-i]==0xa5);}
 for(unsigned preset=0;preset<3;++preset){LumenWork work{};Instance s(false,preset,0x4c554d4eu,&work);CHECK(!s.scene->supportsParallelUpdate());const auto* heights=s.memory.data()+32;
  for(unsigned y=0;y<128;++y){const int x=(64*256+sine(y*512u+11000u)*(6*256)/32768+sine(y*1024u+2300u)*(2*256)/32768)>>8;CHECK(heights[y*128+unsigned(x)]==12);}
  work={};FrameContext f;f.params.x=std::numeric_limits<float>::quiet_NaN();f.params.y=std::numeric_limits<float>::infinity();s.scene->update(f);CHECK(work.samples<=11520&&work.pixels==76800&&work.projections==1);LumenView v;CHECK(lumenMarshView(s.scene.get(),v));CHECK(v.eye==39);
  std::array<FrameContext,4> contexts{};for(auto& context:contexts){context.params={1,0};context.horizon_row=58;}bool wrapped=false;int previous=v.camera_y_q8;
  for(unsigned group=0;group<100;++group){work={};s.scene->updateBatch(contexts.data(),4);CHECK(work.projections==1&&work.samples<=11520&&work.pixels==76800);CHECK(lumenMarshView(s.scene.get(),v));CHECK(v.eye>v.route_height&&v.route_height==12);if(v.camera_y_q8<previous)wrapped=true;previous=v.camera_y_q8;}CHECK(wrapped);s.guard();}
 std::printf("PASS arena_failures=4 native_guarded_worlds=3 route_cells=384 batch_wrap_groups=300 nonfinite_controls=3\n");}
void preview(int argc,char** argv){CHECK(argc==9);const std::string path=argv[2];const unsigned preset=unsigned(std::stoul(argv[3])),steps=unsigned(std::stoul(argv[4]));const float pace=std::stof(argv[5]),eye=std::stof(argv[6]);const int horizon=std::stoi(argv[7]);const uint32_t seed=uint32_t(std::stoul(argv[8],nullptr,0));
 LumenWork work{};Instance instance(false,preset,seed,&work);FrameContext f;f.params={pace,eye};f.horizon_row=int16_t(horizon);instance.scene->setHorizonRow(int16_t(horizon),f.params);work={};for(unsigned step=0;step<steps;++step){f.frame=step+1;f.time_ms=(step+1)*17;work={};instance.scene->update(f);}auto pixels=render(*instance.scene,lumenMarshPalette(preset));std::ofstream output(path,std::ios::binary);CHECK(output.good());output<<"P6\n320 240\n255\n";for(uint16_t c:pixels){const unsigned char rgb[]={uint8_t(((c>>11)*255+15)/31),uint8_t(((((c>>5)&63)*255)+31)/63),uint8_t(((c&31)*255+15)/31)};output.write(reinterpret_cast<const char*>(rgb),3);}output.close();LumenView v;CHECK(lumenMarshView(instance.scene.get(),v));
 std::printf("{\"scope\":\"NATIVE SOFTWARE ONLY\",\"preset\":%u,\"frames\":%u,\"seed\":%u,\"state_hash\":\"%016llx\",\"frame_hash\":\"%016llx\",\"eye\":%d,\"horizon\":%d,\"camera_x_q8\":%d,\"camera_y_q8\":%d,\"route_height\":%d,\"samples\":%llu,\"visibility_rejects\":%llu,\"quotients\":%llu,\"material_reads\":%llu,\"pixels\":%llu,\"object_bytes\":%zu,\"arena_bytes\":%zu}\n",preset,steps,seed,static_cast<unsigned long long>(instance.scene->stateHash()),static_cast<unsigned long long>(hashBytes(pixels.data(),pixels.size()*2)),v.eye,v.horizon,v.camera_x_q8,v.camera_y_q8,v.route_height,static_cast<unsigned long long>(work.samples),static_cast<unsigned long long>(work.visibility_rejects),static_cast<unsigned long long>(work.quotients),static_cast<unsigned long long>(work.material_reads),static_cast<unsigned long long>(work.pixels),v.object_bytes,v.arena_bytes);
}
int main(int argc,char** argv){if(argc>1&&std::string(argv[1])=="--render"){preview(argc,argv);return 0;}math();guards();exact();std::puts("PASS lumen native exactness/resource bounds; NO TARGET FPS CLAIM");}
