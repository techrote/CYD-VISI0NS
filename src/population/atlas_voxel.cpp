// Reviewed PR scene; opt-in roster, original renderer retained.
#if defined(VISIONS_PR_SCENES_028_036)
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
  {{19,5,24},{181,76,45},{116,26,15},{104,42,29},{137,84,43},{63,48,65},{255,162,24},{126,82,60},{241,182,123},102,66,45},
  {{7,8,28},{105,88,136},{48,62,97},{155,129,113},{106,108,139},{101,92,130},{193,145,255},{168,153,178},{224,211,209},112,64,36},
  {{8,28,56},{126,219,202},{17,144,168},{195,169,114},{35,155,113},{57,105,116},{244,101,151},{171,118,141},{220,244,214},105,65,26},
  {{12,16,40},{149,169,115},{38,97,87},{101,93,68},{91,166,77},{69,103,95},{225,182,99},{135,105,91},{225,220,167},110,64,40},
  {{8,9,29},{76,68,137},{39,46,100},{82,61,105},{52,124,144},{70,66,96},{51,238,248},{116,104,155},{196,207,246},108,64,43},
  {{16,45,63},{174,221,170},{28,143,157},{160,127,67},{86,185,80},{100,120,93},{235,205,90},{165,153,111},{219,239,201},103,80,26},
  {{23,19,42},{213,167,116},{50,78,114},{157,111,79},{121,139,88},{113,92,104},{255,211,125},{177,144,105},{238,214,176},102,72,38},
  {{8,16,43},{111,175,216},{33,112,151},{86,109,140},{76,156,146},{77,100,145},{112,242,255},{134,158,190},{216,239,255},98,90,29}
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
      const int ridge=255-std::abs(2*b-255);
      int h=floor; unsigned m=Soil;
      switch(world_) {
        case 0: { // Aurora Fjords: open glacial water, sculpted icy islands.
          const int land=std::max(0,a-103); h=floor+land*land/275+b/24;
          m=land<24?Water:land<60?Rock:Ice;
          if(m==Water) h=floor;
          if(land>76&&ridge>220) { h+=12+c/16; m=Ice; }
          break;
        }
        case 1: { // Cinder Caldera: crater cones, volcanic rills and lava.
          const uint32_t volcano=mix(seed_^unsigned(x/32)*0x165667b1u^unsigned(y/32)*0x9e3779b9u);
          const int lx=(x&31)-14-int(volcano&3u),ly=(y&31)-14-int((volcano>>3)&3u);
          const int r=std::max(std::abs(lx),std::abs(ly))+std::min(std::abs(lx),std::abs(ly))/2;
          const int cone=std::max(0,11-std::abs(r-6));
          const int vent=std::abs(int(noise(seed_^0x4c415641u,unsigned(x),unsigned(y),16))-128);
          h=floor+cone*(2+int((volcano>>6)&3u))+a/21;
          m=r<4||vent<10?Energy:cone>5?Rock:Soil;
          if(m==Energy) h=floor+std::min(8,cone);
          break;
        }
        case 2: { // Pale Ring Basin: nested impact rims, open crater floors.
          const uint32_t crater=mix(seed_^unsigned(x/32)*0x27d4eb2du^unsigned(y/32)*0x165667b1u);
          const int lx=(x&31)-14-int(crater&3u),ly=(y&31)-14-int((crater>>4)&3u);
          const int r2=lx*lx+ly*ly, radius2=68+int((crater>>8)&63u);
          const int rim=std::max(0,48-std::abs(r2-radius2))/3;
          h=floor+a/20+rim+std::max(0, int(b)-175)/12;
          m=rim>10?Ice:b>172?Rock:Soil;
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
          const uint32_t colony=mix(seed_^unsigned(x/16)*0x9e3779b9u^unsigned(y/16)*0x85ebca6bu);
          const int lx=(x&15)-7-int(colony&1u),ly=(y&15)-7-int((colony>>1)&1u);
          const int radius=4+int((colony>>2)&3u);
          const int cap=std::max(0,radius*radius-lx*lx-ly*ly);
          h=floor+a/20+b/48+cap*(2+int((colony>>4)&3u))/5;
          m=cap>10?Plants:ridge>224?Energy:Soil;
          if(cap>radius*radius/2&&(colony&3u)==0) m=Energy;
          break;
        }
        case 5: { // Electric Badlands: fractured terrain and glowing fault seams.
          const int seam=std::abs(int(noise(seed_^0x31415926u,unsigned(x),unsigned(y),16))-128);
          const int mesa=std::max(0,a-116)/7;
          h=floor+mesa*3+std::min(14,seam)+b/32;
          m=seam<8?Energy:ridge>205?Masonry:Rock;
          if(seam<8) h=floor+3+seam;
          else if(mesa>13&&(x&7)==3&&(y&7)==4) {h+=22;m=Energy;}
          break;
        }
        case 6: { // Terraced Eden: descending agricultural terraces and irrigation.
          const int tier=std::min(7,std::max(0,d-7+(a-128)/32)/4);
          h=floor+tier*8+a/32;
          m=tier==0?Water:((b>185||tier%3==0)?Soil:Plants);
          if(tier>0&&(x&15)>11&&c>165)m=Masonry;
          if(tier==0)h=floor;
          break;
        }
        case 7: { // Megalith Causeway: plazas and asymmetric tiered monuments.
          const int lx=(x&15)-8,ly=(y&15)-8;
          const int q=std::max(std::abs(lx),std::abs(ly));
          const uint32_t lot=mix(seed_^unsigned(x/16)*0x9e3779b9u^unsigned(y/16)*0x85ebca6bu);
          h=floor+b/60; m=Soil;
          if(q<=5 && (lot&7u)!=0) {
            h+=12+int((lot>>8)&23u)+(6-q)*4; m=Masonry;
            if((lot&3u)==0&&q<=3)h+=26;
            if((lot&7u)==1&&q<=1){h+=38;m=Energy;}
          } else if(q<=6&&b>180) m=Plants;
          break;
        }
        default: { // Shardfall Pass: long descent through glacial terraces and needles.
          const int tier=std::min(8,std::max(0,d-9)/4);
          h=floor+tier*11+a/28+b/28;
          m=tier==0?Water:tier<4?Rock:Ice;
          const int q=std::max(std::abs((x&7)-4),std::abs((y&7)-4));
          if(tier>=2&&q<3&&ridge>180) {h+=(3-q)*13;m=Energy;}
          if(d<7)h=floor;
          break;
        }
      }
      // Blend a protected navigation lane into the relief rather than cutting
      // a vertical trench. The camera samples only the low central lane.
      const int blend_width=world_==7?16:world_==6||world_==8?8:world_==1||world_==4||world_==5?10:14;
      const int edge=smooth(clamp((d-4)*256/blend_width,0,256));
      h=lerp(floor+(b>>7),h,edge);
      if(d<=4) {
        if(world_==0||world_==3||world_==6||world_==8)m=Water;
        else if(world_==7)m=Soil;
        else if(world_==4&&m!=Energy)m=Plants;
      }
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
      const RGB shadow=blend(base[m],RGB{5,8,15},104);
      const RGB mist=blend(t.sky1,shadow,80);
      const RGB shade=s<8?blend(mist,shadow,s*32):
        s<20?blend(shadow,base[m],(s-8)*23):
        blend(base[m],RGB{255,249,230},(s-20)*13);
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
        if(m==Water) {
          const int ripple=sine(wx*1700u+wy*2200u+frame_*37u)/8192;
          const int cross=sine(wx*3900u-wy*1100u+frame_*19u)/8192;
          shade+=ripple+cross+(std::abs(ripple+cross)>=6?4:0);
        } else if(m==Energy) shade+=sine(wx*1700u+wy*2200u+frame_*53u)/4096;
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
  // Simulation never reads the projected image. Keep every camera/control
  // context, then rebuild the final cache once. This method also compiles
  // against pre-batch Scene headers; it overrides the newer virtual hook.
  void advance(const FrameContext& f) {
    const int step=9+int(unit(f.params.x)*12.0f+0.5f);
    const int next_x=(x_+step)&QMask,next_y=routeCenter(next_x);
    const int target=desiredEye(next_x,f.params.y);
    const int next_eye=clamp(target,eye_-2,eye_+2);
    const unsigned i=unsigned(((next_y>>8)&MapMask)*MapSide+((next_x>>8)&MapMask));
    if(next_eye>int(heights_[i])+8){x_=next_x;y_=next_y;eye_=next_eye;}
    yaw_=clamp((routeCenter(x_+256)-routeCenter(x_-256))*18,-5000,5000);
    horizon_=f.horizon_row>=32?clamp(f.horizon_row,32,144):-1;
    ++frame_;
  }
  void update(const FrameContext& f) override { advance(f); project(f.compute); }
  void updateBatch(const FrameContext* frames,unsigned count) {
    if(!count)return;
    for(unsigned i=0;i<count;++i)advance(frames[i]);
    project(frames[count-1].compute);
  }
  void setHorizonRow(int16_t row,const Parameters&) override {horizon_=row>=32?clamp(row,32,144):-1;project(nullptr);}
  template<unsigned World>
  void renderThemedSpan(int x,int y,int count,uint16_t* dst,const RenderContext& r) const {
    const int sky=clamp(y*31/std::max(1,horizon()),0,31);
    const uint16_t background=colors_[sky],accent=r.palette[215];
    const int sun_x=World==2?220:244,sun_y=World==2?40:32;
    const int radius=World==2?26:World==1?20:12;
    for(int k=0;k<count;++k) {
      const int px=x+k;const unsigned code=image_[y*kWidth+px];
      if(code){dst[k]=(code>>5)==Energy?mix565(colors_[code],accent,48):colors_[code];continue;}
      uint16_t c=background;
      const int a=px-sun_x,b=y-sun_y,d2=a*a+b*b;
      if((World==0||World==2||World==5)&&y<65&&(px&3)==1&&(y&3)==1&&
         (mix(unsigned(px)*71u+unsigned(y)*319u+seed_)&127u)==0u)
        c=mix565(c,colors_[Ice*32+25],160);
      if(d2<radius*radius) {
        const int light=clamp(21-a/5-b/5-d2/(radius*3),9,29);
        c=colors_[Ice*32+light];
      } else if(d2<(radius+8)*(radius+8))c=mix565(c,colors_[Energy*32+19],72);
      if(World==0||World==5) {
        const int d=std::abs(y-int(sky_wave_[px]));
        if(d<12)c=mix565(c,colors_[Energy*32+21],unsigned((12-d)*12));
        const int d2band=std::abs(y-int(sky_wave_[px])/2-18-int((px>>4)&3));
        if(d2band<5)c=mix565(c,colors_[Ice*32+17],unsigned((5-d2band)*18));
      } else if(World==2) {
        // Rotated elliptical annulus: back half hidden by the planet;
        // near half passes across its disk. Integer axes, no per-pixel sqrt.
        const int v=4*b+a, u=4*a-b;
        const int ring=u*u+v*v*9;
        if(ring>=22000&&ring<=38000&&(d2>=radius*radius||v>0))
          c=mix565(c,colors_[Ice*32+20],200);
      } else if(World==1||World==8||World==4||World==6) {
        const int d=std::abs(y-int(sky_wave_[px])-22);
        if(d<10)c=mix565(c,colors_[Rock*32+16],unsigned((10-d)*8));
      }
      dst[k]=c;
    }
  }
  void renderSpan(int x,int y,int count,uint16_t* dst,const RenderContext& r) const override {
    switch(world_) {
      case 0:renderThemedSpan<0>(x,y,count,dst,r);break;
      case 1:renderThemedSpan<1>(x,y,count,dst,r);break;
      case 2:renderThemedSpan<2>(x,y,count,dst,r);break;
      case 3:renderThemedSpan<3>(x,y,count,dst,r);break;
      case 4:renderThemedSpan<4>(x,y,count,dst,r);break;
      case 5:renderThemedSpan<5>(x,y,count,dst,r);break;
      case 6:renderThemedSpan<6>(x,y,count,dst,r);break;
      case 7:renderThemedSpan<7>(x,y,count,dst,r);break;
      default:renderThemedSpan<8>(x,y,count,dst,r);break;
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

#endif
