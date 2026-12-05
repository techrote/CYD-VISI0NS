#include "lumen_marsh.h"
#include "visions/population/common.h"
#include "visions/population/voxel_projection.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <new>

namespace visions { namespace population {
namespace {
constexpr unsigned kSide=128,kCells=kSide*kSide,kMaterialBytes=kCells/2,kImageBytes=320*240;
constexpr unsigned kArenaBytes=kCells+kMaterialBytes+kImageBytes,kMaxDepth=108,kStep=3;
constexpr int kFocal=64,kHorizontalFocal=256,kHorizon=94;
constexpr uint32_t kSeed=0x4c554d4eu,kMaskQ8=32767;
static_assert(kArenaBytes==101376,"native arena contract");
static_assert(kWidth*(kMaxDepth/kStep)==11520,"bounded projection visits");
static_assert(255*kFocal<65536,"exact reciprocal magnitude domain");
constexpr std::array<uint16_t,kMaxDepth+1> reciprocals(){std::array<uint16_t,kMaxDepth+1> r{};for(unsigned z=2;z<=kMaxDepth;++z)r[z]=uint16_t(65536u/z);return r;}
constexpr auto kReciprocal=reciprocals();
enum Material:unsigned {Sky=0,Water=1,Silt=2,Mineral=3,Moss=4,Reed=5,Seep=6,Haze=7};
constexpr SceneInfo kInfo={"lumen-marsh","LUMEN MARSH","Flooded voxel terraces",
 "Low flight through a broad flooded mineral marsh; layered world-space light and near reeds",
 "Channel pace","Eye height",{"Tidal Lanterns","Orchid Mirrors","Cinderfern Dawn"},kArenaBytes,kSeed};
inline int delta(int x,int center){const int d=int((unsigned(x)-unsigned(center))&127u);return d>63?d-128:d;}
int route(uint32_t y){return 64*256+sine(y*2u+11000u)*(6*256)/32768+sine(y*4u+2300u)*(2*256)/32768;}
unsigned smoothNoise(unsigned x,unsigned y,unsigned scale,uint32_t seed){
 const unsigned mask=128u/scale-1u,gx=x/scale,gy=y/scale,fx=x&(scale-1u),fy=y&(scale-1u);
 auto vertex=[&](unsigned a,unsigned b){return (mix(seed^((a&mask)*0x9e3779b9u)^((b&mask)*0x85ebca6bu))>>24)&255u;};
 const unsigned a=vertex(gx,gy)*(scale-fx)+vertex(gx+1,gy)*fx;
 const unsigned b=vertex(gx,gy+1)*(scale-fx)+vertex(gx+1,gy+1)*fx;
 return (a*(scale-fy)+b*fy)/(scale*scale);
}
inline unsigned load(const uint8_t* p,unsigned i){return (p[i>>1]>>((i&1)*4))&15u;}
inline void store(uint8_t* p,unsigned i,unsigned m){auto& v=p[i>>1];v=uint8_t((i&1)?((v&15u)|(m<<4)):((v&240u)|m));}
inline int shadeClamp(int s){return std::max(0,std::min(31,s));}

class LumenMarsh final:public Scene {
 public:
  explicit LumenMarsh(bool oracle,LumenWork* work):oracle_(oracle)
#if !defined(ARDUINO)
  ,work_(work)
#endif
  {(void)work;}
  const SceneInfo& info()const override{return kInfo;}
  bool supportsParallelUpdate()const override{
#if !defined(ARDUINO)
   return work_==nullptr;
#else
   return true;
#endif
  }
  bool init(Arena& arena,uint32_t seed,unsigned preset)override{
   height_=arena.array<uint8_t>(kCells);material_=arena.array<uint8_t>(kMaterialBytes);image_=arena.array<uint8_t>(kImageBytes);
   if(!height_||!material_||!image_||arena.used()!=kArenaBytes)return false;
   seed_=seed?seed:kSeed;preset_=preset%3;frame_=0;y_q8_=14*256;x_q8_=route(y_q8_);horizon_override_=-1;eye_=39;horizon_=kHorizon;max_height_=0;
   bake();view();project(nullptr);return !arena.failed();
  }
  void setHorizonRow(int16_t row,const Parameters& p)override{horizon_override_=row;eye_=eye(p.y);view();project(nullptr);}
  void update(const FrameContext& f)override{advance(f);project(f.compute);}
  void updateBatch(const FrameContext* frames,unsigned count)override{
   if(!count)return;
   for(unsigned i=0;i<count;++i)advance(frames[i]);
   project(frames[count-1].compute);
  }
  void renderSpan(int x,int y,int count,uint16_t* dst,const RenderContext& r)const override{
   const auto* in=image_+unsigned(y)*320u+unsigned(x);for(int i=0;i<count;++i)dst[i]=r.palette[in[i]];
  }
  uint64_t stateHash()const override{
   uint64_t h=hashBytes(height_,kCells);h=hashBytes(material_,kMaterialBytes,h);h=hashBytes(image_,kImageBytes,h);
   for(uint32_t value:{seed_,preset_,frame_,y_q8_,uint32_t(x_q8_),yaw_,uint32_t(eye_),uint32_t(horizon_),uint32_t(horizon_override_)})h=hashWord(h,value);
   return h;
  }
  LumenView inspect()const{return {frame_,preset_,x_q8_,int(y_q8_),eye_,horizon_,height_[((y_q8_>>8)&127)*128u+((unsigned(x_q8_)>>8)&127)],kArenaBytes,sizeof(*this),oracle_,supportsParallelUpdate()};}
 private:
  uint8_t* height_=nullptr;uint8_t* material_=nullptr;uint8_t* image_=nullptr;
  std::array<uint8_t,240> sky_{};
  uint32_t seed_=kSeed,preset_=0,frame_=0,y_q8_=0,yaw_=0;
  int x_q8_=0,eye_=39,horizon_=kHorizon,horizon_override_=-1,max_height_=0;
  bool oracle_=false;
#if !defined(ARDUINO)
  LumenWork* work_=nullptr;
#endif
  int eye(float p)const{return 26+int(unit(p)*26.0f+.5f);}
  void advance(const FrameContext& f){
   horizon_override_=f.horizon_row;eye_=eye(f.params.y);
   const unsigned pace=unsigned(unit(f.params.x)*255+.5f);
   y_q8_=(y_q8_+30u+pace*68u/255u)&kMaskQ8;x_q8_=route(y_q8_);++frame_;view();
  }
  void view(){
   horizon_=horizon_override_>=32&&horizon_override_<=144?horizon_override_:kHorizon;
   const int slope=(route((y_q8_+512u)&kMaskQ8)-route((y_q8_-512u)&kMaskQ8))/4;
   yaw_=uint32_t(std::max(-5200,std::min(5200,slope*40)))&65535u;
   for(unsigned y=0;y<240;++y)sky_[y]=uint8_t(std::max(0,std::min(31,7+int(y)*23/std::max(1,horizon_))));
  }
  void bake(){
   const int width=preset_==1?13:preset_==2?10:11;
   std::memset(material_,0,kMaterialBytes);
   for(unsigned y=0;y<128;++y){const int center=route(y*256u)>>8;
    for(unsigned x=0;x<128;++x){const unsigned i=y*128+x,n=smoothNoise(x,y,16,seed_),fine=smoothNoise(x,y,8,seed_^0xa511e9b3u);
     const int side=delta(int(x),center),d=std::abs(side);unsigned mat=Water;int h=12;
     const unsigned stripe=(x*3u+y*5u+((n>>5)&3u))&31u;
     if(d>width){
      if(d<=width+5){h=17+(d-width)/2+int(n/64);mat=Silt;}
      else if(d<=width+19){const int tier=(d-width-5)/4;h=25+tier*8+int(n/48);h=(h/3)*3;mat=(tier&1)?Moss:Mineral;
       // Long broken veins follow the terraces, rather than screen-space glyphs.
       const bool vein=((x*5u+y*3u+(n>>4))&31u)<2u; if(vein)mat=Seep;
       if(((x^y)&7u)==0u && stripe<7u)mat=Moss;
      }else{
       h=48+int(n/5)+int(fine/32);h=(h/4)*4;mat=Moss;
       if(d>42)h+=10+int(n/14);
       if((stripe<2u)&&((x+y)&15u)<12u)mat=Mineral;
      }
      // Narrow coherent side creeks remain lower than the adjacent terraces.
      const int creek=width+8+sine(y*512u+19000u)/11000;
      if(std::abs(d-creek)<2){h=13;mat=Water;}
      // Sparse clumped reed towers. A heightfield supplies columns, not overhangs.
      const unsigned cluster=mix(seed_^((x>>3)*0x45d9f3bu)^((y>>3)*0x27d4eb2du));
      const int cx=2+int((cluster>>5)&3u),cy=2+int((cluster>>12)&3u);
      const int lx=int(x&7u)-cx,ly=int(y&7u)-cy;
      if(d>width+3&&d<width+20&&mat!=Water&&((cluster>>20)&3u)==0u&&lx*lx+ly*ly<=2){h+=24+int((cluster>>25)&15u);mat=Reed;}
      if(preset_==2&&d>width+12)h+=5;
     }
     h=std::max(8,std::min(120,h));height_[i]=uint8_t(h);max_height_=std::max(max_height_,h);
     // Upper material bit selects a second world-locked detail phase.
     store(material_,i,mat|(((x>>3)^(y>>2))&1u)*8u);
    }
   }
  }
  int baseShade(unsigned material,int h,unsigned wx,unsigned wy,int light)const{
   int s=14+light;
   if(material==Water){const unsigned a=(wx*5u+wy*3u+(frame_>>1))&31u;const unsigned b=(wx*2u-wy*7u+(frame_>>2))&31u;
    s=8+int((a<16?a:31-a)/2)+int((b<16?b:31-b)/3);if((a^b)<3u)s+=4;
   }else if(material==Silt)s=13+(h&3)+light;
   else if(material==Mineral)s=16+light+int(((wx*3u+wy)&7u)<2u)*3;
   else if(material==Moss)s=9+light+int(((wx^wy)&3u)==0u)*4;
   else if(material==Reed)s=3+light/3;
   else if(material==Seep)s=22+light/3+int((wy+frame_/8u)&3u);
   return shadeClamp(s);
  }
  void columns(unsigned begin,unsigned end){
   const int ys=sine(yaw_),yc=sine(yaw_+16384u),budget=(max_height_-eye_)*kFocal;
   for(unsigned x=begin;x<end;++x){
    const int screen=(int(x)*2-319)*32768/kHorizontalFocal;
    const int rx=(ys-yc*screen/32768)/128,ry=(yc+ys*screen/32768)/128;
    int sx=x_q8_,sy=int(y_q8_),ceiling=240,last=kMaxDepth;
    for(int z=kStep;z<=last&&ceiling>0;z+=kStep){sx+=rx*kStep;sy+=ry*kStep;
     const unsigned wx=(unsigned(sx)>>8)&127u,wy=(unsigned(sy)>>8)&127u,i=wy*128+wx;const int h=height_[i],n=(eye_-h)*kFocal;
#if !defined(ARDUINO)
     if(work_)++work_->samples;
#endif
     if(!oracle_&&!voxelVisible(n,z,ceiling-horizon_)){
#if !defined(ARDUINO)
      if(work_)++work_->visibility_rejects;
#endif
      continue;
     }
     const int q=oracle_?n/z:voxelDivideByDepth(n,unsigned(z),kReciprocal[unsigned(z)]),top=std::max(0,horizon_+q);
#if !defined(ARDUINO)
     if(work_)++work_->quotients;
#endif
     if(top>=ceiling)continue;
     const unsigned packed=load(material_,i),material=packed&7u,phase=packed>>3;
#if !defined(ARDUINO)
     if(work_)++work_->material_reads;
#endif
     const int dx=h-height_[wy*128+((wx+1)&127u)],dy=h-height_[((wy+1)&127u)*128+wx];
     const int light=std::max(-7,std::min(9,dx-dy/2+3));
     const int base=baseShade(material,h,wx,wy,light);
     const bool far=z>=75;const unsigned output_material=far?Haze:material;
     for(int row=ceiling-1;row>=top;--row){
      int s=base;const int elevation=eye_-((row-horizon_)*z)/kFocal;
      if(material==Mineral||material==Silt||material==Moss){
       const unsigned a=unsigned(elevation+int(wx*2u+wy)),b=unsigned(elevation*3+int(wx+wy*3u)+int(phase*7u));
       if((a&15u)<2u)s-=6;else if((a&15u)==8u)s+=3;
       if(((a^b)&31u)<2u)s+=4;
      }else if(material==Reed){if(((unsigned(elevation)+wy+phase*3u)&15u)==0)s+=3;}
      else if(material==Seep){if(((unsigned(elevation)+wy+frame_/4u)&7u)<2u)s+=4;}
      if(row==top)s+=material==Reed?2:5;
      if(far)s=12+(s-12)/3;
      image_[unsigned(row)*320u+x]=uint8_t(output_material*32u+unsigned(shadeClamp(s)));
#if !defined(ARDUINO)
      if(work_)++work_->pixels;
#endif
     }
     ceiling=top;
     if(!oracle_)last=voxelLastDepth(last,ceiling-horizon_,budget);
#if !defined(ARDUINO)
     if(work_&&!oracle_)++work_->depth_bounds;
#endif
    }
    for(int row=0;row<ceiling;++row){image_[unsigned(row)*320u+x]=sky_[unsigned(row)];
#if !defined(ARDUINO)
     if(work_)++work_->pixels;
#endif
    }
   }
  }
  void project(ComputeExecutor* compute){
#if !defined(ARDUINO)
   if(work_){++work_->projections;columns(0,320);return;}
#endif
   if(!compute)columns(0,320);else{struct Job{LumenMarsh* scene;} job{this};compute->forRows(320,[](void* opaque,unsigned begin,unsigned end){static_cast<Job*>(opaque)->scene->columns(begin,end);},&job);}
  }
};
}
Scene* makeLumenMarsh(bool direct_oracle,LumenWork* work){return new(std::nothrow)LumenMarsh(direct_oracle,work);}
bool lumenMarshView(const Scene* scene,LumenView& out){if(!scene||std::strcmp(scene->info().id,"lumen-marsh"))return false;out=static_cast<const LumenMarsh*>(scene)->inspect();return true;}
Palette lumenMarshPalette(unsigned preset){
 struct RGB{int r,g,b;};
 static constexpr RGB low[3][8]={
  {{7,8,25},{3,20,32},{12,43,43},{12,58,67},{8,31,24},{2,8,16},{37,60,70},{31,39,66}},
  {{17,6,29},{18,12,35},{25,38,48},{33,48,69},{13,28,38},{5,7,18},{61,40,71},{55,35,68}},
  {{8,11,28},{8,21,35},{43,40,30},{30,62,61},{17,34,23},{9,12,19},{79,45,31},{59,46,57}}};
 static constexpr RGB high[3][8]={
  {{70,91,111},{53,153,155},{97,136,108},{129,228,211},{76,155,105},{24,49,49},{247,211,139},{100,120,144}},
  {{142,104,147},{123,133,183},{139,148,136},{150,216,222},{78,145,132},{32,47,62},{255,183,218},{166,129,166}},
  {{190,145,126},{123,162,161},{188,148,102},{150,222,181},{115,163,96},{48,60,54},{255,213,142},{190,148,139}}};
 Palette p{};preset%=3;
 for(unsigned m=0;m<8;++m)for(unsigned s=0;s<32;++s){const RGB a=low[preset][m],b=high[preset][m];
  p.colors[m*32+s]=rgb565(unsigned(a.r+(b.r-a.r)*int(s)/31),unsigned(a.g+(b.g-a.g)*int(s)/31),unsigned(a.b+(b.b-a.b)*int(s)/31));}
 return p;
}
}}
