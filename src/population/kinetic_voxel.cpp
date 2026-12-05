// Reviewed PR scene; opt-in roster, original renderer retained.
#if defined(VISIONS_PR_SCENES_028_036)
#include "visions/population/common.h"
#include "visions/population/voxel_projection.h"
#include "visions/population/volume_voxel.h"
#include "visions/population/kinetic_voxel.h"
#include <array>

namespace visions { namespace population {
namespace {
constexpr int Side=64,Mask=63,Cells=4096,Pixels=kWidth*kHeight,QMask=32767;
constexpr unsigned Depth=168;
struct RGB { uint8_t r,g,b; };
struct Theme { RGB sky0,sky1,water,stone,metal,energy; int horizon,focal,margin; };
constexpr Theme themes[]={
  {{7,13,44},{102,155,191},{38,98,141},{88,109,147},{177,172,206},{248,222,137},111,84,39},
  {{14,8,33},{168,115,177},{71,55,112},{110,83,140},{204,154,205},{120,255,217},110,80,36},
  {{12,18,34},{156,184,181},{37,103,124},{101,121,120},{185,161,115},{255,226,135},110,85,35},
  {{4,23,42},{85,170,172},{22,112,145},{77,120,133},{163,127,182},{248,158,224},111,82,32},
  {{13,24,28},{142,187,133},{38,108,105},{93,139,84},{179,164,103},{238,243,131},108,83,37},
  {{13,25,56},{118,184,222},{29,115,157},{106,143,163},{135,189,222},{249,239,212},112,80,34},
  {{14,20,41},{143,176,189},{43,102,134},{114,119,132},{182,152,105},{249,214,143},110,88,36},
  {{14,10,36},{128,92,145},{53,73,122},{103,91,131},{190,153,191},{249,196,118},109,78,36},
  {{38,8,20},{225,115,58},{142,40,20},{140,80,63},{194,135,82},{255,222,91},110,87,33}
};
constexpr std::array<uint16_t,Depth+1> reciprocals(){std::array<uint16_t,Depth+1> a{};for(unsigned z=2;z<=Depth;++z)a[z]=uint16_t(65536u/z);return a;}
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
int oscillate(uint32_t p,int amplitude){return sine(p)*amplitude/32768;}
struct Vec { int x,y,z; };
struct Coverage {
  uint32_t free[8]={UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX,65535u};
  int upper=0,lower=kHeight;
  void fill(int top,int bottom,uint8_t code,uint8_t* image,int column){
    top=std::max(top,upper);bottom=std::min(bottom,lower);if(top>=bottom)return;
    for(int w=top/32;w<=(bottom-1)/32;++w){
      uint32_t bits=free[w]&volumeBand(unsigned(std::max(0,top-w*32)),unsigned(std::min(32,bottom-w*32)));
      if(!bits)continue;
      free[w]&=~bits;
      while(bits){const unsigned bit=volumeFirstBit(bits);bits&=bits-1;image[(w*32+int(bit))*kWidth+column]=code;}
    }
    if(top==upper)while(upper<lower&&!(free[upper/32]&(uint32_t(1)<<(upper&31))))++upper;
    if(bottom==lower)while(lower>upper&&!(free[(lower-1)/32]&(uint32_t(1)<<((lower-1)&31))))--lower;
  }
};
// One static ground byte, one dynamic occupancy word and one tag byte per
// 2x2 world cell. Tags store ground material (0..1), object material (2..3)
// and the conservative navigation lane (7). No second volume is allocated.
class Kinetic final:public Scene {
  const unsigned family_;unsigned world_=0;uint32_t seed_=0,frame_=0;
  int x_=0,y_=0,eye_=0,yaw_=0,horizon_=-1;
  uint32_t* voxels_=nullptr;uint8_t *ground_=nullptr,*tags_=nullptr,*image_=nullptr;
  uint16_t colors_[256]{},sky_[kHeight]{};
  const Theme& theme()const{return themes[world_];}
  int horizon()const{return horizon_<0?theme().horizon:horizon_;}
  int center(int q8)const{const uint32_t p=uint32_t(q8)*2u+((seed_&255u)<<8);return 64*256+oscillate(p,3*256)+oscillate(p*2u+12000u,2*256);}
  int datum(unsigned x)const{x&=127u;if(world_==8)return x<=96?96-int(x*48u/96u):48+int((x-96u)*48u/32u);return world_==3?32:world_==5?28:40;}
  int desiredEye(int q8,float altitude)const{const unsigned x=unsigned(q8)&QMask;return lerp(datum(x>>8),datum((x>>8)+1),int(x&255u))+theme().margin+int(unit(altitude)*24.0f+0.5f);}
  static unsigned column(int x,int y){return ((unsigned(y)>>9)&Mask)*Side+((unsigned(x)>>9)&Mask);}
  void terrain(){
    for(unsigned y=0;y<Side;++y)for(unsigned x=0;x<Side;++x){const unsigned wx=x*2+1,wy=y*2+1,i=y*Side+x;
      const int d=std::abs(int(wy)-center(int(wx*256))/256),base=datum(wx),a=noise(seed_,wx,wy,32),b=noise(seed_^0x85ebca6bu,wx,wy,8);
      const bool ocean=world_==0||world_==3||world_==5||world_==7;
      int h=base;
      if(world_==1||world_==4){const int dune=(sine(wx*512u+wy*1024u+unsigned(a)*64u)+32768)/3300;h=base+(d>7?dune+a/40:0);}
      else if(ocean){const int island=std::max(0,a-147);h=base+island*island/420;}
      else h=base+(d>9?std::max(0,a-110)/8+b/48:0);
      if(world_==8)h=base+std::min(7,std::max(0,d-10)/4)*9+b/32;
      if(d<=7)h=base;
      else if(d<15)h=lerp(base,h,(d-7)*32);
      ground_[i]=uint8_t(clamp(h,0,255));tags_[i]=uint8_t((ocean||world_==8)&&h<=base+3?0u:1u);
      if(d<=7)tags_[i]|=128;
    }
  }
  void stamp(int cx,int cy,int lo,int hi,unsigned material){
    const unsigned x=(unsigned(cx)&127u)>>1,y=(unsigned(cy)&127u)>>1,i=y*Side+x;
    lo=std::max(lo,int(ground_[i])+7);
    const unsigned a=unsigned(clamp(lo,0,256)/8),b=unsigned((clamp(hi,0,256)+7)/8);
    if(a>=b)return;
    uint32_t bits=volumeBand(a,b);
    if(tags_[i]&128u){const int base=datum(x*2+1);const unsigned l=unsigned(clamp(base+theme().margin-20,0,256)/8),h=unsigned((clamp(base+theme().margin+44,0,256)+7)/8);bits&=~volumeBand(l,h);}
    if(!bits)return;
    voxels_[i]|=bits;tags_[i]=uint8_t((tags_[i]&131u)|((material&3u)<<2));
  }
  void line(Vec a,Vec b,unsigned material,int radius=0){
    const int steps=std::max(1,std::max({(std::abs(b.x-a.x)+1)/2,(std::abs(b.y-a.y)+1)/2,(std::abs(b.z-a.z)+7)/8}));
    for(int j=0;j<=steps;++j){const int x=a.x+(b.x-a.x)*j/steps,y=a.y+(b.y-a.y)*j/steps,z=a.z+(b.z-a.z)*j/steps;
      stamp(x,y,z-3,z+4,material);if(radius){stamp(x+2,y,z-3,z+4,material);stamp(x,y+2,z-3,z+4,material);}}
  }
  void ring(int x,int y,int z,int horizontal,int vertical,uint32_t tilt,uint32_t phase,unsigned material,int thickness=0){
    Vec first{},prev{};
    for(unsigned j=0;j<=24;++j){const uint32_t p=phase+j*65536u/24u;const int r=oscillate(p+16384u,horizontal);
      Vec v{x+oscillate(tilt,r),y+oscillate(tilt+16384u,r),z+oscillate(p,vertical)};
      if(j)line(prev,v,material,thickness);else first=v;prev=v;}
    line(prev,first,material,thickness);
  }
  void orb(int x,int y,int z,int radius,int vertical,unsigned material){
    for(int dy=-radius;dy<=radius;dy+=2)for(int dx=-radius;dx<=radius;dx+=2){const int q=radius*radius-dx*dx-dy*dy;if(q<0)continue;
      const int half=2+q*vertical/(radius*radius);stamp(x+dx,y+dy,z-half,z+half,material);}
  }
  void cube(int x,int y,int z,uint32_t phase){
    std::array<Vec,8> v{};
    for(unsigned i=0;i<8;++i){const int a=(i&1u)?9:-9,b=(i&2u)?9:-9,c=(i&4u)?22:-22;
      v[i]={x+oscillate(phase+16384u,a)-oscillate(phase,b),y+oscillate(phase,a)+oscillate(phase+16384u,b),z+c+oscillate(phase*2u+unsigned(i&3u)*16384u,8)};}
    for(unsigned i=0;i<8;++i)for(unsigned bit:{1u,2u,4u})if(!(i&bit))line(v[i],v[i|bit],bit==4?2u:3u);
  }
  void dynamic(){
    std::fill(voxels_,voxels_+Cells,0u);
    for(unsigned i=0;i<Cells;++i)tags_[i]&=131u;
    for(unsigned i=0;i<8;++i){const int x=8+int(i)*16,cy=center(x*256)/256,base=datum(unsigned(x));
      const uint32_t p=frame_*173u+i*11381u+(seed_&65535u),key=mix(seed_^i*0x9e3779b9u);
      const uint32_t slow=frame_*58u+i*3793u+(seed_&16383u),half=frame_*86u+i*5691u+(seed_&32767u);
      const int side=(i&1u)?-1:1,y=cy+side*(20+int(key&7u)),z=base+71+oscillate(p,12);
      switch(world_){
        case 0: { // Astral Orrery: satellites and rotating orbital planes.
          ring(x,y,z,10,28,slow,p,2);ring(x,y,z,8,19,slow+16384u,p*2u,3);
          orb(x,y,z,4,13,3);const int r=oscillate(p+16384u,10);
          orb(x+oscillate(slow,r),y+oscillate(slow+16384u,r),z+oscillate(p,28),3,9,2);break;
        }
        case 1: { // Tesseract Garden: twisting wire cages.
          cube(x,y,z,half);orb(x,y,z,3,12,3);break;
        }
        case 2: { // Gyre Cathedral: concentric gates turning over the route.
          if(i&1u)break;
          const int mid=base+theme().margin+12;
          ring(x,cy,mid,22,62,uint32_t(oscillate(p,2600)),p,2,1);
          ring(x,cy,mid,18,52,uint32_t(oscillate(p+8192u,3800)),p*2u,3);
          for(int s:{-1,1})line({x,cy+s*23,base+8},{x,cy+s*23,mid+22},2,1);
          break;
        }
        case 3: { // Medusa Sea: pulsing bells and suspended tendrils.
          const int r=7+oscillate(p,2),lift=z+oscillate(p*2u,8);
          orb(x,y,lift,r,15,3);ring(x,y,lift-7,r,6,16384u,p,2);
          for(unsigned j=0;j<5;++j){const uint32_t q=half+j*65536u/5u;const int tx=x+oscillate(q,5),ty=y+oscillate(q+16384u,5);
            line({tx,ty,lift-8},{tx+oscillate(q+p,3),ty+oscillate(q+p+16384u,4),lift-31},2);}
          break;
        }
        case 4: { // Helix Gardens: winding luminous strands.
          for(unsigned strand=0;strand<2;++strand){Vec prev{};for(unsigned j=0;j<=16;++j){const uint32_t q=p+j*6144u+strand*32768u;
            Vec v{x+oscillate(q,8),y+oscillate(q+16384u,8),base+12+int(j)*6};
            if(j)line(prev,v,strand?3u:2u);
            prev=v;}}
          orb(x,y,base+115+oscillate(p,4),4,8,3);break;
        }
        case 5: { // Manta Drift: independently flapping finite wing surfaces.
          const int bx=x+oscillate(half,3),by=y+oscillate(slow,4),lift=z+12;
          orb(bx,by,lift,4,7,2);
          for(int s:{-1,1})for(int j=1;j<=11;++j){const int wing=lift+oscillate(p,j*2),width=std::max(2,6-j/3);
            for(int k=-width;k<=width;k+=2)stamp(bx+k-j/3,by+s*j,wing-4,wing+7,j>8?3u:2u);}
          line({bx-3,by,lift},{bx-12,by+oscillate(p,3),lift-9},3);break;
        }
        case 6: { // Clockwork Viaduct: open rotors beside raised decks.
          const int mid=base+88;ring(x,y,mid,10,40,0,p,2);
          for(unsigned j=0;j<4;++j){const uint32_t q=p+j*16384u;line({x,y,mid},{x,y+oscillate(q,10),mid+oscillate(q+16384u,38)},3,1);}
          line({x,y,base+8},{x,y,mid-36},1,1);
          if(i%2==0)line({x,cy-17,base+112},{x,cy+17,base+112},2,1);
          break;
        }
        case 7: { // Monsoon Lanterns: bobbing lanterns on suspended strings.
          for(unsigned j=0;j<3;++j){const uint32_t q=p+j*13000u;const int lx=x+int(j)*4-4,ly=y+oscillate(q,5),lz=z+int(j)*16+oscillate(q,14);
            orb(lx,ly,lz,4,11,3);ring(lx,ly,lz,5,14,0,q,2);line({lx,ly,lz+10},{x,y,z+68},2);}
          break;
        }
        default: { // Furnace Run: turning elevated arches on a long descent.
          if(i&1u)break;
          const int mid=base+theme().margin+12;
          ring(x,cy,mid,23,68,uint32_t(oscillate(p,3200)),p,2,1);
          for(int s:{-1,1}){line({x,cy+s*23,base+8},{x,cy+s*23,mid+30},1,1);orb(x,cy+s*18,mid+30+oscillate(p,12),4,13,3);}
          break;
        }
      }
    }
  }
  void buildColors(){const auto& t=theme();const RGB base[]={t.water,t.stone,t.metal,t.energy};
    for(unsigned moving=0;moving<2;++moving)for(unsigned m=0;m<4;++m)for(int s=0;s<31;++s){
      const RGB dark=blend(base[m],RGB{4,8,17},110),mist=blend(t.sky1,dark,85);
      RGB c=s<8?blend(mist,dark,s*32):s<20?blend(dark,base[m],(s-8)*23):blend(base[m],RGB{255,244,220},(s-20)*14);
      if(moving)c=blend(c,base[m],25);
      colors_[moving*128+1+m*31+unsigned(s)]=pack(c);}}
  void sky(){for(int y=0;y<kHeight;++y)sky_[y]=pack(blend(theme().sky0,theme().sky1,clamp(y*255/std::max(1,horizon()),0,255)));}
  void columns(unsigned begin,unsigned end,bool parallel){
    const int dx=sine(uint32_t(yaw_)+16384u),dy=sine(uint32_t(yaw_)),hor=horizon(),focal=theme().focal;
    for(unsigned w=begin;w<end;++w){const int x=int(voxelColumn(w,parallel,false)),rx=(dx-dy*(x-kWidth/2)/190)/128,ry=(dy+dx*(x-kWidth/2)/190)/128;
      uint32_t sx=uint32_t(x_+rx*2),sy=uint32_t(y_+ry*2);Coverage c;
      for(unsigned z=2;z<=Depth&&c.upper<c.lower;++z){const unsigned wx=(sx>>9)&Mask,wy=(sy>>9)&Mask,i=wy*Side+wx;sx+=uint32_t(rx);sy+=uint32_t(ry);
        const int fog=clamp((int(z)-38)*2,0,224),h=ground_[i],n=(eye_-h)*focal;
        if(voxelVisible(n,int(z),c.lower-hor)){const int top=hor+voxelDivideByDepth(n,z,reciprocal[z]);const unsigned m=tags_[i]&3u;
          int shade=18+(h-int(ground_[wy*Side+((wx+1u)&Mask)]))*2-(h-int(ground_[((wy+1u)&Mask)*Side+wx]));
          if(m==0)shade+=oscillate(wx*3100u+wy*1700u+frame_*41u,6);
          shade=clamp(voxelFog(clamp(shade,8,28),4,fog),0,30);c.fill(top,kHeight,uint8_t(1+m*31u+unsigned(shade)),image_,x);}
        uint32_t bits=voxels_[i];if(!bits||c.upper>=c.lower)continue;
        const unsigned m=(tags_[i]>>2)&3u;
        while(bits){const unsigned lo=volumeFirstBit(bits),hi=volumeRunEnd(bits,lo);bits&=~volumeBand(lo,hi);
          const int a=(eye_-int(hi)*8)*focal,b=(eye_-int(lo)*8)*focal;
          if(!voxelVisible(a,int(z),c.lower-hor)||!voxelVisible(-b,int(z),hor-c.upper))continue;
          const int top=hor+voxelDivideByDepth(a,z,reciprocal[z]),bottom=hor+voxelDivideByDepth(b,z,reciprocal[z]);if(top>=bottom)continue;
          const uint32_t face=uint32_t(1)<<(hi-1u);
          int shade=18+((voxels_[wy*Side+((wx+1u)&Mask)]&face)?0:5)-((voxels_[((wy+1u)&Mask)*Side+wx]&face)?0:3);
          if(m==3)shade+=oscillate(frame_*97u+wx*2300u+wy*1800u,4);
          shade=clamp(voxelFog(shade,5,fog),0,30);c.fill(top,bottom,uint8_t(129+m*31u+unsigned(shade)),image_,x);
        }
      }
    }
  }
  void project(ComputeExecutor* worker){std::fill(image_,image_+Pixels,uint8_t(0));sky();if(!worker){columns(0,kWidth,false);return;}worker->forRows(kWidth,[](void* p,unsigned a,unsigned b){static_cast<Kinetic*>(p)->columns(a,b,true);},this);}
  bool safe(int x,int y,int eye)const{const auto i=column(x,y);const unsigned a=unsigned(clamp(eye-9,0,255)/8),b=unsigned(clamp(eye+9,0,255)/8+1);return eye>int(ground_[i])+8&&!(voxels_[i]&volumeBand(a,b));}
 public:
  explicit Kinetic(unsigned family):family_(family){}
  const SceneInfo& info()const override{return kInfo[KineticCosmosIndex+family_];}
  bool supportsParallelUpdate()const override{return true;}
  bool init(Arena& a,uint32_t seed,unsigned preset)override{voxels_=a.array<uint32_t>(Cells);ground_=a.array<uint8_t>(Cells);tags_=a.array<uint8_t>(Cells);image_=a.array<uint8_t>(Pixels);if(!voxels_||!ground_||!tags_||!image_)return false;
    world_=family_*3+preset%3;seed_=seed?seed:info().default_seed;frame_=0;horizon_=-1;x_=9*256;y_=center(x_);eye_=desiredEye(x_,0.5f);yaw_=clamp((center(x_+256)-center(x_-256))*18,-5000,5000);
    terrain();buildColors();dynamic();project(nullptr);return !a.failed()&&safe(x_,y_,eye_);}
  // Occupancy is simulation input for safe(); rebuild it for every context.
  // Only the final native-resolution image projection is unobserved in-batch.
  void advanceFrame(const FrameContext& f){++frame_;dynamic();const int step=9+int(unit(f.params.x)*12.0f+0.5f),nx=(x_+step)&QMask,ny=center(nx),ne=clamp(desiredEye(nx,f.params.y),eye_-2,eye_+2);
    if(safe(nx,ny,ne)){x_=nx;y_=ny;eye_=ne;}yaw_=clamp((center(x_+256)-center(x_-256))*18,-5000,5000);horizon_=f.horizon_row>=32?clamp(f.horizon_row,32,144):-1;}
  void update(const FrameContext& f)override{advanceFrame(f);project(f.compute);}
  void updateBatch(const FrameContext* frames,unsigned count)override{if(!count)return;for(unsigned i=0;i<count;++i)advanceFrame(frames[i]);project(frames[count-1].compute);}
  void setHorizonRow(int16_t row,const Parameters&)override{horizon_=row>=32?clamp(row,32,144):-1;project(nullptr);}
  void renderSpan(int x,int y,int count,uint16_t* dst,const RenderContext& r)const override{
    const int sunx=world_==0||world_==1?224:251,suny=36,rad=world_==0?20:world_==8?18:12;const uint16_t sun=colors_[124];
    for(int k=0;k<count;++k){const int px=x+k;const unsigned code=image_[y*kWidth+px];if(code){const unsigned m=((code&127u)-1u)/31u;dst[k]=m==3?mix565(colors_[code],r.palette[220],40):colors_[code];continue;}
      uint16_t c=sky_[y];const int a=px-sunx,b=y-suny,d=a*a+b*b;if(d<rad*rad)c=mix565(sun,colors_[80],unsigned(clamp(50+a*3+b*3,0,160)));else if(d<(rad+9)*(rad+9))c=mix565(c,sun,72);
      if((world_==0||world_==1||world_==7)&&y<90&&(px&3)==1&&(y&3)==1&&(mix(seed_+unsigned(px)*71u+unsigned(y)*319u)&63u)==0)c=sun;
      dst[k]=c;}}
  uint64_t stateHash()const override{uint64_t h=hashBytes(voxels_,Cells*sizeof(uint32_t));h=hashBytes(ground_,Cells,h);h=hashBytes(tags_,Cells,h);h=hashBytes(image_,Pixels,h);h=hashWord(h,world_);h=hashWord(h,seed_);h=hashWord(h,frame_);h=hashWord(h,unsigned(x_));h=hashWord(h,unsigned(y_));h=hashWord(h,unsigned(eye_));h=hashWord(h,unsigned(yaw_));return hashWord(h,unsigned(horizon_));}
#if !defined(ARDUINO)
  void audit(KineticAudit& a)const{const auto i=column(x_,y_);a={x_,y_,eye_,ground_[i],voxels_[i],frame_};}
#endif
};
static_assert(Cells*6+Pixels==101376,"arena accounting");
static_assert(sizeof(Kinetic)<1152,"bounded object");
}
Scene* makeKineticCosmos(){return new(std::nothrow)Kinetic(0);}
Scene* makeKineticLife(){return new(std::nothrow)Kinetic(1);}
Scene* makeKineticMachina(){return new(std::nothrow)Kinetic(2);}
#if !defined(ARDUINO)
bool kineticCoverageOracle(){
  std::array<uint8_t,Pixels> image{};uint32_t rng=0x4b494e45u;
  for(unsigned trial=0;trial<128;++trial){
    image.fill(0);std::array<uint8_t,kHeight> ref{};Coverage c;
    for(unsigned j=0;j<128;++j){
      int a=int(random32(rng)%320)-40,b=int(random32(rng)%320)-40;if(a>b)std::swap(a,b);
      const uint8_t code=uint8_t(j+1);c.fill(a,b,code,image.data(),17);
      for(int y=0;y<kHeight;++y){if(!ref[y]&&y>=a&&y<b)ref[y]=code;if(ref[y]!=image[y*kWidth+17])return false;}
      int upper=0,lower=kHeight;while(upper<lower&&ref[upper])++upper;while(lower>upper&&ref[lower-1])--lower;
      if(upper==lower){if(c.upper!=c.lower)return false;}else if(c.upper!=upper||c.lower!=lower)return false;
    }
    for(int y=0;y<kHeight;++y)for(int x=0;x<kWidth;++x)if(x!=17&&image[y*kWidth+x])return false;
  }return true;
}
bool inspectKinetic(const Scene& s,KineticAudit& a){if(&s.info()!=&kInfo[KineticCosmosIndex]&& &s.info()!=&kInfo[KineticLifeIndex]&& &s.info()!=&kInfo[KineticMachinaIndex])return false;static_cast<const Kinetic&>(s).audit(a);return true;}
#endif
}}

#endif
