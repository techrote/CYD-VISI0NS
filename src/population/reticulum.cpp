#include "visions/population/common.h"
#include "visions/population/chemotaxis.h"
#include "visions/compute.h"

namespace visions { namespace population {
// An independent artistic chemotaxis model inspired by Jeff Jones's particle
// network research (author preprint arXiv:1503.06579v1). No source or assets
// were copied. All sensing reads a single immutable field per system step.
void diffuseTrail8Rows(const uint8_t* field,uint8_t* next,int width,int height,uint8_t retention,unsigned begin,unsigned end){
    for(int y=int(begin);y<int(end);++y){
      const int ym=(y?y-1:height-1)*width,yp=(y+1<height?y+1:0)*width,row=y*width;
      for(int x=0;x<width;++x){
        const int xm=x?x-1:width-1,xp=x+1<width?x+1:0;
        const unsigned sum=field[ym+xm]+field[ym+x]+field[ym+xp]+field[row+xm]+field[row+x]+field[row+xp]+field[yp+xm]+field[yp+x]+field[yp+xp];
        next[row+x]=uint8_t(sum*retention/2304u);
      }
    }
 }
void diffuseTrail8(const uint8_t* field,uint8_t* next,int width,int height,uint8_t retention){
  diffuseTrail8Rows(field,next,width,height,retention,0,unsigned(height));
}
namespace {
constexpr int W=160,H=120,N=W*H,A=2048;
struct Agent { uint16_t x,y,heading; };
static_assert(sizeof(Agent)==6,"Chemotaxis Arena accounting requires six-byte agents");
class Reticulum final : public Scene {
  uint8_t *field=nullptr, *next=nullptr, *occupied=nullptr;
  Agent* agents=nullptr;
  uint32_t rng=0,steps=0;
  unsigned preset=0, active=A;
  bool taken(int i) const {return (occupied[i>>3]&(1u<<(i&7)))!=0;}
  void set(int i,bool v){if(v)occupied[i>>3]|=uint8_t(1u<<(i&7));else occupied[i>>3]&=uint8_t(~(1u<<(i&7)));}
  int wrapped(int v,int maximum)const{return v<0?v+maximum:v>=maximum?v-maximum:v;}
  int sense(const Agent& p,uint32_t angle,int distance) const {
    const int x=wrapped(int(p.x)+sine(angle+16384u)*distance/32768,W*256)>>8;
    const int y=wrapped(int(p.y)+sine(angle)*distance/32768,H*256)>>8;
    return field[y*W+x];
  }
 public:
  const SceneInfo& info() const override { return kInfo[ReticulumIndex]; }
  bool init(Arena& arena, uint32_t seed, unsigned p) override {
    field=arena.array<uint8_t>(N);next=arena.array<uint8_t>(N);
    occupied=arena.array<uint8_t>(N/8);agents=arena.array<Agent>(A);
    if(!field||!next||!occupied||!agents)return false;
    preset=p%3;rng=seed;steps=0;active=preset==0?1536u:preset==1?1280u:2048u;
    for(unsigned i=0;i<active;++i){
      int at=0;bool found=false;
      for(unsigned attempt=0;attempt<32;++attempt){
        const uint32_t r=random32(rng);
        at=int((r>>16)%120u)*160+int(r%160u);
        if(!taken(at)){found=true;break;}
      }
      // A finite fallback finds a free site because at most 2,047 of the
      // 19,200 cells can be occupied while initialising the next agent.
      if(!found)for(int scan=0;scan<N;++scan){
        if(!taken(at)){found=true;break;}
        if(++at==N)at=0;
      }
      if(!found)return false;
      set(at,true);
      agents[i]={uint16_t((at%160)*256+128),uint16_t((at/160)*256+128),uint16_t(random32(rng))};
    }
    FrameContext frame;
    for(int i=0;i<80;++i)update(frame);
    return true;
  }
  void update(const FrameContext& frame) override {
    const float px=unit(frame.params.x),py=unit(frame.params.y);
    const unsigned retention=unsigned(232+py*20);
    if(frame.compute){
      struct Job {const uint8_t* input;uint8_t* output;uint8_t retention;};
      Job job{field,next,uint8_t(retention)};
      frame.compute->forRows(H,[](void* context,unsigned begin,unsigned end){
        const auto& j=*static_cast<const Job*>(context);
        diffuseTrail8Rows(j.input,j.output,W,H,j.retention,begin,end);
      },&job);
    }else diffuseTrail8(field,next,W,H,uint8_t(retention));
    const int distance=int((preset==1?6:3)+px*11)*256;
    const int sensor_angle=preset==0?8192:preset==1?2731:16384;
    const int turn=preset==2?4096:8192;
    const int speed=preset==2?300:256;
    const unsigned offset=random32(rng)&2047u;
    // Odd stride visits every slot once, with a changing deterministic origin.
    // Sensors read only field; deposits enter the diffused destination.
    for(unsigned n=0;n<A;++n){
      const unsigned i=(offset+n*527u)&2047u;
      if(i>=active)continue;
      Agent& p=agents[i];
      const int f=sense(p,p.heading,distance),l=sense(p,uint32_t(p.heading-sensor_angle),distance),r=sense(p,uint32_t(p.heading+sensor_angle),distance);
      int angle=p.heading;
      if(f<l && f<r)angle+=(random32(rng)&1u)?turn:-turn;
      else if(l>f && l>r)angle-=turn;
      else if(r>f && r>l)angle+=turn;
      const int nx=wrapped(int(p.x)+sine(uint32_t(angle)+16384u)*speed/32768,W*256);
      const int ny=wrapped(int(p.y)+sine(uint32_t(angle))*speed/32768,H*256);
      const int before=(p.y>>8)*W+(p.x>>8),after=(ny>>8)*W+(nx>>8);
      if(after!=before && taken(after)){p.heading=uint16_t(random32(rng));continue;}
      set(before,false);set(after,true);p.x=uint16_t(nx);p.y=uint16_t(ny);p.heading=uint16_t(angle);
      next[after]=uint8_t(std::min(255u,unsigned(next[after])+45u));
    }
    std::swap(field,next);++steps;
  }
  bool supportsParallelUpdate() const override {return true;}
  void renderSpan(int x,int y,int count,uint16_t* dst,const RenderContext& r) const override {
    for(int k=0;k<count;++k){
      const unsigned value=sample2(field,x+k,y),shoulder=value*255u/(value+45u);
      dst[k]=dim565(r.palette[24u+shoulder*225u/255u],std::min(255u,value*6u));
    }
  }
  uint64_t stateHash() const override {
    uint64_t h=hashBytes(field,N);h=hashBytes(occupied,N/8,h);
    h=hashBytes(agents,sizeof(Agent)*active,h);h=hashWord(h,rng);
    h=hashWord(h,preset);return hashWord(h,steps);
  }
};
} // namespace
Scene* makeReticulum(){return new(std::nothrow) Reticulum;}
}} // namespace visions::population
