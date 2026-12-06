#include "visions/population/common.h"
#include "visions/population/voxel_projection.h"
#include "visions/population/volume_voxel.h"
#include "visions/population/vault_voxel.h"
#include <array>

namespace visions { namespace population {
namespace {
constexpr int Side=64,Mask=63,QMask=32767,Cells=4096,Pixels=kWidth*kHeight;
constexpr unsigned MaxDepth=168;
struct RGB { uint8_t r,g,b; };
struct Theme { RGB sky0,sky1,water,stone,metal,light; int horizon,focal,margin; };
constexpr Theme themes[]={
  {{4,8,18},{39,61,77},{22,68,95},{83,99,122},{110,131,155},{86,219,255},108,87,36},
  {{16,4,12},{108,49,37},{168,32,9},{91,65,63},{145,108,76},{255,190,53},108,83,34},
  {{3,14,17},{53,100,77},{31,86,77},{72,104,73},{104,141,89},{164,251,118},104,79,35},
  {{10,28,48},{151,198,186},{24,113,147},{161,149,119},{191,172,124},{251,221,133},106,74,39},
  {{5,21,47},{114,176,203},{23,111,151},{96,124,164},{140,176,198},{138,247,250},107,79,34},
  {{12,8,26},{106,79,112},{40,72,122},{100,88,110},{164,140,143},{250,190,93},108,80,35},
  {{11,14,31},{108,131,152},{38,105,133},{120,102,103},{167,131,104},{255,213,112},102,88,35},
  {{5,16,37},{118,184,220},{24,100,147},{116,156,189},{186,225,235},{116,247,255},100,90,34},
  {{28,6,16},{145,65,48},{169,35,12},{107,65,67},{176,112,78},{255,193,47},102,84,35}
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
  void fill(int top,int bottom,uint8_t code,uint8_t* image,int column,uint8_t edgeCode=0){
    const int edge=top;
    top=std::max(top,upper);bottom=std::min(bottom,lower);if(top>=bottom)return;
    for(int w=top/32;w<=(bottom-1)/32;++w){
      uint32_t bits=free[w]&volumeBand(unsigned(std::max(0,top-w*32)),unsigned(std::min(32,bottom-w*32)));
      if(!bits)continue;
      free[w]&=~bits;
      while(bits){const unsigned bit=volumeFirstBit(bits);bits&=bits-1;const int y=w*32+int(bit);image[y*kWidth+column]=edgeCode&&y==edge?edgeCode:code;--remaining;}
    }
    if(top==upper){while(upper<lower&&!(free[upper/32]&(uint32_t(1)<<(upper&31))))++upper;}
    if(bottom==lower){while(lower>upper&&!(free[(lower-1)/32]&(uint32_t(1)<<((lower-1)&31))))--lower;}
  }
};
class Vault final:public Scene {
  const unsigned family_;unsigned world_=0;uint32_t seed_=0,frame_=0;
  int x_=0,y_=0,eye_=0,yaw_=0,horizon_=-1;
  uint32_t* occupancy_=nullptr;uint16_t* materials_=nullptr;uint8_t* image_=nullptr;
  uint16_t colors_[256]{};uint16_t sky_[kHeight]{};
  const Theme& theme()const{return themes[world_];}
  int horizon()const{return horizon_<0?theme().horizon:horizon_;}
  int center(int q8)const{const uint32_t p=uint32_t(q8)*2u+((seed_&255u)<<8);return 64*256+sine(p)*3*256/32768+sine(p*2u+12000u)*2*256/32768;}
  int datum(unsigned x)const{
    x&=127u;
    const int fall=world_==6?56:world_==7?48:world_==8?64:0;
    if(fall)return x<=96?104-int(x*unsigned(fall)/96u):104-fall+int((x-96u)*unsigned(fall)/32u);
    return world_==1?32:world_==3?24:40;
  }
  int desiredEye(int q8,float y)const{const unsigned x=unsigned(q8)&QMask;return lerp(datum(x>>8),datum((x>>8)+1),int(x&255u))+theme().margin+int(unit(y)*24.0f+0.5f);}
  static unsigned column(int x,int y){return ((unsigned(y)>>9)&Mask)*Side+((unsigned(x)>>9)&Mask);}
  void build(){
    for(unsigned y=0;y<Side;++y)for(unsigned x=0;x<Side;++x){
      const unsigned wx=x*2+1,wy=y*2+1,i=y*Side+x;
      const int base=datum(wx),d=int(wy)-center(int(wx*256))/256,dist=std::abs(d);
      const int a=noise(seed_,wx,wy,32),b=noise(seed_^0x51ed270bu,wx,wy,8),c=noise(seed_^0x9e3779b9u,wx,wy,4);
      const uint32_t key=mix(seed_^(wx/16)*0x9e3779b9u^(wy/16)*0x85ebca6bu);
      const int lx=int(wx&15u)-8,ly=int(wy&15u)-8,q=std::max(std::abs(lx),std::abs(ly));
      const int rib=std::abs(int(wx&31u)-16);
      const bool wet=world_==1||world_==3||world_==4||world_==7||world_==8;
      int h=base+(dist>8?std::max(0,a-115)/9+b/64:0);
      if(world_==0||world_==2||world_>=6)h=base+std::min(7,std::max(0,dist-9)/4)*(world_==7?9:10)+b/48;
      // Keep the complete camera-altitude envelope in open space. The base
      // ground remains intact even where finite decks span above the route.
      if(dist<=7)h=base;
      Builder v;v.add(0,h,wet&&h<=base+4?0u:1u);
      switch(world_){
        case 0: { // Basalt Catacombs: broad chambers, side niches and solid arches.
          const int vault=base+88+std::max(0,24-dist)*2;
          if(dist<=32&&!(c>221&&dist<10)){
            const int underside=vault+(rib>5?b/24:0);
            v.add(underside,base+164+a/18,1);
          }
          if(rib<=3&&dist<=28){
            const int spring=base+28+std::max(0,28-dist)*3;
            v.add(spring,vault+16,2);
          }
          if(dist>=13&&dist<23&&q<=2){v.add(h,base+56,2);v.add(base+56,base+70,3);}
          break;
        }
        case 1: { // Ember Foundry: furnace stacks, raised platforms, luminous molten channels.
          const int hx=std::abs(int(wx&31u)-16),hy=std::abs(dist-25);
          if(hx<=7&&hy<=8){
            const int t=std::max(hx,hy);
            v.add(h,base+65+int((key>>6)&15u)+(7-t)*4,2);
            if(t>=4&&t<=6)v.add(base+32,base+52,3);
            if(t<=2){v.add(base+82,base+137,1);v.add(base+137,base+149,3);}
          }
          if(rib<=4&&dist<=30){v.add(base+100,base+113,2);
            if(dist>=20&&dist<=24)v.add(h,base+100,2);
            if(dist<=14&&(wx&7u)<=3)v.add(base+92,base+100,3);}
          if(dist>8&&dist<13&&(wx&15u)<=3)v.add(h,base+28,3);
          break;
        }
        case 2: { // Viridian Rootvault: branching organic pillars and porous crowns.
          const int radius=5+int((key>>5)&3u),r2=lx*lx+ly*ly;
          if(dist>9&&r2<=radius*radius){
            const int top=base+86+int((key>>10)&15u),thick=(radius*radius-r2)/4;
            if(r2<=5)v.add(h,top,1);
            v.add(top-9-thick,top+9+thick/2,2);
            if(r2>8&&r2<radius*radius/2&&c>140)v.add(top-16-thick,top-9-thick,3);
          }
          if(rib<=4&&dist<=22){const int arch=base+45+std::max(0,23-dist)*3;
            v.add(arch,arch+15,2);if(dist>=18)v.add(h,arch,1);}
          if(dist>8&&q<=2&&c>184)v.add(h,h+18,3);
          break;
        }
        case 3: { // Sunken Ziggurats: open flooded plazas, stepped temple terraces.
          const int tx=std::abs(int(wx&31u)-16),ty=std::abs(dist-28);
          const int t=std::max(tx,ty);
          if(t<=12){
            const int tier=(12-t)/3;
            v.add(h,base+18+tier*17,1);
            if(t<=3)v.add(base+80,base+104,2);
            if(t<=1)v.add(base+104,base+120,3);
          }
          if(rib<=3&&dist<=18){v.add(base+96,base+108,2);
            if(dist>=15)v.add(h,base+96,1);}
          if(dist>9&&dist<=14&&q<3){v.add(h,base+32,2);v.add(base+32,base+48,3);}
          break;
        }
        case 4: { // Sapphire Aqueduct: connected elevated channels with pier openings.
          if(dist>=17&&dist<=23){v.add(base+92,base+108,2);
            if(rib<=3)v.add(h,base+92,1);
            if(dist==19||dist==21)v.add(base+108,base+116,3);}
          if(rib<=3&&dist<=23){
            const int arch=base+32+std::max(0,24-dist)*3;
            v.add(arch,base+111,2);
            if(dist>=20)v.add(h,base+92,1);
          }
          if(dist>=28&&dist<=33&&q<3){v.add(h,base+86,1);v.add(base+86,base+101,3);}
          break;
        }
        case 5: { // Obsidian Arcade: ornamented solid gates, window bays and spires.
          if(rib<=3&&dist<=29){
            const int vault=base+38+std::max(0,30-dist)*3;
            v.add(vault,vault+18,2);
            if(dist>=25)v.add(h,vault,1);
            if(rib<=1&&dist<=12)v.add(vault+18,vault+27,3);
          }
          if(dist>13&&q<=5){const int top=base+24+(6-q)*10;
            v.add(h,top,1);
            if(q<=2)v.add(top,top+24+int(key&15u),2);
            if(q<=1)v.add(top+24,top+42,3);
          }
          if(dist>=16&&dist<=20&&(wx&15u)>=5&&(wx&15u)<=9)v.add(base+91,base+107,2);
          break;
        }
        case 6: { // Faultline Descent: terraced mineral canyon and broken overpasses.
          if(dist>=12&&dist<=26&&rib<=3){
            const int deck=base+82+std::max(0,24-dist);
            v.add(deck,deck+15,2);
            if(dist>=22)v.add(h,deck,1);
          }
          if(rib<=2&&dist<16)v.add(base+98,base+111,2);
          if(dist>10&&b>165&&q<=3){v.add(h,h+26,1);if(c>165)v.add(h+26,h+40,3);}
          break;
        }
        case 7: { // Glacier Maw: interlocking ice ridges, finite ice bridges and crystals.
          const int thickness=13+b/22;
          if(dist<28&&rib<=4){
            const int underside=base+53+std::max(0,26-dist)*2;
            v.add(underside,underside+thickness,2);
            if(dist>=24)v.add(h,underside,1);
          }
          if(dist>=10&&q<4&&c>130){
            const int peak=base+26+(4-q)*13+int(key&7u);
            v.add(h,peak,2);if(q<=1)v.add(peak,peak+14,3);
          }
          if(dist>=12&&dist<=19&&rib>=9)v.add(base+94,base+106,2);
          break;
        }
        default: { // Furnace Deep: descent under solid lava-rock lintels and gantries.
          if(rib<=4&&dist<=29){
            const int vault=base+58+std::max(0,29-dist)*2;
            v.add(vault,vault+20,2);
            if(dist>=23)v.add(h,vault,1);
            if(dist<=12&&rib<=1)v.add(vault+20,vault+29,3);
          }
          if(dist>=16&&dist<23&&q<=3){v.add(h,base+64,1);v.add(base+64,base+80,3);}
          if(dist>=12&&dist<=16&&(wx&15u)>=3&&(wx&15u)<=9)v.add(base+91,base+105,2);
          break;
        }
      }
      if(dist<=7)v.carve(base+theme().margin-16,base+theme().margin+24+16);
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
            // Local occupancy-derived exposure, contact shading and stylised
            // emissive neighbour contribution; no secondary ray or extra map.
            const unsigned west=wy*Side+((wx-1u)&Mask),north=((wy-1u)&Mask)*Side+wx;
            const unsigned east=wy*Side+((wx+1u)&Mask),south=((wy+1u)&Mask)*Side+wx;
            const int enclosed=int(!nx)+int(!ny)+int(bool(occupancy_[west]&face))+int(bool(occupancy_[north]&face));
            int shade=20+nx*4-ny*2-enclosed+int((wx*3u+wy*7u+end)&3u);
            if(m==0)shade+=sine(wx*3100u+wy*1900u+frame_*31u)/4096;
            if(m==3)shade=25+sine(wx*3100u+wy*1900u+frame_*53u)/8192;
            else if(z<72){
              const unsigned shift=((end-1u)/4u)*2u;
              auto emits=[&](unsigned cell){return (occupancy_[cell]&face)&&((materials_[cell]>>shift)&3u)==3u;};
              shade+=int(emits(east))+int(emits(south))+int(emits(west))+int(emits(north));
            }
            shade=clamp(voxelFog(shade,m==3?8:4,clamp((int(z)-36)*2,0,224)),0,30);
            const unsigned band=(lo?128u:0u)+1u+m*31u;
            const uint8_t code=uint8_t(band+unsigned(shade));
            const uint8_t edge=uint8_t(band+unsigned(std::min(30,shade+(m==2||m==3?3:1))));
            visible.fill(top,bottom,code,image_,x,edge);
          }
        }
      }
    }
  }
  void project(ComputeExecutor* worker){std::fill(image_,image_+Pixels,uint8_t(0));buildSky();if(!worker){columns(0,kWidth,false);return;}worker->forRows(kWidth,[](void* p,unsigned a,unsigned b){static_cast<Vault*>(p)->columns(a,b,true);},this);}
  bool safe(int x,int y,int eye)const{
    const unsigned lo=unsigned(clamp(eye-9,0,255)/8),hi=unsigned(clamp(eye+9,0,255)/8+1);
    return !(occupancy_[column(x,y)]&volumeBand(lo,hi));
  }
 public:
  explicit Vault(unsigned family):family_(family){}
  const SceneInfo& info()const override{return kInfo[VaultDepthsIndex+family_];}
  bool supportsParallelUpdate()const override{return true;}
  bool init(Arena& a,uint32_t seed,unsigned preset)override{
    occupancy_=a.array<uint32_t>(Cells);materials_=a.array<uint16_t>(Cells);image_=a.array<uint8_t>(Pixels);
    if(!occupancy_||!materials_||!image_)return false;
    world_=family_*3+preset%3;seed_=seed?seed:info().default_seed;frame_=0;horizon_=-1;x_=9*256;y_=center(x_);eye_=desiredEye(x_,0.5f);
    yaw_=clamp((center(x_+256)-center(x_-256))*18,-5000,5000);build();buildColors();project(nullptr);return !a.failed()&&safe(x_,y_,eye_);
  }
  void update(const FrameContext& f)override{
    const int step=9+int(unit(f.params.x)*12.0f+0.5f),nx=(x_+step)&QMask,ny=center(nx),ne=clamp(desiredEye(nx,f.params.y),eye_-2,eye_+2);
    if(safe(nx,ny,ne)){x_=nx;y_=ny;eye_=ne;}yaw_=clamp((center(x_+256)-center(x_-256))*18,-5000,5000);
    horizon_=f.horizon_row>=32?clamp(f.horizon_row,32,144):-1;++frame_;project(f.compute);
  }
  void setHorizonRow(int16_t row,const Parameters&)override{horizon_=row>=32?clamp(row,32,144):-1;project(nullptr);}
  void renderSpan(int x,int y,int count,uint16_t* dst,const RenderContext& r)const override{
    const int sunx=world_==5?218:246,suny=world_==7?45:29,rad=world_==7?18:12;
    const uint16_t sun=colors_[1+3*31+27];
    for(int k=0;k<count;++k){const int px=x+k;const unsigned code=image_[y*kWidth+px];
      if(code){const unsigned m=((code&127u)-1u)/31u;dst[k]=m==3?mix565(colors_[code],r.palette[220],40):colors_[code];continue;}
      uint16_t c=sky_[y];const int a=px-sunx,b=y-suny,d=a*a+b*b;
      if(world_>=3&&world_!=8){
        if(d<rad*rad)c=mix565(sun,colors_[1+2*31+17],unsigned(clamp(55+a*3+b*3,0,160)));
        else if(d<(rad+8)*(rad+8))c=mix565(c,sun,72);
      }
      dst[k]=c;
    }
  }
  uint64_t stateHash()const override{uint64_t h=hashBytes(occupancy_,Cells*sizeof(uint32_t));h=hashBytes(materials_,Cells*sizeof(uint16_t),h);h=hashBytes(image_,Pixels,h);
    h=hashWord(h,world_);h=hashWord(h,seed_);h=hashWord(h,frame_);h=hashWord(h,unsigned(x_));h=hashWord(h,unsigned(y_));h=hashWord(h,unsigned(eye_));h=hashWord(h,unsigned(yaw_));return hashWord(h,unsigned(horizon_));}
#if !defined(ARDUINO)
  void audit(VaultAudit& a)const{const auto i=column(x_,y_);a={x_,y_,eye_,i,occupancy_[i],frame_};}
#endif
};
static_assert(Cells*6+Pixels==101376,"arena accounting");
static_assert(sizeof(Vault)<1152,"bounded object");
}
Scene* makeVaultDepths(){return new(std::nothrow)Vault(0);}
Scene* makeVaultRelics(){return new(std::nothrow)Vault(1);}
Scene* makeVaultExpeditions(){return new(std::nothrow)Vault(2);}
#if !defined(ARDUINO)
bool vaultCoverageOracle(){
  // Compare the actual visibility writer against a scalar nearest-span oracle.
  std::array<uint8_t,Pixels> image{};
  uint32_t rng=0x564f4c55u;
  for(unsigned trial=0;trial<128;++trial){
    image.fill(0);std::array<uint8_t,kHeight> ref{};Coverage c;
    for(unsigned j=0;j<128;++j){
      int a=int(random32(rng)%320)-40,b=int(random32(rng)%320)-40;
      if(a>b)std::swap(a,b);
      const uint8_t code=uint8_t(j+1),edge=uint8_t(129+j%127);c.fill(a,b,code,image.data(),17,edge);
      int remaining=0;
      for(int y=0;y<kHeight;++y){if(!ref[y]&&y>=a&&y<b)ref[y]=y==a?edge:code;if(!ref[y])++remaining;if(ref[y]!=image[y*kWidth+17])return false;}
      if(c.remaining!=remaining)return false;
    }
    for(int y=0;y<kHeight;++y)for(int x=0;x<kWidth;++x)if(x!=17&&image[y*kWidth+x])return false;
  }
  return true;
}
bool inspectVault(const Scene& s,VaultAudit& a){if(&s.info()!=&kInfo[VaultDepthsIndex]&& &s.info()!=&kInfo[VaultRelicsIndex]&& &s.info()!=&kInfo[VaultExpeditionsIndex])return false;static_cast<const Vault&>(s).audit(a);return true;}
#endif
}}
