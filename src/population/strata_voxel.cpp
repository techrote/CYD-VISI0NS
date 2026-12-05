// Reviewed PR scene; opt-in roster, original renderer retained.
#if defined(VISIONS_PR_SCENES_028_036)
#include "visions/population/common.h"
#include "visions/population/voxel_projection.h"
#include "visions/population/strata_voxel.h"
#include <array>
namespace visions { namespace population {
namespace {
constexpr int Side=128, Mask=127, QMask=32767, Cells=16384, RoofSide=64;
constexpr int RoofCells=4096, MaterialBytes=4096, Pixels=kWidth*kHeight;
constexpr unsigned MaxDepth=168;
struct RGB { uint8_t r,g,b; };
struct Theme { RGB sky0,sky1,water,earth,stone,light,roof,vein; int horizon,focal,margin; };
constexpr Theme themes[] = {
  {{4,7,22},{37,101,138},{21,80,133},{69,92,128},{96,143,188},{89,232,255},{28,57,108},{89,167,222},112,80,29},
  {{22,5,14},{169,58,31},{170,43,12},{91,42,31},{124,68,48},{255,164,27},{70,33,45},{238,100,35},110,84,29},
  {{5,14,27},{61,126,111},{28,95,100},{50,86,85},{95,144,115},{162,250,139},{33,67,70},{100,207,153},105,74,30},
  {{10,34,65},{167,221,215},{39,124,154},{165,150,118},{195,187,163},{249,225,149},{125,143,151},{220,223,184},104,72,36},
  {{9,29,39},{114,195,161},{38,127,128},{73,122,91},{115,175,143},{185,249,180},{45,104,91},{118,221,174},107,72,30},
  {{19,19,39},{190,147,130},{48,90,122},{137,96,79},{172,133,107},{255,215,146},{94,70,91},{218,162,103},105,80,31},
  {{10,7,29},{139,66,122},{72,46,106},{115,76,128},{172,121,159},{249,170,181},{53,40,94},{202,144,192},112,68,47},
  {{9,29,53},{113,201,205},{25,130,165},{163,163,148},{115,170,180},{240,230,191},{74,109,136},{160,222,222},108,72,33},
  {{35,17,32},{237,167,95},{92,104,143},{179,109,66},{217,153,92},{255,227,132},{115,71,65},{247,178,116},110,88,31}
};
constexpr std::array<uint16_t,MaxDepth+1> makeReciprocal(){std::array<uint16_t,MaxDepth+1> a{};for(unsigned z=2;z<=MaxDepth;++z)a[z]=uint16_t(65536u/z);return a;}
constexpr auto reciprocal=makeReciprocal();
int clamp(int v,int lo,int hi){return std::max(lo,std::min(hi,v));}
int lerp(int a,int b,int f){return (a*(256-f)+b*f)/256;}
int smooth(int f){return f*f*(768-2*f)/65536;}
int distance(int a,int b){const int d=std::abs(a-b);return std::min(d,128-d);}
int noise(uint32_t seed,unsigned x,unsigned y,unsigned cell){
  const unsigned period=128/cell,gx=x/cell,gy=y/cell;
  const int fx=smooth(int(x%cell*256/cell)),fy=smooth(int(y%cell*256/cell));
  auto corner=[&](unsigned a,unsigned b){return int(mix(seed^((a%period)*0x9e3779b9u)^((b%period)*0x85ebca6bu))&255u);};
  return lerp(lerp(corner(gx,gy),corner(gx+1,gy),fx),lerp(corner(gx,gy+1),corner(gx+1,gy+1),fx),fy);
}
RGB blend(RGB a,RGB b,int f){return {uint8_t(lerp(a.r,b.r,f)),uint8_t(lerp(a.g,b.g,f)),uint8_t(lerp(a.b,b.b,f))};}
uint16_t pack(RGB c){return rgb565(c.r,c.g,c.b);}
// Near-to-far floor and ceiling spans share a shrinking unoccluded interval.
// A zero roof sample means open sky; nonzero is an overhead solid half-space.
// This is not a general 3D mesh or transparent floating object renderer.
class Strata final : public Scene {
  const unsigned family_;
  unsigned world_=0;
  uint32_t seed_=0,frame_=0;
  int x_=0,y_=0,eye_=0,yaw_=0,horizon_=-1;
  uint8_t *floor_=nullptr,*roof_=nullptr,*material_=nullptr,*image_=nullptr;
  uint16_t colors_[256]{};
  uint8_t glow_[kWidth]{};
  const Theme& theme()const{return themes[world_];}
  int center(int q8)const{
    const uint32_t p=uint32_t(q8)*2u+((seed_&255u)<<8);
    return 64*256+sine(p)*4*256/32768+sine(p*2u+12000u)*2*256/32768;
  }
  int datum(unsigned x)const{
    x&=Mask;
    if(world_==8)return x<=96?100-int(x*54u/96u):46+int((x-96u)*54u/32u);
    return world_==1?42:world_==6?36:48;
  }
  int desiredEye(int q8,float altitude)const{
    const unsigned x=unsigned(q8)&QMask;
    return lerp(datum(x>>8),datum((x>>8)+1),int(x&255u))+theme().margin+int(unit(altitude)*24.0f+0.5f);
  }
  int roofAt(unsigned x,unsigned y)const{return roof_[(y>>1)*RoofSide+(x>>1)];}
  unsigned mat(unsigned i)const{return (material_[i>>2]>>((i&3u)*2u))&3u;}
  void store(unsigned i,unsigned m){auto& p=material_[i>>2];const unsigned sh=(i&3u)*2u;p=uint8_t((p&~(3u<<sh))|(m<<sh));}
  void buildTerrain(){
    for(unsigned y=0;y<RoofSide;++y)for(unsigned x=0;x<RoofSide;++x){
      const unsigned wx=x*2+1,wy=y*2+1;
      const int d=distance(int(wy),center(int(wx*256))/256),base=datum(wx);
      const int a=noise(seed_^0x37a2a9c5u,wx,wy,16),b=noise(seed_^0x85ebca6bu,wx,wy,4);
      int h=0;
      if(world_<3){
        const int chamber=std::max(0,23-d);
        if(world_==0)h=base+49+chamber*2+a/12+b/24;
        else if(world_==1)h=base+46+chamber+3*(a/16)+b/32;
        else h=base+53+chamber*3+a/16-b/24;
      }else if(world_==3){
        const unsigned rib=wx&31u;
        if((rib>=12&&rib<=17&&d<=20)||(d>=13&&d<=20&&rib>=8&&rib<=23))h=base+90+std::min(d,12);
      }else if(world_==4){
        const int crown=noise(seed_^0x53bd1234u,wx,wy,8);
        if(crown>125&&(d>5||crown>200))h=base+75+a/16+b/32;
      }else if(world_==5){
        const unsigned rib=wx&31u;
        if((rib>=10&&rib<=16&&d<17)||(d>=12&&d<=24&&(wy&15u)>4&&(wy&15u)<13))h=base+81+a/24;
      }
      if(h&&d<=6)h=std::max(h,base+theme().margin+38);
      roof_[y*RoofSide+x]=uint8_t(clamp(h,0,255));
    }
    for(unsigned y=0;y<Side;++y)for(unsigned x=0;x<Side;++x){
      const int a=noise(seed_,x,y,32),b=noise(seed_^0x51ed270bu,x,y,8),c=noise(seed_^0x9e3779b9u,x,y,4);
      const int d=distance(int(y),center(int(x*256))/256),base=datum(x),ridge=255-std::abs(2*b-255);
      const uint32_t key=mix(seed_^(x/8)*0x9e3779b9u^(y/8)*0x85ebca6bu);
      int h=base;unsigned m=1;
      switch(world_){
        case 0: { // Flooded blue grotto and crystal ribs.
          const int ledge=std::min(8,std::max(0,d-4)/3);h=base+ledge*9+a/28;m=d<5?0u:2u;
          if(ledge>=2&&ridge>168&&(x&7u)>=2&&(x&7u)<=4&&(y&7u)>=2&&(y&7u)<=4){h+=18+c/12;m=3;}
          break;
        }
        case 1: { // Molten channels and rough basalt teeth.
          const int fissure=std::abs(noise(seed_^0x4c415641u,x,y,16)-128);
          h=base+std::min(8,std::max(0,d-3)/3)*9+a/16;m=fissure<9||d<=4?0u:2u;
          if(m==0)h=base+1;else if((key&3u)==0&&ridge>185){h+=19;m=3;}break;
        }
        case 2: { // Luminous fungal mounds.
          const int lx=int(x&15u)-8,ly=int(y&15u)-8,dome=std::max(0,49-lx*lx-ly*ly);
          h=base+a/20+std::min(9,std::max(0,d-5))*3+dome*(2+int(key&1u))/4;
          m=d<4?0u:dome>25?3u:ridge>175?2u:1u;break;
        }
        case 3: { // Piers and intermittent overhead aqueduct vaults.
          const int rib=int(x&31u),pillar=std::abs(d-15);h=base+b/64;m=d<5?0u:1u;
          if(rib>=12&&rib<=17&&pillar<=2){h+=63+std::max(0,2-pillar)*8;m=2;}
          else if(d>20){h+=a/13;m=2;}
          break;
        }
        case 4: { // Trunks beneath layered open crowns.
          const int lx=int(x&15u)-8,ly=int(y&15u)-8,trunk=std::max(std::abs(lx),std::abs(ly));
          h=base+a/18+b/64;m=d<=4?0u:1u;
          if(d>7&&trunk<=1){h+=43+c/10;m=2;}else if(d>6&&ridge>227){h+=8;m=3;}break;
        }
        case 5: { // Terraced monastery and covered passages.
          const int lx=int(x&15u)-8,ly=int(y&15u)-8,q=std::max(std::abs(lx),std::abs(ly));
          h=base+a/40;m=1;if(d>8&&q<=5){h+=18+(6-q)*7+int(key&15u);m=q<=1?3u:2u;}
          if(d>17&&q<=2)h+=24;
          break;
        }
        case 6: { // Open eclipse dunes, no artificial channel.
          const int p=sine(x*512u+y*1536u+unsigned(a)*48u);
          h=base+(p+32768)/2400+b/56;m=p>20500&&ridge>170?3u:p>0?1u:2u;break;
        }
        case 7: { // Mineral islands in a broad sea.
          const int land=std::max(0,a-112);h=base+land*land/320+b/48;m=land<25?0u:land<55?1u:2u;if(m==0)h=base;
          const int q=std::max(std::abs(int(x&7u)-3),std::abs(int(y&7u)-3));
          if(d>8&&land>60&&q<3&&ridge>147){h+=(3-q)*15;m=3;}break;
        }
        default: { // Long sandstone descent and mineral strata.
          const int tier=std::min(7,std::max(0,d-7+(a-128)/40)/4);
          h=base+tier*10+b/28;m=tier<1?0u:tier%3==0?1u:2u;if(tier>2&&ridge>224){h+=12;m=3;}break;
        }
      }
      if(world_!=6){const int edge=smooth(clamp((d-4)*256/(world_==3||world_==5?7:12),0,256));h=lerp(base+(b>>7),h,edge);}
      const int ceiling=roofAt(x,y);if(ceiling)h=std::min(h,ceiling-8);
      const unsigned i=y*Side+x;floor_[i]=uint8_t(clamp(h,0,255));store(i,m);
    }
  }
  void buildColors(){
    const auto& t=theme();for(int i=0;i<32;++i)colors_[i]=pack(blend(t.sky0,t.sky1,i*255/31));
    const RGB base[]={t.water,t.earth,t.stone,t.light,t.roof,t.vein};
    for(int m=0;m<6;++m)for(int s=0;s<32;++s){
      const RGB shadow=blend(base[m],RGB{3,7,15},112),fog=blend(t.sky1,shadow,96);
      const RGB c=s<8?blend(fog,shadow,s*32):s<20?blend(shadow,base[m],(s-8)*23):blend(base[m],RGB{255,244,220},(s-20)*13);
      colors_[(m+1)*32+s]=pack(c);
    }
  }
  int horizon()const{return horizon_<0?theme().horizon:horizon_;}
  template<bool Overhead>
  void columns(unsigned begin,unsigned end,bool parallel){
    const int dx=sine(uint32_t(yaw_)+16384u),dy=sine(uint32_t(yaw_)),hor=horizon(),focal=theme().focal,sun=sine(frame_*23u)/8192;
    for(unsigned work=begin;work<end;++work){
      const int x=int(voxelColumn(work,parallel,false)),rx=(dx-dy*(x-kWidth/2)/190)/128,ry=(dy+dx*(x-kWidth/2)/190)/128;
      uint32_t sx=uint32_t(x_+rx*2),sy=uint32_t(y_+ry*2);int upper=0,lower=kHeight;
      for(unsigned z=2;z<=MaxDepth&&upper<lower;++z){
        const unsigned wx=(sx>>8)&Mask,wy=(sy>>8)&Mask,i=wy*Side+wx;sx+=uint32_t(rx);sy+=uint32_t(ry);
        const int fog=clamp((int(z)-30)*2,0,224),h=floor_[i],n=(eye_-h)*focal;
        if(voxelVisible(n,int(z),lower-hor)){
          const int top=clamp(hor+voxelDivideByDepth(n,z,reciprocal[z]),upper,lower);
          const unsigned m=mat(i);const int gx=h-int(floor_[wy*Side+((wx+1)&Mask)]),gy=h-int(floor_[((wy+1)&Mask)*Side+wx]);
          int shade=clamp(18+gx*(2+sun/2)-gy,8,26);
          if(m==0||m==3)shade+=sine(wx*1900u+wy*1300u+frame_*(m==0?29u:53u))/4096;
          shade=clamp(voxelFog(shade,4,fog),0,29);const int code=int((m+1)*32u);
          for(int y=lower-1;y>=top;--y){
            int s=shade;if(m==0&&((unsigned(y)*5u+wx*3u+wy*7u+(frame_>>2))&31u)<3u)s+=3;
            else if(m==2&&((y*int(z)+int(wx)*9+int(wy)*7)/64&15)<2)s-=4;
            if(y==top)s+=2;
            image_[y*kWidth+x]=uint8_t(code+clamp(s,0,31));
          }
          lower=top;
        }
        if(Overhead&&upper<lower){
          const int roof=roofAt(wx,wy);
          if(roof&&voxelVisible((roof-eye_)*focal,int(z),hor-upper)){
            const int bottom=clamp(hor+voxelDivideByDepth((eye_-roof)*focal,z,reciprocal[z]),upper,lower);
            if(bottom>upper){
              const int next=roofAt((wx+2u)&Mask,wy),slope=next?next-roof:0;
              const bool vein=((wx*7u+wy*11u+unsigned(roof)*3u)&15u)<3u;
              const int code=vein?192:160,shade=clamp(voxelFog(clamp(17+slope*2+(vein?5:0),8,28),4,fog),0,29);
              for(int y=upper;y<bottom;++y){const int texture=int(((unsigned(y)*z+wx*13u+wy*7u)>>5)&15u);image_[y*kWidth+x]=uint8_t(code+clamp(shade+(texture<2?3:0)+(y==bottom-1?2:0),0,31));}
              upper=bottom;
            }
          }
        }
      }
      for(int y=upper;y<lower;++y)image_[y*kWidth+x]=0;
    }
  }
  void range(unsigned a,unsigned b,bool parallel){
    if(world_<6)columns<true>(a,b,parallel);else columns<false>(a,b,parallel);
  }
  void project(ComputeExecutor* executor){
    for(unsigned x=0;x<unsigned(kWidth);++x)glow_[x]=uint8_t(42+sine(x*213u+frame_*19u)/2048+sine(x*491u+frame_*11u)/4096);
    if(!executor){range(0,kWidth,false);return;}executor->forRows(kWidth,[](void* p,unsigned a,unsigned b){static_cast<Strata*>(p)->range(a,b,true);},this);
  }
 public:
  explicit Strata(unsigned family):family_(family){}
  const SceneInfo& info()const override{return kInfo[StrataDepthsIndex+family_];}
  bool supportsParallelUpdate()const override{return true;}
  bool init(Arena& arena,uint32_t seed,unsigned preset)override{
    floor_=arena.array<uint8_t>(Cells);roof_=arena.array<uint8_t>(RoofCells);material_=arena.array<uint8_t>(MaterialBytes);image_=arena.array<uint8_t>(Pixels);
    if(!floor_||!roof_||!material_||!image_)return false;
    world_=family_*3+preset%3;seed_=seed?seed:info().default_seed;frame_=0;horizon_=-1;
    x_=9*256;y_=center(x_);eye_=desiredEye(x_,0.5f);yaw_=clamp((center(x_+256)-center(x_-256))*18,-5000,5000);
    buildColors();buildTerrain();project(nullptr);return !arena.failed();
  }
  // Simulation never reads the projected image. Keep every camera/control
  // context, then rebuild the final cache once. This method also compiles
  // against pre-batch Scene headers; it overrides the newer virtual hook.
  void advance(const FrameContext& f) {
    const int step=9+int(unit(f.params.x)*12.0f+0.5f),nx=(x_+step)&QMask,ny=center(nx);
    const int ne=clamp(desiredEye(nx,f.params.y),eye_-2,eye_+2);const unsigned wx=unsigned(nx>>8)&Mask,wy=unsigned(ny>>8)&Mask;const int roof=roofAt(wx,wy);
    if(ne>int(floor_[wy*Side+wx])+8&&(!roof||ne+8<roof)){x_=nx;y_=ny;eye_=ne;}
    yaw_=clamp((center(x_+256)-center(x_-256))*18,-5000,5000);horizon_=f.horizon_row>=32?clamp(f.horizon_row,32,144):-1;++frame_;
  }
  void update(const FrameContext& f) override { advance(f); project(f.compute); }
  void updateBatch(const FrameContext* frames,unsigned count) {
    if(!count)return;
    for(unsigned i=0;i<count;++i)advance(frames[i]);
    project(frames[count-1].compute);
  }
  void setHorizonRow(int16_t row,const Parameters&)override{horizon_=row>=32?clamp(row,32,144):-1;project(nullptr);}
  void renderSpan(int x,int y,int count,uint16_t* dst,const RenderContext& r)const override{
    const int sky=clamp(y*31/std::max(1,horizon()),0,31),sunx=world_==6?208:246,suny=world_==6?43:31,rad=world_==6?24:world_==8?20:13;
    for(int k=0;k<count;++k){
      const int px=x+k;const unsigned code=image_[y*kWidth+px];
      if(code){const unsigned m=code>>5;dst[k]=(m==4||m==6)?mix565(colors_[code],r.palette[220],40):colors_[code];continue;}
      uint16_t c=colors_[sky];
      if(world_>=3){
        const int a=px-sunx,b=y-suny,d=a*a+b*b;
        if(d<rad*rad)c=world_==6?colors_[0]:colors_[128+clamp(24-a/5-b/5,12,31)];else if(d<(rad+6)*(rad+6))c=mix565(c,colors_[151],world_==6?208:80);
        if(world_==6&&y<80&&(px&3)==1&&(y&3)==1&&(mix(seed_+unsigned(px)*71u+unsigned(y)*319u)&63u)==0)c=colors_[153];
        if(world_==7||world_==8){const int band=std::abs(y-int(glow_[px])-13);if(band<9)c=mix565(c,colors_[95],unsigned((9-band)*10));}
      }else{const int band=std::abs(y-horizon());if(band<15)c=mix565(c,colors_[151],unsigned((15-band)*5));}
      dst[k]=c;
    }
  }
  uint64_t stateHash()const override{
    uint64_t h=hashBytes(floor_,Cells);h=hashBytes(roof_,RoofCells,h);h=hashBytes(material_,MaterialBytes,h);h=hashBytes(image_,Pixels,h);
    h=hashWord(h,world_);h=hashWord(h,seed_);h=hashWord(h,frame_);h=hashWord(h,unsigned(x_));h=hashWord(h,unsigned(y_));h=hashWord(h,unsigned(eye_));h=hashWord(h,unsigned(yaw_));return hashWord(h,unsigned(horizon_));
  }
#if !defined(ARDUINO)
  void audit(StrataAudit& a)const{const unsigned x=unsigned(x_>>8)&Mask,y=unsigned(y_>>8)&Mask;a={x_,y_,eye_,floor_[y*Side+x],roofAt(x,y),frame_};}
#endif
};
static_assert(Cells+RoofCells+MaterialBytes+Pixels==101376,"arena accounting");
static_assert(sizeof(Strata)<1024,"bounded scene object");
}
Scene* makeStrataDepths(){return new(std::nothrow)Strata(0);}
Scene* makeStrataSkyworks(){return new(std::nothrow)Strata(1);}
Scene* makeStrataFrontier(){return new(std::nothrow)Strata(2);}
#if !defined(ARDUINO)
bool inspectStrata(const Scene& s,StrataAudit& a){
  if(&s.info()!=&kInfo[StrataDepthsIndex]&& &s.info()!=&kInfo[StrataSkyworksIndex]&& &s.info()!=&kInfo[StrataFrontierIndex])return false;
  static_cast<const Strata&>(s).audit(a);return true;
}
#endif
}}

#endif
