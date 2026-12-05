#include "visions/population/common.h"
#include "visions/population/voxel_projection.h"
#include "visions/population/atlas_voxel.h"
#include <array>

namespace visions { namespace population {
namespace {
constexpr int MapSide=128, MapMask=127, QMask=32767, MapCells=16384;
constexpr unsigned ArenaBytes=101376, MaxDepth=168;
enum Material : unsigned { Water=1, Soil, Plants, Rock, Energy, Masonry, Ice };
struct RGB { uint8_t r,g,b; };
struct Theme { RGB sky0,sky1,water,soil,plants,rock,energy,masonry,ice; int horizon,focal,margin; };
constexpr Theme themes[] = {
  {{5,13,36},{93,174,188},{25,93,125},{110,154,171},{37,129,124},{88,129,158},{67,255,197},{106,145,181},{210,242,255},100,76,30},
  {{19,5,24},{181,76,45},{116,26,15},{104,42,29},{137,84,43},{63,48,65},{255,162,24},{126,82,60},{241,182,123},91,92,31},
  {{7,8,28},{105,88,136},{48,62,97},{155,129,113},{106,108,139},{101,92,130},{193,145,255},{168,153,178},{224,211,209},112,64,36},
  {{8,28,56},{126,219,202},{17,144,168},{195,169,114},{35,155,113},{57,105,116},{244,101,151},{171,118,141},{220,244,214},105,65,26},
  {{12,16,40},{149,169,115},{38,97,87},{101,93,68},{91,166,77},{69,103,95},{225,182,99},{135,105,91},{225,220,167},102,72,34},
  {{8,9,29},{76,68,137},{39,46,100},{82,61,105},{52,124,144},{70,66,96},{51,238,248},{116,104,155},{196,207,246},104,78,30},
  {{16,45,63},{174,221,170},{28,143,157},{160,127,67},{86,185,80},{100,120,93},{235,205,90},{165,153,111},{219,239,201},103,80,26},
  {{23,19,42},{213,167,116},{50,78,114},{157,111,79},{121,139,88},{113,92,104},{255,211,125},{177,144,105},{238,214,176},94,82,29},
  {{8,16,43},{111,175,216},{33,112,151},{86,109,140},{76,156,146},{77,100,145},{112,242,255},{134,158,190},{216,239,255},89,102,23}
};
constexpr std::array<uint16_t,MaxDepth+1> reciprocals() {
  std::array<uint16_t,MaxDepth+1> a{};
  for(unsigned z=2;z<=MaxDepth;++z) a[z]=uint16_t(65536u/z);
  return a;
}
constexpr auto kReciprocal=reciprocals();
int clamp(int n,int lo,int hi) { return std::max(lo,std::min(hi,n)); }
int lerp(int a,int b,int f) { return (a*(256-f)+b*f)/256; }
int smooth(int f) { return f*f*(768-2*f)/65536; }
unsigned noise(uint32_t seed,unsigned x,unsigned y,unsigned cell) {
  const unsigned period=128/cell;
  const unsigned gx=x/cell, gy=y/cell;
  const int fx=smooth(int(x%cell*256/cell)),fy=smooth(int(y%cell*256/cell));
  auto n=[&](unsigned a,unsigned b) { return int(mix(seed^((a%period)*0x9e3779b9u)^((b%period)*0x85ebca6bu))&255u); };
  return unsigned(lerp(lerp(n(gx,gy),n(gx+1,gy),fx),lerp(n(gx,gy+1),n(gx+1,gy+1),fx),fy));
}
int distance(int a,int b) { int d=std::abs(a-b); return std::min(d,128-d); }
RGB blend(RGB a, RGB b, int f) { return {uint8_t(lerp(a.r,b.r,f)),uint8_t(lerp(a.g,b.g,f)),uint8_t(lerp(a.b,b.b,f))}; }
uint16_t pack(RGB c) { return rgb565(c.r,c.g,c.b); }

class Atlas final : public Scene {
  const unsigned family_;
  unsigned world_=0;
  uint32_t seed_=0,frame_=0;
  int x_=0,y_=0,eye_=0,horizon_=-1,yaw_=0,max_height_=0;
  uint8_t *heights_=nullptr,*materials_=nullptr,*image_=nullptr;
  uint16_t colors_[256]{};
  uint8_t sky_wave_[kWidth]{};
  const Theme& theme() const { return themes[world_]; }
  int routeCenter(int q8) const {
    const uint32_t phase=uint32_t(q8)*2u+((seed_&255u)<<8);
    return 64*256+sine(phase)*4*256/32768+sine(phase*2u+8192u)*2*256/32768;
  }
  int routeFloor(unsigned x) const {
    x &= 127u;
    if(world_==8) return x<=96 ? 92-int(x*54u/96u) : 38+int((x-96u)*54u/32u);
    if(world_==6) return x<=96 ? 66-int(x*30u/96u) : 36+int((x-96u)*30u/32u);
    return world_==2?42:world_==3?44:world_==1?55:48;
  }
  int desiredEye(int q8,float altitude) const {
    unsigned p=unsigned(q8)&QMask;
    return lerp(routeFloor(p>>8),routeFloor((p>>8)+1),int(p&255u))+
      theme().margin+int(unit(altitude)*24.0f+0.5f);
  }
  void store(unsigned i,unsigned m) {
    auto& p=materials_[i>>1]; const unsigned shift=(i&1u)*4u;
    p=uint8_t((p&~(15u<<shift))|(m<<shift));
  }
  unsigned material(unsigned i) const { return (materials_[i>>1]>>((i&1u)*4u))&15u; }
  void buildTerrain() {
    max_height_=0;
    for(int y=0;y<MapSide;++y) for(int x=0;x<MapSide;++x) {
      const int a=int(noise(seed_,unsigned(x),unsigned(y),32));
      const int b=int(noise(seed_^0x51ed270bu,unsigned(x),unsigned(y),8));
      const int c=int(noise(seed_^0x9e3779b9u,unsigned(x),unsigned(y),4));
      const int d=distance(y,routeCenter(x*256)/256), floor=routeFloor(unsigned(x));
      const uint32_t key=mix(seed_^unsigned(x/8)*0x9e3779b9u^unsigned(y/8)*0x85ebca6bu);
      const int ridge=255-std::abs(2*b-255);
      int h=floor; unsigned m=Soil;
      switch(world_) {
        case 0: { // Aurora Fjords: open glacial water, sculpted icy islands.
          const int land=std::max(0,a-103); h=floor+land*land/210+b/19;
          m=land<24?Water:land<50?Rock:Ice;
          if(m==Water) h=floor;
          if(land>66&&ridge>220) { h+=20+c/9; m=Ice; }
          break;
        }
        case 1: { // Cinder Caldera: crater cones, volcanic rills and lava.
          const int lx=(x&31)-16,ly=(y&31)-16;
          const int r=std::max(std::abs(lx),std::abs(ly))+std::min(std::abs(lx),std::abs(ly))/2;
          const int cone=std::max(0,13-std::abs(r-7));
          h=floor+cone*(4+int(key&1u))+a/18;
          m=r<4?Energy:ridge<19?Energy:Rock;
          if(m==Energy) h=floor+std::min(12,cone);
          break;
        }
        case 2: { // Pale Ring Basin: nested impact rims, open crater floors.
          const int lx=(x&63)-32,ly=(y&63)-32;
          const int r2=lx*lx+ly*ly;
          const int rim=std::max(0,90-std::abs(r2-290))/3;
          h=floor+a/17+rim+(b>210?8:0);
          m=rim>12?Ice: b>185?Rock:Soil;
          break;
        }
        case 3: { // Coral Labyrinth: turquoise flats and rounded coral atolls.
          const int atoll=std::max(0,52-std::abs(a-167));
          h=floor+atoll*ridge/210;
          m=atoll<12||ridge<75?Water:atoll<26?Soil:Energy;
          if(m==Water) h=floor;
          else if(c>185&&ridge>180){ h+=13+c/20; m=Ice; }
          break;
        }
        case 4: { // Titan Garden: rounded fungal crowns in rolling hills.
          const int lx=(x&15)-8,ly=(y&15)-8;
          const int cap=std::max(0,49-lx*lx-ly*ly);
          const uint32_t colony=mix(seed_^unsigned(x/16)*0x9e3779b9u^unsigned(y/16)*0x85ebca6bu);
          h=floor+a/16+b/45+cap*(2+int(colony&3u))/4;
          m=cap>12?Plants:ridge>229?Energy:Soil;
          if(cap>34&&(colony&3u)==0) m=Energy;
          break;
        }
        case 5: { // Electric Badlands: fractured terrain and glowing fault seams.
          const int seam=std::abs(int(noise(seed_^0x31415926u,unsigned(x),unsigned(y),16))-128);
          h=floor+a/11+std::min(22,seam)*2+b/24;
          m=seam<7?Energy:ridge>205?Masonry:Rock;
          if(seam<7) h=floor+4+seam;
          break;
        }
        case 6: { // Terraced Eden: descending agricultural terraces and irrigation.
          const int tier=std::min(7,std::max(0,d-7)/4);
          h=floor+tier*9+a/28;
          m=tier==0?Water:((b>170||tier%3==0)?Soil:Plants);
          if(tier==0)h=floor;
          break;
        }
        case 7: { // Megalith Causeway: plazas and asymmetric tiered monuments.
          const int lx=(x&15)-8,ly=(y&15)-8;
          const int q=std::max(std::abs(lx),std::abs(ly));
          const uint32_t lot=mix(seed_^unsigned(x/16)*0x9e3779b9u^unsigned(y/16)*0x85ebca6bu);
          h=floor+b/60; m=Soil;
          if(q<=5 && (lot&7u)!=0) { h+=18+int((lot>>8)&31u)+(6-q)*6; m=Masonry; }
          if(q<=1 && (lot&3u)==0){h+=34;m=Energy;}
          break;
        }
        default: { // Shardfall Pass: long descent through glacial terraces and needles.
          const int tier=std::min(8,std::max(0,d-7)/3);
          h=floor+tier*13+a/24+b/24;
          m=tier==0?Water:tier<4?Rock:Ice;
          const int q=std::max(std::abs((x&7)-4),std::abs((y&7)-4));
          if(tier>=2&&q<3&&ridge>145) {h+=(3-q)*16;m=Energy;}
          if(d<7)h=floor;
          break;
        }
      }
      // Blend a protected navigation lane into the relief rather than cutting
      // a vertical trench. The camera samples only the low central lane.
      const int blend_width=world_==7?12:world_==6||world_==8?8:14;
      const int edge=smooth(clamp((d-4)*256/blend_width,0,256));
      h=lerp(floor+(b>>7),h,edge);
      if(d<=4) m=(world_==0||world_==3||world_==6||world_==8)?Water:world_==4?Plants:world_==1||world_==5?Energy:Soil;
      const unsigned i=unsigned(y*MapSide+x);
      heights_[i]=uint8_t(clamp(h,0,255)); store(i,m);
      max_height_=std::max(max_height_,int(heights_[i]));
    }
  }
  void buildColors() {
    const auto& t=theme();
    for(int i=0;i<32;++i)colors_[i]=pack(blend(t.sky0,t.sky1,i*255/31));
    const RGB base[]={t.sky1,t.water,t.soil,t.plants,t.rock,t.energy,t.masonry,t.ice};
    for(int m=1;m<8;++m)for(int s=0;s<32;++s) {
      const RGB dark=blend(t.sky1,base[m],96);
      const RGB shade=s<8?blend(dark,base[m],s*32):
        s<20?blend(blend(base[m],RGB{5,8,15},105),base[m],(s-8)*23):
        blend(base[m],RGB{255,249,230},(s-20)*15);
      colors_[m*32+s]=pack(shade);
    }
  }
  int horizon() const { return horizon_<0?theme().horizon:horizon_; }
  void refreshSky() {
    for(unsigned x=0;x<unsigned(kWidth);++x) {
      const int wave=sine(x*187u+frame_*19u+uint32_t(yaw_/2))/2048+sine(x*419u+frame_*11u)/4096;
      sky_wave_[x]=uint8_t(36+wave);
    }
  }
  void columns(unsigned begin,unsigned end,bool parallel) {
    const int dx=sine(uint32_t(yaw_)+16384u),dy=sine(uint32_t(yaw_));
    const int hor=horizon(),focal=theme().focal;
    const int budget=(max_height_-eye_)*focal;
    const int sun=sine(frame_*19u)/8192;
    for(unsigned work=begin;work<end;++work) {
      const int x=int(voxelColumn(work,parallel,false));
      const int rx=(dx-dy*(x-kWidth/2)/190)/128;
      const int ry=(dy+dx*(x-kWidth/2)/190)/128;
      uint32_t sx=uint32_t(x_+rx*2),sy=uint32_t(y_+ry*2);
      int ceiling=kHeight,last=int(MaxDepth);
      for(int z=2;z<=last&&ceiling>0;++z) {
        const unsigned wx=(sx>>8)&MapMask,wy=(sy>>8)&MapMask;
        sx+=uint32_t(rx);sy+=uint32_t(ry);
        const unsigned i=wy*MapSide+wx;
        const int h=heights_[i],n=(eye_-h)*focal;
        if(!voxelVisible(n,z,ceiling-hor))continue;
        const int top=std::max(0,hor+voxelDivideByDepth(n,unsigned(z),kReciprocal[unsigned(z)]));
        const unsigned m=material(i);
        const int gx=h-int(heights_[wy*MapSide+((wx+1u)&MapMask)]);
        const int gy=h-int(heights_[((wy+1u)&MapMask)*MapSide+wx]);
        int shade=clamp(17+gx*(2+sun/2)-gy,8,25);
        if(m==Water||m==Energy) shade+=sine(wx*1700u+wy*2200u+frame_*(m==Energy?53u:37u))/4096;
        if(m==Ice)shade+=4;
        const int fog=clamp((z-40)*2,0,224);
        shade=clamp(voxelFog(shade,3,fog),0,29);
        const int code=int(m*32u);
        // Flat spans avoid per-pixel texture evaluation; patterned materials
        // retain stable world-anchored detail rather than per-frame noise.
        if(m!=Masonry && m!=Water && !((world_==6||world_==8)&&m==Rock)) {
          for(int y=ceiling-1;y>top;--y)image_[y*kWidth+x]=uint8_t(code+shade);
          image_[top*kWidth+x]=uint8_t(code+std::min(31,shade+2));
        } else for(int y=ceiling-1;y>=top;--y) {
          int s=shade;
          if(m==Masonry && ((y*z+int(wx)*9+int(wy)*7)/32&7)==0) s+=3;
          else if((world_==6||world_==8)&&m==Rock&&((y*z+int(wx)*11)/64&15)<2)s-=4;
          else if(m==Water&&((unsigned(y)*5u+wx*3u+wy*7u+(frame_>>2))&31u)<2u)s+=3;
          if(y==top)s+=m==Water?1:2;
          image_[y*kWidth+x]=uint8_t(code+clamp(s,0,31));
        }
        ceiling=top;
        last=voxelLastDepth(last,ceiling-hor,budget);
      }
      for(int y=ceiling-1;y>=0;--y)image_[y*kWidth+x]=0;
    }
  }
  void project(ComputeExecutor* executor) {
    refreshSky();
    if(!executor){columns(0,kWidth,false);return;}
    executor->forRows(kWidth,[](void* ctx,unsigned a,unsigned b){static_cast<Atlas*>(ctx)->columns(a,b,true);},this);
  }
 public:
  explicit Atlas(unsigned family):family_(family){}
  const SceneInfo& info() const override {return kInfo[AtlasCelestialIndex+family_];}
  bool supportsParallelUpdate() const override {return true;}
  bool init(Arena& arena,uint32_t seed,unsigned preset) override {
    heights_=arena.array<uint8_t>(MapCells);materials_=arena.array<uint8_t>(MapCells/2);image_=arena.array<uint8_t>(kWidth*kHeight);
    if(!heights_||!materials_||!image_)return false;
    world_=family_*3u+preset%3u;seed_=seed?seed:info().default_seed;frame_=0;horizon_=-1;
    x_=9*256;y_=routeCenter(x_);eye_=desiredEye(x_,0.5f);
    yaw_=clamp((routeCenter(x_+256)-routeCenter(x_-256))*18,-5000,5000);
    buildColors();buildTerrain();project(nullptr);return !arena.failed();
  }
  void update(const FrameContext& f) override {
    const int step=9+int(unit(f.params.x)*12.0f+0.5f);
    const int next_x=(x_+step)&QMask,next_y=routeCenter(next_x);
    const int target=desiredEye(next_x,f.params.y);
    const int next_eye=clamp(target,eye_-2,eye_+2);
    const unsigned i=unsigned(((next_y>>8)&MapMask)*MapSide+((next_x>>8)&MapMask));
    if(next_eye>int(heights_[i])+8){x_=next_x;y_=next_y;eye_=next_eye;}
    yaw_=clamp((routeCenter(x_+256)-routeCenter(x_-256))*18,-5000,5000);
    horizon_=f.horizon_row>=32?clamp(f.horizon_row,32,144):-1;
    ++frame_;project(f.compute);
  }
  void setHorizonRow(int16_t row,const Parameters&) override {horizon_=row>=32?clamp(row,32,144):-1;project(nullptr);}
  void renderSpan(int x,int y,int count,uint16_t* dst,const RenderContext& r) const override {
    const int sky=clamp(y*31/std::max(1,horizon()),0,31);
    const uint16_t background=colors_[sky],accent=r.palette[215];
    const int sun_x=world_==2?220:244,sun_y=world_==2?40:32;
    const int radius=world_==2?26:world_==1?20:12;
    for(int k=0;k<count;++k) {
      const int px=x+k;const unsigned code=image_[y*kWidth+px];
      if(code){dst[k]=(code>>5)==Energy?mix565(colors_[code],accent,48):colors_[code];continue;}
      uint16_t c=background;
      const int a=px-sun_x,b=y-sun_y,d2=a*a+b*b;
      if(d2<radius*radius)c=colors_[Ice*32+24];
      else if(d2<(radius+8)*(radius+8))c=mix565(c,colors_[Energy*32+19],72);
      if(world_==0||world_==5) {
        const int d=std::abs(y-int(sky_wave_[px]));
        if(d<12)c=mix565(c,colors_[Energy*32+21],unsigned((12-d)*12));
      } else if(world_==2) {
        const int ring=a/3+b;
        if(std::abs(ring)<3&&std::abs(a)<51&&d2>radius*radius)c=colors_[Ice*32+13];
      } else if(world_==1||world_==8) {
        const int d=std::abs(y-int(sky_wave_[px])-22);
        if(d<10)c=mix565(c,colors_[Rock*32+16],unsigned((10-d)*8));
      }
      dst[k]=c;
    }
  }
  uint64_t stateHash() const override {
    uint64_t h=hashBytes(heights_,MapCells);h=hashBytes(materials_,MapCells/2,h);h=hashBytes(image_,kWidth*kHeight,h);
    h=hashWord(h,world_);h=hashWord(h,seed_);h=hashWord(h,frame_);h=hashWord(h,unsigned(x_));h=hashWord(h,unsigned(y_));
    h=hashWord(h,unsigned(eye_));h=hashWord(h,unsigned(yaw_));return hashWord(h,unsigned(horizon_));
  }
#if !defined(ARDUINO)
  void audit(AtlasRouteAudit& a) const {a={x_,y_,eye_,int(heights_[((y_>>8)&MapMask)*MapSide+((x_>>8)&MapMask)]),frame_};}
#endif
};
static_assert(sizeof(Atlas)<1024,"bounded atlas scene object");
static_assert(ArenaBytes==MapCells+MapCells/2+kWidth*kHeight,"atlas arena accounting");
}
Scene* makeAtlasCelestial(){return new(std::nothrow)Atlas(0);}
Scene* makeAtlasBiomes(){return new(std::nothrow)Atlas(1);}
Scene* makeAtlasVoyager(){return new(std::nothrow)Atlas(2);}
#if !defined(ARDUINO)
bool inspectAtlasRoute(const Scene& scene,AtlasRouteAudit& out) {
  if(&scene.info()!=&kInfo[AtlasCelestialIndex] && &scene.info()!=&kInfo[AtlasBiomesIndex] && &scene.info()!=&kInfo[AtlasVoyagerIndex])return false;
  static_cast<const Atlas&>(scene).audit(out);return true;
}
#endif
}}
