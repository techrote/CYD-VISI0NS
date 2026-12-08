// Reviewed PR scene; opt-in roster, original renderer retained.
#if defined(VISIONS_PR_SCENES_028_036)
#include "visions/population/common.h"
#include "visions/population/voxel_projection.h"
#include "visions/population/radiance_voxel.h"
#include <array>
namespace visions { namespace population {
namespace {
constexpr int Side=64,Mask=63,Cells=4096,QMask=32767,Pixels=kWidth*kHeight;
constexpr int CW=64,CH=40,Cache=CW*CH,Depth=168,Layers=4;
constexpr int distances[Layers]={18,38,72,124};
#if defined(VISIONS_RADIANCE_EXACT_HOTPATH)
#define VISIONS_RADIANCE_EXACT_DEPTH_CLASS 1
#define VISIONS_RADIANCE_EXACT_PREPARE_RAYS 1
#endif
#if defined(VISIONS_RADIANCE_PACKED_RECONSTRUCT) && !defined(VISIONS_RADIANCE_EXACT_RECONSTRUCT_MAP)
#define VISIONS_RADIANCE_EXACT_RECONSTRUCT_MAP 1
#endif
#if defined(VISIONS_RADIANCE_EXACT_RECONSTRUCT_MAP)
#define VISIONS_RADIANCE_EXACT_RECONSTRUCT_ROW_LUT 1
#endif
struct RGB { uint8_t r,g,b; };
struct Theme { RGB sky0,sky1,water,soil,rock,plant,cloud0,cloud1; int horizon,focal,margin; };
constexpr Theme themes[]={
 {{3,9,28},{23,60,83},{17,66,93},{83,101,117},{73,121,145},{50,108,113},{24,223,131},{79,142,249},108,77,34},
 {{12,5,31},{74,36,86},{49,53,106},{123,89,125},{110,89,147},{90,106,123},{238,61,183},{90,127,255},110,74,42},
 {{5,15,37},{64,103,149},{25,77,121},{160,176,188},{109,137,169},{130,174,188},{65,206,255},{155,249,184},105,78,40},
 {{7,15,28},{62,94,83},{28,91,102},{110,101,77},{78,111,100},{64,151,91},{255,166,47},{117,241,127},108,75,33},
 {{9,5,31},{64,41,98},{48,51,108},{105,80,131},{93,78,146},{89,116,153},{174,74,252},{255,108,164},112,70,42},
 {{5,19,43},{45,112,128},{19,119,144},{123,136,127},{89,115,155},{63,147,134},{52,232,218},{113,128,253},110,76,31},
 {{5,20,41},{65,109,126},{28,103,126},{124,117,97},{90,118,143},{65,143,120},{57,238,146},{92,168,255},99,88,32},
 {{11,7,35},{66,49,116},{42,66,116},{116,92,136},{87,88,151},{89,116,133},{97,235,255},{191,89,255},101,84,34},
 {{30,14,32},{145,81,65},{77,85,118},{168,109,68},{137,86,98},{144,131,91},{255,173,61},{255,101,117},104,80,33}
};
constexpr std::array<uint16_t,Depth+1> recips(){std::array<uint16_t,Depth+1> a{};for(unsigned z=2;z<=Depth;++z)a[z]=uint16_t(65536u/z);return a;}
constexpr auto reciprocal=recips();
int clamp(int n,int a,int b){return std::max(a,std::min(b,n));}
int lerp(int a,int b,int f){return (a*(256-f)+b*f)/256;}
int smooth(int f){return f*f*(768-2*f)/65536;}
int noise(uint32_t seed,unsigned x,unsigned y,unsigned cell){
 const unsigned period=128/cell,gx=x/cell,gy=y/cell;const int fx=smooth(int(x%cell*256/cell)),fy=smooth(int(y%cell*256/cell));
 auto n=[&](unsigned a,unsigned b){return int(mix(seed^((a%period)*0x9e3779b9u)^((b%period)*0x85ebca6bu))&255u);};
 return lerp(lerp(n(gx,gy),n(gx+1,gy),fx),lerp(n(gx,gy+1),n(gx+1,gy+1),fx),fy);
}
RGB blend(RGB a,RGB b,int f){return {uint8_t(lerp(a.r,b.r,f)),uint8_t(lerp(a.g,b.g,f)),uint8_t(lerp(a.b,b.b,f))};}
uint16_t pack(RGB c){return rgb565(c.r,c.g,c.b);}
int osc(uint32_t p,int a){return sine(p)*a/32768;}
// Per-depth prefixes carry two independent saturating 4-bit channels.
uint8_t accumulate(uint8_t prefix,unsigned a,unsigned b){return uint8_t(std::min(15u,unsigned(prefix>>4)+a)*16u+std::min(15u,unsigned(prefix&15u)+b));}
unsigned prefixCount(unsigned terrainDepth){return unsigned(terrainDepth>18)+unsigned(terrainDepth>38)+unsigned(terrainDepth>72)+unsigned(terrainDepth>124);}
uint8_t reconstruct(const uint8_t* field,int x,int y){
 const int u=clamp(x-2,0,(CW-1)*5),v=clamp(y-3,0,(CH-1)*6),ix=u/5,iy=v/6,fx=u%5,fy=v%6;
 const int nx=std::min(ix+1,CW-1),ny=std::min(iy+1,CH-1);
 const unsigned a=field[iy*CW+ix],b=field[iy*CW+nx],c=field[ny*CW+ix],d=field[ny*CW+nx];
 auto channel=[&](unsigned shift){const int p=int((a>>shift)&15u),q=int((b>>shift)&15u),r=int((c>>shift)&15u),s=int((d>>shift)&15u);return unsigned(((p*(5-fx)+q*fx)*(6-fy)+(r*(5-fx)+s*fx)*fy+15)/30);};
 return uint8_t(channel(4)*16u+channel(0));
}
#if defined(VISIONS_RADIANCE_EXACT_RECONSTRUCT_MAP)
struct ReconstructX { uint8_t left,right,fx; };
ReconstructX reconstructX(int x){
 const int u=clamp(x-2,0,(CW-1)*5),left=u/5,fx=u%5;
 // At fx==0 the right sample has zero weight; otherwise left is at most 62.
 return {uint8_t(left),uint8_t(left+(fx!=0)),uint8_t(fx)};
}
#if defined(VISIONS_RADIANCE_EXACT_RECONSTRUCT_ROW_LUT)
// The 64-aligned row base leaves the low three bits for fy (0..5).
constexpr std::array<uint16_t,kHeight> reconstructRows(){
 std::array<uint16_t,kHeight> rows{};
 for(int y=0;y<kHeight;++y){const int v=y<3?0:y-3>=(CH-1)*6?(CH-1)*6:y-3;rows[unsigned(y)]=uint16_t((v/6)*CW|(v%6));}
 return rows;
}
constexpr auto reconstructionRows=reconstructRows();
#endif
#if defined(VISIONS_RADIANCE_PACKED_RECONSTRUCT)
struct PackedReconstructionWeights { uint8_t a,b,c,d; };
constexpr std::array<PackedReconstructionWeights,30> makePackedReconstructionWeights(){
 std::array<PackedReconstructionWeights,30> weights{};
 for(unsigned fx=0;fx<5;++fx)for(unsigned fy=0;fy<6;++fy){
  const unsigned c0=5-fx,c1=fx,f0=6-fy,f1=fy;
  weights[fx*6+fy]={uint8_t(c0*f0),uint8_t(c1*f0),uint8_t(c0*f1),uint8_t(c1*f1)};
 }
 return weights;
}
constexpr auto packedReconstructionWeights=makePackedReconstructionWeights();
constexpr bool packedReconstructionWeightsValid(){
 for(const auto& w:packedReconstructionWeights)
  if(unsigned(w.a)+w.b+w.c+w.d!=30u)return false;
 return true;
}
static_assert(packedReconstructionWeightsValid(),"packed reconstruction coefficients must sum to 30");
static_assert(15u*30u+15u<(1u<<16),"rounded nibble-channel sum must not carry between 16-bit packed lanes");
#endif
uint8_t reconstructMapped(const uint8_t* field,const ReconstructX& x,int y){
 int base,fy;
#if defined(VISIONS_RADIANCE_EXACT_RECONSTRUCT_ROW_LUT)
 const unsigned packed=reconstructionRows[unsigned(y)];base=int(packed&~7u);fy=int(packed&7u);
#else
 const int v=clamp(y-3,0,(CH-1)*6);base=(v/6)*CW;fy=v%6;
#endif
 const int next=base+(base<(CH-1)*CW?CW:0),fx=x.fx;
 const unsigned a=field[base+x.left],b=field[base+x.right],c=field[next+x.left],d=field[next+x.right];
#if defined(VISIONS_RADIANCE_PACKED_RECONSTRUCT)
 const auto& w=packedReconstructionWeights[unsigned(fx)*6u+unsigned(fy)];
 const uint32_t pa=(((a>>4)&15u)<<16)|(a&15u),pb=(((b>>4)&15u)<<16)|(b&15u);
 const uint32_t pc=(((c>>4)&15u)<<16)|(c&15u),pd=(((d>>4)&15u)<<16)|(d&15u);
 // Each 16-bit lane is at most 15*30+15 = 465, so the low-lane sum cannot carry.
 const uint32_t sum=pa*w.a+pb*w.b+pc*w.c+pd*w.d+((15u<<16)|15u);
 const unsigned high=((sum>>16)&0xffffu)/30u,low=(sum&0xffffu)/30u;
 return uint8_t(high*16u+low);
#else
 const int c0=5-fx,c1=fx,f0=6-fy,f1=fy;
 auto channel=[&](unsigned shift){const int p=int((a>>shift)&15u),q=int((b>>shift)&15u),r=int((c>>shift)&15u),s=int((d>>shift)&15u);return unsigned(((p*c0+q*c1)*f0+(r*c0+s*c1)*f1+15)/30);};
 return uint8_t(channel(4)*16u+channel(0));
#endif
}
#endif
uint8_t composite(uint8_t ground,uint8_t light){
 const unsigned a=std::min(7u,(unsigned(light>>4)+1u)/2u),b=std::min(7u,(unsigned(light&15u)+1u)/2u);
 if(!a&&!b)return ground;
 if(!ground)return uint8_t(192+a*8+b);
 const unsigned hue=a>2*b?0u:b>2*a?2u:1u,tier=(std::max(a,b)+1u)/3u;
 return uint8_t(ground+16u*(1u+hue*3u+std::min(2u,tier)));
}
RGB addLight(RGB base,RGB a,RGB b,unsigned x,unsigned y){return {uint8_t(std::min(255u,unsigned(base.r)+(a.r*x+b.r*y)/10)),uint8_t(std::min(255u,unsigned(base.g)+(a.g*x+b.g*y)/10)),uint8_t(std::min(255u,unsigned(base.b)+(a.b*x+b.b*y)/10))};}
uint16_t add565(uint16_t a,uint16_t b){const unsigned r=std::min(31u,unsigned(a>>11)+unsigned(b>>11)),g=std::min(63u,unsigned((a>>5)&63u)+unsigned((b>>5)&63u)),v=std::min(31u,unsigned(a&31u)+unsigned(b&31u));return uint16_t((r<<11)|(g<<5)|v);}
class Radiance final:public Scene {
 const unsigned family_;unsigned world_=0;uint32_t seed_=0,frame_=0;
 int x_=0,y_=0,eye_=0,yaw_=0,horizon_=-1;
#if defined(VISIONS_RADIANCE_EXACT_PREPARE_RAYS)
 int16_t *prepare_rx_=nullptr,*prepare_ry_=nullptr;
#endif
 uint8_t *height_=nullptr,*material_=nullptr,*density_=nullptr,*cloud_=nullptr,*image_=nullptr;
 uint16_t colors_[161]{},sky_[kHeight]{},emission_[64]{};
 const Theme& theme()const{return themes[world_];}
 int horizon()const{return horizon_<0?theme().horizon:horizon_;}
 int center(int q8)const{const uint32_t p=uint32_t(q8)*2u+((seed_&255u)<<8);return 64*256+osc(p,4*256)+osc(p*2u+12000u,2*256);}
 int datum(unsigned x)const{x&=127u;const int fall=world_==6?48:world_==7?56:world_==8?40:0;return fall?(x<=96?96-int(x*unsigned(fall)/96u):96-fall+int((x-96u)*unsigned(fall)/32u)):40;}
 int desiredEye(int q8,float altitude)const{const unsigned x=unsigned(q8)&QMask;return lerp(datum(x>>8),datum((x>>8)+1),int(x&255u))+theme().margin+int(unit(altitude)*24.0f+0.5f);}
 static unsigned column(int x,int y){return ((unsigned(y)>>9)&Mask)*Side+((unsigned(x)>>9)&Mask);}
 void terrain(){
  for(unsigned y=0;y<Side;++y)for(unsigned x=0;x<Side;++x){const unsigned wx=x*2+1,wy=y*2+1,i=y*Side+x;
   const int a=noise(seed_,wx,wy,32),b=noise(seed_^0x51ed270bu,wx,wy,8),c=noise(seed_^0x9e3779b9u,wx,wy,4),base=datum(wx);
   const int d=std::abs(int(wy)-center(int(wx*256))/256),ridge=255-std::abs(2*b-255);int h=base;unsigned m=1;
   switch(world_){
    case 0:{const int island=std::max(0,a-103);h=base+island*island/245+b/30;m=h>base+28?2u:h>base+12?3u:0u;if(m==0)h=base;break;}
    case 1:{const int crest=sine(wx*512u+wy*1536u+unsigned(a)*48u);h=base+(crest+32768)/2600+b/48;m=crest>12000?2u:1u;break;}
    case 2:{const int peak=std::max(0,255-std::abs(2*a-255)-92);h=base+peak*ridge/380+b/24;m=h>base+25?2u:3u;break;}
    case 3:{const int lx=int(wx&15u)-8,ly=int(wy&15u)-8,cap=std::max(0,49-lx*lx-ly*ly);h=base+a/24+cap*(2+c/90)/6;m=cap>10?3u:1u;break;}
    case 4:{const int lx=int(wx&31u)-16,ly=int(wy&31u)-16,rim=std::max(0,50-std::abs(lx*lx+ly*ly-120));h=base+a/20+rim/3;m=rim>24?2u:1u;break;}
    case 5:{const int land=std::max(0,a-132);h=base+land*land/230+b/32;m=h>base+17?3u:0u;if(m==0)h=base;break;}
    default:{const int tier=std::min(8,std::max(0,d-9+(a-128)/40)/4);h=base+tier*(world_==7?13:world_==6?11:8)+b/30;m=tier<1?0u:tier%3==0?3u:2u;if(world_==7&&tier>3&&ridge>215)h+=c/16;break;}
   }
   if(d<=5)h=base;else if(d<16)h=lerp(base,h,smooth((d-5)*256/11));
   height_[i]=uint8_t(clamp(h,0,255));material_[i]=uint8_t(m);
   density_[i]=uint8_t((noise(seed_^0x52414449u,wx,wy,32)*4+noise(seed_^0x4c554d45u,wx,wy,8)*3+c)/8);
  }
 }
 // Four finite depth samples of time-varying world-space emissive density.
 uint8_t glow(uint32_t wx,uint32_t wy,int height,unsigned layer)const{
  const unsigned x=(wx>>8)&127u,y=(wy>>8)&127u;const int h=height-datum(x);
  if(h<3||h>186)return 0;
  const unsigned driftX=(wx+frame_*13u)>>9,driftY=(wy-frame_*9u)>>9;
  const int n=density_[(driftY&Mask)*Side+(driftX&Mask)];
  const uint32_t phase=x*512u+y*1024u+frame_*91u;
  const int fold=osc(x*1024u+frame_*57u,10000)+osc(y*512u-frame_*43u,6000);
  const int filament=255-std::abs(sine(phase+uint32_t(fold)))/128;
  int a=0,b=0;
  if(world_==0||world_==1||world_==2||world_==6||world_==7){
   const int centerHeight=world_==2?111:world_==7?62:84;
   const int envelope=std::max(0,70-std::abs(h-centerHeight));
   const int ridge=std::max(0,filament-(world_==7?198:160));
   const int striation=osc(x*4096u+y*2048u+frame_*131u,22);
   a=ridge*envelope*std::max(24,n+striation)/110000;
   b=std::max(0,filament-126)*std::max(0,62-std::abs(h-centerHeight-35))*std::max(32,255-n)/170000;
   if(world_==7){const int pulse=2+osc(frame_*283u+x*8192u,2);a=a*pulse;b+=std::max(0,filament-229)*envelope/240;}
  }else if(world_==3){
   const int envelope=std::max(0,63-std::abs(h-65));a=std::max(0,n-111)*envelope/770;b=std::max(0,filament-184)*std::max(0,72-std::abs(h-42))/810;
  }else if(world_==4){
   const int envelope=std::max(0,96-std::abs(h-103));a=std::max(0,n+osc(phase+unsigned(h)*512u,48)-115)*envelope/940;b=std::max(0,146-n+osc(phase-unsigned(h)*768u,39))*envelope/1170;
  }else{
   const int envelope=std::max(0,49-std::abs(h-(world_==5?31:48)));a=std::max(0,n-85)*envelope/570;b=std::max(0,filament-132)*std::max(0,58-std::abs(h-60))/840;
  }
  const int weight=layer==0?3:layer==3?2:4;
  return accumulate(0,unsigned(clamp(a*weight/4,0,10)),unsigned(clamp(b*weight/4,0,10)));
 }
#if defined(VISIONS_RADIANCE_GLOW_PRECALC)
 // These values depend on column/layer/frame, never on cache row. Keep only
 // four contexts on the owner's stack; no persistent field buffer is added.
 struct GlowColumn { uint32_t phase;int16_t base,density,filament,striation,pulse; };
 static_assert(sizeof(GlowColumn)<=16,"glow column scratch budget");
 GlowColumn prepareGlowColumn(uint32_t wx,uint32_t wy)const{
  const unsigned x=(wx>>8)&127u,y=(wy>>8)&127u;
  const unsigned driftX=(wx+frame_*13u)>>9,driftY=(wy-frame_*9u)>>9;
  const int n=density_[(driftY&Mask)*Side+(driftX&Mask)];
  const uint32_t phase=x*512u+y*1024u+frame_*91u;
  const int fold=osc(x*1024u+frame_*57u,10000)+osc(y*512u-frame_*43u,6000);
  const int filament=255-std::abs(sine(phase+uint32_t(fold)))/128;
  const bool striated=world_==0||world_==1||world_==2||world_==6||world_==7;
  const int striation=striated?osc(x*4096u+y*2048u+frame_*131u,22):0;
  const int pulse=world_==7?2+osc(frame_*283u+x*8192u,2):0;
  return {phase,int16_t(datum(x)),int16_t(n),int16_t(filament),int16_t(striation),int16_t(pulse)};
 }
 uint8_t glowPrepared(const GlowColumn& g,int height,unsigned layer)const{
  const int h=height-g.base;
  if(h<3||h>186)return 0;
  const int n=g.density,filament=g.filament;const uint32_t phase=g.phase;
  int a=0,b=0;
  if(world_==0||world_==1||world_==2||world_==6||world_==7){
   const int centerHeight=world_==2?111:world_==7?62:84;
   const int envelope=std::max(0,70-std::abs(h-centerHeight));
   const int ridge=std::max(0,filament-(world_==7?198:160));
   a=ridge*envelope*std::max(24,n+g.striation)/110000;
   b=std::max(0,filament-126)*std::max(0,62-std::abs(h-centerHeight-35))*std::max(32,255-n)/170000;
   if(world_==7){a=a*g.pulse;b+=std::max(0,filament-229)*envelope/240;}
  }else if(world_==3){
   const int envelope=std::max(0,63-std::abs(h-65));a=std::max(0,n-111)*envelope/770;b=std::max(0,filament-184)*std::max(0,72-std::abs(h-42))/810;
  }else if(world_==4){
   const int envelope=std::max(0,96-std::abs(h-103));a=std::max(0,n+osc(phase+unsigned(h)*512u,48)-115)*envelope/940;b=std::max(0,146-n+osc(phase-unsigned(h)*768u,39))*envelope/1170;
  }else{
   const int envelope=std::max(0,49-std::abs(h-(world_==5?31:48)));a=std::max(0,n-85)*envelope/570;b=std::max(0,filament-132)*std::max(0,58-std::abs(h-60))/840;
  }
  const int weight=layer==0?3:layer==3?2:4;
  return accumulate(0,unsigned(clamp(a*weight/4,0,10)),unsigned(clamp(b*weight/4,0,10)));
 }
#endif
 void buildColors(){const auto& t=theme();const RGB base[]={t.water,t.soil,t.rock,t.plant};
  for(unsigned m=0;m<4;++m)for(unsigned shade=0;shade<4;++shade){const RGB lit=blend(blend(base[m],RGB{4,8,17},105),base[m],int(shade)*75);
   colors_[1+m*4+shade]=pack(lit);
   for(unsigned hue=0;hue<3;++hue)for(unsigned tier=0;tier<3;++tier){const unsigned power=1+tier*2;colors_[1+m*4+shade+16*(1+hue*3+tier)]=pack(addLight(lit,t.cloud0,t.cloud1,hue==2?0:power,hue==0?0:power));}
  }
  for(unsigned a=0;a<8;++a)for(unsigned b=0;b<8;++b)emission_[a*8+b]=pack(addLight(RGB{0,0,0},t.cloud0,t.cloud1,a,b));
 }
 void prepare(){const int hor=horizon(),focal=theme().focal,dx=sine(uint32_t(yaw_)+16384u),dy=sine(uint32_t(yaw_));
  for(int y=0;y<kHeight;++y)sky_[y]=pack(blend(theme().sky0,theme().sky1,clamp(y*255/std::max(1,hor),0,255)));
#if defined(VISIONS_RADIANCE_EXACT_PREPARE_RAYS)
  // These rays depend on column and yaw only; retain row-major cache writes below.
  for(int col=0;col<CW;++col){const int px=col*5+2,offset=px-kWidth/2;prepare_rx_[col]=int16_t((dx-dy*offset/190)/128);prepare_ry_[col]=int16_t((dy+dx*offset/190)/128);}
#endif
#if defined(VISIONS_RADIANCE_GLOW_PRECALC)
  // Per-cell prefixes are independent. Transpose preparation only, keeping
  // every cell's four saturating contributions in the original layer order.
  for(int col=0;col<CW;++col){
#if defined(VISIONS_RADIANCE_EXACT_PREPARE_RAYS)
   const int rx=prepare_rx_[col],ry=prepare_ry_[col];
#else
   const int px=col*5+2,rx=(dx-dy*(px-kWidth/2)/190)/128,ry=(dy+dx*(px-kWidth/2)/190)/128;
#endif
   GlowColumn contexts[Layers];
   for(unsigned l=0;l<Layers;++l){const int z=distances[l];contexts[l]=prepareGlowColumn(uint32_t(x_+rx*z),uint32_t(y_+ry*z));}
   for(int row=0;row<CH;++row){const int py=row*6+3;const unsigned i=unsigned(row*CW+col);uint8_t prefix=0;
    for(unsigned l=0;l<Layers;++l){const int z=distances[l],h=eye_-(py-hor)*z/focal;
     const uint8_t light=glowPrepared(contexts[l],h,l);prefix=accumulate(prefix,light>>4,light&15u);cloud_[l*Cache+i]=prefix;}
   }
  }
#else
  for(int row=0;row<CH;++row)for(int col=0;col<CW;++col){const int py=row*6+3;const unsigned i=unsigned(row*CW+col);uint8_t prefix=0;
#if defined(VISIONS_RADIANCE_EXACT_PREPARE_RAYS)
   const int rx=prepare_rx_[col],ry=prepare_ry_[col];
#else
   const int px=col*5+2,rx=(dx-dy*(px-kWidth/2)/190)/128,ry=(dy+dx*(px-kWidth/2)/190)/128;
#endif
   for(unsigned l=0;l<Layers;++l){const int z=distances[l],h=eye_-(py-hor)*z/focal;
    const uint8_t light=glow(uint32_t(x_+rx*z),uint32_t(y_+ry*z),h,l);prefix=accumulate(prefix,light>>4,light&15u);cloud_[l*Cache+i]=prefix;}
  }
#endif
 }
 void columns(unsigned begin,unsigned end,bool parallel){const int dx=sine(uint32_t(yaw_)+16384u),dy=sine(uint32_t(yaw_)),hor=horizon(),focal=theme().focal;
  for(unsigned w=begin;w<end;++w){const int x=int(voxelColumn(w,parallel,false)),rx=(dx-dy*(x-kWidth/2)/190)/128,ry=(dy+dx*(x-kWidth/2)/190)/128;
#if defined(VISIONS_RADIANCE_EXACT_RECONSTRUCT_MAP)
   const auto reconstruct_x=reconstructX(x);
#endif
   uint32_t sx=uint32_t(x_+rx*2),sy=uint32_t(y_+ry*2);int ceiling=kHeight;uint8_t depth[kHeight];
#if defined(VISIONS_RADIANCE_EXACT_DEPTH_CLASS)
   std::fill(depth,depth+kHeight,uint8_t(Layers));
#else
   std::fill(depth,depth+kHeight,uint8_t(255));
#endif
   for(int z=2;z<=Depth&&ceiling>0;++z){const unsigned wx=(sx>>9)&Mask,wy=(sy>>9)&Mask,i=wy*Side+wx;sx+=uint32_t(rx);sy+=uint32_t(ry);const int h=height_[i],n=(eye_-h)*focal;
    if(!voxelVisible(n,z,ceiling-hor))continue;
    const int top=std::max(0,hor+voxelDivideByDepth(n,unsigned(z),reciprocal[unsigned(z)]));const unsigned m=material_[i];int shade=2+(h-int(height_[wy*Side+((wx+1)&Mask)]))/4-(h-int(height_[((wy+1)&Mask)*Side+wx]))/6;
    if(m==0)shade+=osc(wx*3100u+wy*1700u+frame_*41u,1);
    shade=clamp(voxelFog(clamp(shade,1,3),0,clamp((z-34)*2,0,224)),0,3);
    const int code=1+int(m)*4+shade;
#if defined(VISIONS_RADIANCE_EXACT_DEPTH_CLASS)
    // Classify a visible depth once, then reuse that layer count for its pixels.
    const uint8_t layer_count=uint8_t(prefixCount(unsigned(z)));
#endif
    for(int y=ceiling-1;y>=top;--y){
#if defined(VISIONS_RADIANCE_EXACT_DEPTH_CLASS)
     depth[y]=layer_count;
#else
     depth[y]=uint8_t(z);
#endif
     image_[y*kWidth+x]=uint8_t(y==top?std::min(1+int(m)*4+3,code+1):code);
    }
    ceiling=top;
   }
   for(int y=ceiling-1;y>=0;--y)image_[y*kWidth+x]=0;
   for(int y=0;y<kHeight;++y){
#if defined(VISIONS_RADIANCE_EXACT_DEPTH_CLASS)
    const unsigned n=depth[y];
#else
    const unsigned n=prefixCount(depth[y]);
#endif
    if(n){auto& code=image_[y*kWidth+x];
#if defined(VISIONS_RADIANCE_EXACT_RECONSTRUCT_MAP)
     code=composite(code,reconstructMapped(cloud_+(n-1)*Cache,reconstruct_x,y));
#else
     code=composite(code,reconstruct(cloud_+(n-1)*Cache,x,y));
#endif
    }
   }
  }
 }
 void project(ComputeExecutor* worker){prepare();if(!worker){columns(0,kWidth,false);return;}worker->forRows(kWidth,[](void* p,unsigned a,unsigned b){static_cast<Radiance*>(p)->columns(a,b,true);},this);}
 public:
 explicit Radiance(unsigned family):family_(family){}
 const SceneInfo& info()const override{return kInfo[RadiancePolarIndex+family_];}
 bool supportsParallelUpdate()const override{return true;}
 bool init(Arena& a,uint32_t seed,unsigned preset)override{height_=a.array<uint8_t>(Cells);material_=a.array<uint8_t>(Cells);density_=a.array<uint8_t>(Cells);cloud_=a.array<uint8_t>(Cache*Layers);image_=a.array<uint8_t>(Pixels);
#if defined(VISIONS_RADIANCE_EXACT_PREPARE_RAYS)
  prepare_rx_=a.array<int16_t>(CW);prepare_ry_=a.array<int16_t>(CW);
#endif
  if(!height_||!material_||!density_||!cloud_||!image_
#if defined(VISIONS_RADIANCE_EXACT_PREPARE_RAYS)
   ||!prepare_rx_||!prepare_ry_
#endif
  )return false;
  world_=family_*3+preset%3;seed_=seed?seed:info().default_seed;frame_=0;horizon_=-1;x_=9*256;y_=center(x_);eye_=desiredEye(x_,0.5f);yaw_=clamp((center(x_+256)-center(x_-256))*18,-5000,5000);terrain();buildColors();project(nullptr);return !a.failed();}
 // Frame/camera state advance every time; cloud-depth caches and native image
 // are render products and can be rebuilt once after a hidden update group.
 void advanceFrame(const FrameContext& f){++frame_;const int step=9+int(unit(f.params.x)*12.0f+0.5f),nx=(x_+step)&QMask,ny=center(nx),ne=clamp(desiredEye(nx,f.params.y),eye_-2,eye_+2);
  if(ne>int(height_[column(nx,ny)])+8){x_=nx;y_=ny;eye_=ne;}yaw_=clamp((center(x_+256)-center(x_-256))*18,-5000,5000);horizon_=f.horizon_row>=32?clamp(f.horizon_row,32,144):-1;}
 void update(const FrameContext& f)override{advanceFrame(f);project(f.compute);}
 void updateBatch(const FrameContext* frames,unsigned count)override{if(!count)return;for(unsigned i=0;i<count;++i)advanceFrame(frames[i]);project(frames[count-1].compute);}
 void setHorizonRow(int16_t row,const Parameters&)override{horizon_=row>=32?clamp(row,32,144):-1;project(nullptr);}
 void renderSpan(int x,int y,int count,uint16_t* dst,const RenderContext& r)const override{const auto sky=sky_[y];const uint16_t star=pack(theme().cloud1);const int sunx=world_==8?224:248,suny=33,rad=world_==8?20:9;
  for(int k=0;k<count;++k){const int px=x+k;const unsigned code=image_[y*kWidth+px];if(code&&code<=160){dst[k]=colors_[code];continue;}
   uint16_t c=sky;const int a=px-sunx,b=y-suny,d=a*a+b*b;if(d<rad*rad)c=mix565(star,sky,64);else if(d<(rad+9)*(rad+9))c=mix565(c,star,40);
   if(y<80&&(px&3)==1&&(y&3)==1&&(mix(seed_+unsigned(px)*71u+unsigned(y)*319u)&63u)==0)c=star;
   if(code>=193){c=add565(c,emission_[code-192]);if(code>=248)c=mix565(c,r.palette[240],20);}
   dst[k]=c;
  }}
 uint64_t stateHash()const override{uint64_t h=hashBytes(height_,Cells);h=hashBytes(material_,Cells,h);h=hashBytes(density_,Cells,h);h=hashBytes(cloud_,Cache*Layers,h);h=hashBytes(image_,Pixels,h);h=hashWord(h,world_);h=hashWord(h,seed_);h=hashWord(h,frame_);h=hashWord(h,unsigned(x_));h=hashWord(h,unsigned(y_));h=hashWord(h,unsigned(eye_));h=hashWord(h,unsigned(yaw_));return hashWord(h,unsigned(horizon_));}
#if !defined(ARDUINO)
 void audit(RadianceAudit& a)const{unsigned active=0,dual=0;bool valid=true;for(int i=0;i<Cache;++i){unsigned prev=0;for(unsigned l=0;l<Layers;++l){const unsigned v=cloud_[l*Cache+i];valid=valid&&(v>>4)>=(prev>>4)&&(v&15u)>=(prev&15u);prev=v;}active+=prev!=0;dual+=(prev>>4)&&(prev&15u);}a={x_,y_,eye_,height_[column(x_,y_)],frame_,active,dual,valid};}
#endif
};
#if defined(VISIONS_RADIANCE_EXACT_PREPARE_RAYS)
static_assert(Cells*3+Cache*Layers+Pixels+sizeof(int16_t)*CW*2==99584,"arena accounting");
#else
static_assert(Cells*3+Cache*Layers+Pixels==99328,"arena accounting");
#endif
static_assert(sizeof(Radiance)<1152,"bounded scene object");
}
Scene* makeRadiancePolar(){return new(std::nothrow)Radiance(0);}
Scene* makeRadianceNebula(){return new(std::nothrow)Radiance(1);}
Scene* makeRadianceExpeditions(){return new(std::nothrow)Radiance(2);}
#if !defined(ARDUINO)
bool radianceOracle(){
 for(unsigned p=0;p<256;++p)for(unsigned a=0;a<16;++a)for(unsigned b=0;b<16;++b){const unsigned hi=std::min(15u,p/16+a),lo=std::min(15u,p%16+b);if(accumulate(uint8_t(p),a,b)!=hi*16+lo)return false;}
 for(unsigned d=0;d<256;++d){unsigned n=0;for(int z:distances)n+=unsigned(z)<d;if(prefixCount(d)!=n)return false;}
 std::array<uint8_t,Cache> field{};for(unsigned value:{0u,1u,16u,127u,255u}){field.fill(uint8_t(value));for(int y=0;y<kHeight;++y)for(int x=0;x<kWidth;++x)if(reconstruct(field.data(),x,y)!=value)return false;}
#if defined(VISIONS_RADIANCE_EXACT_RECONSTRUCT_MAP)
 for(unsigned mode=0;mode<3;++mode){for(unsigned i=0;i<Cache;++i)field[i]=uint8_t(mode==0?i*37u+11u:mode==1?mix(i*0x9e3779b9u)&255u:((i/CW)^i)&255u);for(int y=0;y<kHeight;++y)for(int x=0;x<kWidth;++x)if(reconstructMapped(field.data(),reconstructX(x),y)!=reconstruct(field.data(),x,y))return false;}
#endif
 for(unsigned g=0;g<=16;++g)for(unsigned l=0;l<256;++l){const unsigned out=composite(uint8_t(g),uint8_t(l));if(!l&&out!=g)return false;if(g&&(out<1||out>160||(out-1)%16!=(g-1)%16))return false;if(!g&&l&&out<193)return false;}
 return true;
}
bool inspectRadiance(const Scene& s,RadianceAudit& a){if(&s.info()!=&kInfo[RadiancePolarIndex]&& &s.info()!=&kInfo[RadianceNebulaIndex]&& &s.info()!=&kInfo[RadianceExpeditionsIndex])return false;static_cast<const Radiance&>(s).audit(a);return true;}
#endif
}}

#endif
