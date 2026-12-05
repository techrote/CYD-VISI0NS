// Reviewed PR scene; opt-in roster, original renderer retained.
#if defined(VISIONS_PR_SCENES_028_036)
#include "visions/population/common.h"
#include "visions/population/voxel_projection.h"
#include "visions/population/volume_voxel.h"
#include <array>

namespace visions { namespace population {
namespace {
constexpr int Side=64,Mask=63,QMask=32767,Cells=4096,Pixels=kWidth*kHeight;
constexpr unsigned MaxDepth=168;
struct RGB { uint8_t r,g,b; };
struct Theme { RGB sky0,sky1,water,stone,metal,light; int horizon,focal,margin; };
constexpr Theme themes[]={
  {{8,21,46},{121,205,210},{28,112,145},{154,157,148},{112,173,182},{239,233,170},110,84,35},
  {{16,15,44},{188,139,175},{56,80,128},{139,118,158},{182,151,129},{255,216,140},112,74,42},
  {{6,9,29},{89,104,170},{39,60,110},{88,100,161},{123,147,181},{99,249,239},112,80,37},
  {{6,24,32},{120,181,134},{26,103,104},{92,132,83},{142,117,76},{247,229,112},108,78,34},
  {{6,29,53},{120,218,211},{26,132,156},{168,107,139},{175,165,150},{249,213,176},109,78,33},
  {{10,12,39},{99,115,176},{42,80,127},{91,100,160},{133,116,178},{123,250,227},114,72,42},
  {{8,25,57},{131,195,216},{29,102,145},{99,130,156},{162,177,176},{246,211,148},111,84,34},
  {{8,11,25},{114,106,121},{39,78,95},{108,98,107},{159,137,103},{250,196,104},106,86,34},
  {{34,8,17},{225,119,65},{141,36,17},{133,75,53},{173,109,74},{255,221,95},109,84,32}
};
constexpr std::array<uint16_t,MaxDepth+1> reciprocals(){std::array<uint16_t,MaxDepth+1> a{};for(unsigned z=2;z<=MaxDepth;++z)a[z]=uint16_t(65536u/z);return a;}
constexpr auto reciprocal=reciprocals();
int clamp(int n,int a,int b){return std::max(a,std::min(b,n));}
int lerp(int a,int b,int f){return (a*(256-f)+b*f)/256;}
int smooth(int f){return f*f*(768-2*f)/65536;}
int noise(uint32_t seed,unsigned x,unsigned y,unsigned cell){
  const unsigned period=128/cell,gx=x/cell,gy=y/cell;
  const int fx=smooth(int(x%cell*256/cell)),fy=smooth(int(y%cell*256/cell));
  auto n=[&](unsigned a,unsigned b){return int(mix(seed^((a%period)*0x9e3779b9u)^((b%period)*0x85ebca6bu))&255u);};
  return lerp(lerp(n(gx,gy),n(gx+1,gy),fx),lerp(n(gx,gy+1),n(gx+1,gy+1),fx),fy);
}
RGB blend(RGB a,RGB b,int f){return {uint8_t(lerp(a.r,b.r,f)),uint8_t(lerp(a.g,b.g,f)),uint8_t(lerp(a.b,b.b,f))};}
uint16_t pack(RGB c){return rgb565(c.r,c.g,c.b);}
// A column holds 32 independent 8-unit-high occupancy voxels and eight
// 2-bit material bands. Overhangs are finite solids, not ceiling half-spaces.
struct Builder {
  uint32_t bits=0;uint16_t materials=0;
  void add(int lo,int hi,unsigned m){
    const unsigned a=unsigned(clamp(lo,0,256)/8),b=unsigned((clamp(hi,0,256)+7)/8);
    if(a>=b)return;
    bits|=volumeBand(a,b);
    for(unsigned j=a/4;j<=(b-1)/4;++j){const unsigned shift=j*2;materials=uint16_t((materials&~(3u<<shift))|((m&3u)<<shift));}
  }
  void carve(int lo,int hi){const unsigned a=unsigned(clamp(lo,0,256)/8),b=unsigned((clamp(hi,0,256)+7)/8);if(a<b)bits&=~volumeBand(a,b);}
};
// Front-to-back projected spans claim each output pixel exactly once.
// Holes can survive between disjoint solids, unlike a single skyline.
struct Coverage {
  uint32_t free[8]={UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX,65535u};
  int remaining=kHeight,upper=0,lower=kHeight;
  void fill(int top,int bottom,uint8_t code,uint8_t* image,int column){
    top=std::max(top,upper);bottom=std::min(bottom,lower);if(top>=bottom)return;
    for(int w=top/32;w<=(bottom-1)/32;++w){
      uint32_t bits=free[w]&volumeBand(unsigned(std::max(0,top-w*32)),unsigned(std::min(32,bottom-w*32)));
      if(!bits)continue;
      free[w]&=~bits;
      while(bits){const unsigned bit=volumeFirstBit(bits);bits&=bits-1;image[(w*32+int(bit))*kWidth+column]=code;--remaining;}
    }
    if(top==upper){while(upper<lower&&!(free[upper/32]&(uint32_t(1)<<(upper&31))))++upper;}
    if(bottom==lower){while(lower>upper&&!(free[(lower-1)/32]&(uint32_t(1)<<((lower-1)&31))))--lower;}
  }
};
class Volume final:public Scene {
  const unsigned family_;unsigned world_=0;uint32_t seed_=0,frame_=0;
  int x_=0,y_=0,eye_=0,yaw_=0,horizon_=-1;
  uint32_t* occupancy_=nullptr;uint16_t* materials_=nullptr;uint8_t* image_=nullptr;
  uint16_t colors_[256]{};uint16_t sky_[kHeight]{};
  const Theme& theme()const{return themes[world_];}
  int horizon()const{return horizon_<0?theme().horizon:horizon_;}
  int center(int q8)const{const uint32_t p=uint32_t(q8)*2u+((seed_&255u)<<8);return 64*256+sine(p)*3*256/32768+sine(p*2u+12000u)*2*256/32768;}
  int datum(unsigned x)const{x&=127u;if(world_==8)return x<=96?96-int(x*48u/96u):48+int((x-96u)*48u/32u);return world_==1?32:world_==5?24:40;}
  int desiredEye(int q8,float y)const{const unsigned x=unsigned(q8)&QMask;return lerp(datum(x>>8),datum((x>>8)+1),int(x&255u))+theme().margin+int(unit(y)*24.0f+0.5f);}
  static unsigned column(int x,int y){return ((unsigned(y)>>9)&Mask)*Side+((unsigned(x)>>9)&Mask);}
  void build(){
    for(unsigned y=0;y<Side;++y)for(unsigned x=0;x<Side;++x){
      const unsigned wx=x*2+1,wy=y*2+1,i=y*Side+x;
      const int base=datum(wx),d=int(wy)-center(int(wx*256))/256,dist=std::abs(d);
      const int a=noise(seed_,wx,wy,32),b=noise(seed_^0x51ed270bu,wx,wy,8),c=noise(seed_^0x9e3779b9u,wx,wy,4);
      const uint32_t key=mix(seed_^(wx/16)*0x9e3779b9u^(wy/16)*0x85ebca6bu);
      const int lx=int(wx&15u)-8,ly=int(wy&15u)-8,q=std::max(std::abs(lx),std::abs(ly));
      Builder v;const bool ocean=world_==0||world_==1||world_==4||world_==5||world_==6;
      int h=base+(dist>8?std::max(0,a-120)/7+b/64:0);
      if(world_==7||world_==8)h=base+std::min(7,std::max(0,dist-9)/4)*11+b/32;
      v.add(0,h,ocean&&h<=base+4?0u:1u);
      switch(world_){
        case 0: { // Aether Arches: true finite stone rings across open water.
          const int rib=int(wx&31u)-16;
          if(std::abs(rib)<=3)for(int z=6;z<28;++z){const int dz=z*8+4-base-54;const int r=d*d*4+dz*dz;
            if(r>=1900&&r<=3600)v.add(z*8,z*8+8,(z>=19&&((wx+wy)&3u)==1)?3u:2u);}
          if(dist>=21&&dist<=28&&std::abs(rib)<=4)v.add(h,base+96,1);
          break;
        }
        case 1: { // Floating Citadel: islands with hanging tapered undersides and towers.
          const int rx=int(wx&31u)-14-int(key&3u),ry=int(wy&31u)-14-int((key>>2)&3u);
          const int r2=rx*rx+ry*ry;
          const int lift=base+84+int((key>>8)&23u);
          if(dist>10&&r2<100){const int thickness=(100-r2)/5;v.add(lift-thickness,lift+12,1);
            if(r2<32){v.add(lift+12,lift+40+int((key>>17)&15u),2);if(r2<8)v.add(lift+40,lift+63,3);}}
          if((wx&31u)>=10&&(wx&31u)<=17&&dist<=13)v.add(base+84,base+96,2);
          break;
        }
        case 2: { // Halo Gate: successive luminous polygonal rings with open centers.
          const int rib=int(wx&31u)-14;
          if(std::abs(rib)<=2)for(int z=6;z<30;++z){const int dz=z*8+4-base-50;
            const int r=std::max(std::abs(d)*2,std::abs(dz))+std::min(std::abs(d)*2,std::abs(dz))/3;
            if(r>=43&&r<=57)v.add(z*8,z*8+8,(r<=49)?3u:2u);}
          if(dist>17&&q<3)v.add(h,base+26+int(key&31u),2);
          break;
        }
        case 3: { // Lantern Forest: stalks and separate rounded lantern crowns.
          const int radius=4+int((key>>5)&3u),r2=lx*lx+ly*ly;
          if(dist>8&&r2<=radius*radius){const int cap=(radius*radius-r2)/4,top=base+80+int((key>>10)&15u);
            if(r2<=3)v.add(h,top-8,1);
            v.add(top-6-cap,top+8+cap/2,r2<=radius*radius/3?3u:2u);}
          if(dist>8&&c>218)v.add(h,h+8,3);
          break;
        }
        case 4: { // Coral Vaults: porous coral loops and elevated branching plates.
          const int ring=std::abs(int(wx&31u)-16);
          if(ring<=4&&dist<28)for(int z=6;z<26;++z){const int dz=z*8+4-base-51,r=d*d*5+dz*dz;
            if(r>1500&&r<3200&&((z+int(wy/4))%7!=0||ring<2))v.add(z*8,z*8+8,2);}
          if(dist>7&&q<5&&b>136){const int top=base+48+int((key>>8)&15u);if(q<=1)v.add(h,top,1);v.add(top-5,top+8+(5-q)*3,3);}
          break;
        }
        case 5: { // Bioluminescent Drift: suspended spheroidal mineral masses.
          const int rx=int(wx&31u)-16,ry=int(wy&31u)-16,r2=rx*rx+ry*ry;
          const int radius=6+int((key>>5)&3u),mid=base+92+int((key>>9)&31u);
          if(dist>9&&r2<radius*radius){const int t=(radius*radius-r2)/4;v.add(mid-t-8,mid+t+8,b>145?3u:2u);}
          if(dist>10&&q<=1&&a>150)v.add(h,h+25,3);
          break;
        }
        case 6: { // Cobalt Viaduct: finite stone deck and arch-shaped pier openings.
          const int rib=int(wx&31u)-16;
          if(dist<=25&&std::abs(rib)<=5){v.add(base+84,base+99,2);
            const int opening=clamp(22-dist,0,22),arch=base+22+opening*3;
            if(dist>=22)v.add(h,base+84,1);else v.add(arch,base+84,2);}
          if(dist>26&&dist<30&&q<3)v.add(h,base+119,2);
          break;
        }
        case 7: { // Hollow Mountain: multiple finite cave chambers and open skylights.
          const int mountain=std::max(0,34-dist),crest=base+98+mountain*2+a/16;
          const int chamber=base+40+std::max(0,22-dist)*2+b/20;
          if(dist<31&&!(c>213&&dist<9)){v.add(chamber,crest,2);if(b>164&&dist>7)v.add(chamber-16,chamber,3);}
          break;
        }
        default: { // Ember Descent: long downhill route beneath finite volcanic ribs.
          const int rib=int(wx&31u)-16;
          if(std::abs(rib)<=3&&dist<=23){v.add(base+91,base+113,2);if(dist>=18)v.add(h,base+91,1);}
          if(dist>9&&b>176&&q<3)v.add(h,h+25,3);
          if(dist<5)v.add(0,base,0);
          break;
        }
      }
      // Safety corridor only removes voxels around the complete eye-height
      // envelope; it leaves geometry above and below for real overpasses.
      if(dist<=6){v.carve(base+theme().margin-16,base+theme().margin+24+16);}
      occupancy_[i]=v.bits;materials_[i]=v.materials;
    }
  }
  void buildColors(){
    const auto& t=theme();const RGB base[]={t.water,t.stone,t.metal,t.light};
    for(unsigned floating=0;floating<2;++floating)for(unsigned m=0;m<4;++m)for(int s=0;s<31;++s){
      const RGB dark=blend(base[m],RGB{5,8,17},110),mist=blend(t.sky1,dark,85);
      RGB c=s<8?blend(mist,dark,s*32):s<20?blend(dark,base[m],(s-8)*23):blend(base[m],RGB{255,245,224},(s-20)*14);
      if(floating)c=blend(c,base[m],20);
      colors_[floating*128+1+m*31+unsigned(s)]=pack(c);
    }
  }
  void buildSky(){for(int y=0;y<kHeight;++y)sky_[y]=pack(blend(theme().sky0,theme().sky1,clamp(y*255/std::max(1,horizon()),0,255)));}
  void columns(unsigned begin,unsigned work_end,bool parallel){
    const int dx=sine(uint32_t(yaw_)+16384u),dy=sine(uint32_t(yaw_)),hor=horizon(),focal=theme().focal;
    for(unsigned work=begin;work<work_end;++work){
      const int x=int(voxelColumn(work,parallel,false)),rx=(dx-dy*(x-kWidth/2)/190)/128,ry=(dy+dx*(x-kWidth/2)/190)/128;
      uint32_t sx=uint32_t(x_+rx*2),sy=uint32_t(y_+ry*2);Coverage visible;
      for(unsigned z=2;z<=MaxDepth&&visible.remaining;++z){
        const unsigned wx=(sx>>9)&Mask,wy=(sy>>9)&Mask,i=wy*Side+wx;sx+=uint32_t(rx);sy+=uint32_t(ry);
        uint32_t bits=occupancy_[i];
        while(bits){
          const unsigned lo=volumeFirstBit(bits),hi=volumeRunEnd(bits,lo);bits&=~volumeBand(lo,hi);
          // Group contiguous material bands inside the finite occupied run.
          // The occupancy shape and front-to-back ordering remain unchanged.
          unsigned start=lo;
          while(start<hi){
            const unsigned m=(materials_[i]>>((start/4u)*2u))&3u;
            unsigned end=std::min(hi,(start/4u+1u)*4u);
            while(end<hi&&((materials_[i]>>((end/4u)*2u))&3u)==m)end=std::min(hi,end+4u);
            const unsigned low=start;start=end;
            const int nTop=(eye_-int(end)*8)*focal,nBottom=(eye_-int(low)*8)*focal;
            if(!voxelVisible(nTop,int(z),visible.lower-hor)||!voxelVisible(-nBottom,int(z),hor-visible.upper))continue;
            const int top=hor+voxelDivideByDepth(nTop,z,reciprocal[z]),bottom=hor+voxelDivideByDepth(nBottom,z,reciprocal[z]);
            if(top>=bottom)continue;
            const uint32_t face=uint32_t(1)<<(end-1u);
            const int nx=(occupancy_[wy*Side+((wx+1u)&Mask)]&face)?0:1;
            const int ny=(occupancy_[((wy+1u)&Mask)*Side+wx]&face)?0:1;
            int shade=18+nx*5-ny*3+int((wx*3u+wy*7u+end)&3u);
            if(m==0||m==3)shade+=sine(wx*3100u+wy*1900u+frame_*(m==3?53u:31u))/4096;
            shade=clamp(voxelFog(shade,4,clamp((int(z)-36)*2,0,224)),0,30);
            const uint8_t code=uint8_t((lo?128u:0u)+1u+m*31u+unsigned(shade));
            visible.fill(top,bottom,code,image_,x);
          }
        }
      }
    }
  }
  void project(ComputeExecutor* worker){std::fill(image_,image_+Pixels,uint8_t(0));buildSky();if(!worker){columns(0,kWidth,false);return;}worker->forRows(kWidth,[](void* p,unsigned a,unsigned b){static_cast<Volume*>(p)->columns(a,b,true);},this);}
  bool safe(int x,int y,int eye)const{
    const unsigned lo=unsigned(clamp(eye-9,0,255)/8),hi=unsigned(clamp(eye+9,0,255)/8+1);
    return !(occupancy_[column(x,y)]&volumeBand(lo,hi));
  }
 public:
  explicit Volume(unsigned family):family_(family){}
  const SceneInfo& info()const override{return kInfo[VolumeRelicsIndex+family_];}
  bool supportsParallelUpdate()const override{return true;}
  bool init(Arena& a,uint32_t seed,unsigned preset)override{
    occupancy_=a.array<uint32_t>(Cells);materials_=a.array<uint16_t>(Cells);image_=a.array<uint8_t>(Pixels);
    if(!occupancy_||!materials_||!image_)return false;
    world_=family_*3+preset%3;seed_=seed?seed:info().default_seed;frame_=0;horizon_=-1;x_=9*256;y_=center(x_);eye_=desiredEye(x_,0.5f);
    yaw_=clamp((center(x_+256)-center(x_-256))*18,-5000,5000);build();buildColors();project(nullptr);return !a.failed()&&safe(x_,y_,eye_);
  }
  // Simulation never reads the projected image. Keep every camera/control
  // context, then rebuild the final cache once. This method also compiles
  // against pre-batch Scene headers; it overrides the newer virtual hook.
  void advance(const FrameContext& f) {
    const int step=9+int(unit(f.params.x)*12.0f+0.5f),nx=(x_+step)&QMask,ny=center(nx),ne=clamp(desiredEye(nx,f.params.y),eye_-2,eye_+2);
    if(safe(nx,ny,ne)){x_=nx;y_=ny;eye_=ne;}yaw_=clamp((center(x_+256)-center(x_-256))*18,-5000,5000);
    horizon_=f.horizon_row>=32?clamp(f.horizon_row,32,144):-1;++frame_;
  }
  void update(const FrameContext& f) override { advance(f); project(f.compute); }
  void updateBatch(const FrameContext* frames,unsigned count) {
    if(!count)return;
    for(unsigned i=0;i<count;++i)advance(frames[i]);
    project(frames[count-1].compute);
  }
  void setHorizonRow(int16_t row,const Parameters&)override{horizon_=row>=32?clamp(row,32,144):-1;project(nullptr);}
  void renderSpan(int x,int y,int count,uint16_t* dst,const RenderContext& r)const override{
    const int sunx=world_==2||world_==5?230:246,suny=world_==1?44:29,rad=world_==1?22:world_==8?18:12;
    const uint16_t sun=colors_[1+3*31+27];
    for(int k=0;k<count;++k){const int px=x+k;const unsigned code=image_[y*kWidth+px];
      if(code){const unsigned m=((code&127u)-1u)/31u;dst[k]=m==3?mix565(colors_[code],r.palette[220],40):colors_[code];continue;}
      uint16_t c=sky_[y];const int a=px-sunx,b=y-suny,d=a*a+b*b;
      if(d<rad*rad)c=mix565(sun,colors_[1+2*31+17],unsigned(clamp(55+a*3+b*3,0,160)));
      else if(d<(rad+8)*(rad+8))c=mix565(c,sun,72);
      if((world_==1||world_==2||world_==5)&&y<90&&(px&3)==1&&(y&3)==1&&(mix(seed_+unsigned(px)*71u+unsigned(y)*319u)&63u)==0)c=sun;
      dst[k]=c;
    }
  }
  uint64_t stateHash()const override{uint64_t h=hashBytes(occupancy_,Cells*sizeof(uint32_t));h=hashBytes(materials_,Cells*sizeof(uint16_t),h);h=hashBytes(image_,Pixels,h);
    h=hashWord(h,world_);h=hashWord(h,seed_);h=hashWord(h,frame_);h=hashWord(h,unsigned(x_));h=hashWord(h,unsigned(y_));h=hashWord(h,unsigned(eye_));h=hashWord(h,unsigned(yaw_));return hashWord(h,unsigned(horizon_));}
#if !defined(ARDUINO)
  void audit(VolumeAudit& a)const{const auto i=column(x_,y_);a={x_,y_,eye_,i,occupancy_[i],frame_};}
#endif
};
static_assert(Cells*6+Pixels==101376,"arena accounting");
static_assert(sizeof(Volume)<1152,"bounded object");
}
Scene* makeVolumeRelics(){return new(std::nothrow)Volume(0);}
Scene* makeVolumeLife(){return new(std::nothrow)Volume(1);}
Scene* makeVolumeHorizons(){return new(std::nothrow)Volume(2);}
#if !defined(ARDUINO)
bool volumeCoverageOracle(){
  // Compare the actual visibility writer against a scalar nearest-span oracle.
  std::array<uint8_t,Pixels> image{};
  uint32_t rng=0x564f4c55u;
  for(unsigned trial=0;trial<128;++trial){
    image.fill(0);std::array<uint8_t,kHeight> ref{};Coverage c;
    for(unsigned j=0;j<128;++j){
      int a=int(random32(rng)%320)-40,b=int(random32(rng)%320)-40;
      if(a>b)std::swap(a,b);
      const uint8_t code=uint8_t(j+1);c.fill(a,b,code,image.data(),17);
      int remaining=0;
      for(int y=0;y<kHeight;++y){if(!ref[y]&&y>=a&&y<b)ref[y]=code;if(!ref[y])++remaining;if(ref[y]!=image[y*kWidth+17])return false;}
      if(c.remaining!=remaining)return false;
    }
    for(int y=0;y<kHeight;++y)for(int x=0;x<kWidth;++x)if(x!=17&&image[y*kWidth+x])return false;
  }
  return true;
}
bool inspectVolume(const Scene& s,VolumeAudit& a){if(&s.info()!=&kInfo[VolumeRelicsIndex]&& &s.info()!=&kInfo[VolumeLifeIndex]&& &s.info()!=&kInfo[VolumeHorizonsIndex])return false;static_cast<const Volume&>(s).audit(a);return true;}
#endif
}}

#endif
