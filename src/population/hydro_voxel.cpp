// Reviewed PR scene; opt-in roster, original renderer retained.
#if defined(VISIONS_PR_SCENES_028_036)
#include "visions/population/common.h"
#include "visions/population/voxel_projection.h"
#include "visions/population/hydro_voxel.h"
#include <array>
namespace visions { namespace population {
namespace {
constexpr int Side=64,Mask=63,Cells=4096,QMask=32767,Pixels=kWidth*kHeight,MirrorRows=kHeight/2;
constexpr unsigned Depth=168;
struct RGB { uint8_t r,g,b; };
struct Theme { RGB sky0,sky1,shore,rock,plant,crystal,water,deep,foam; int horizon,focal,margin,waves,mirror; };
constexpr Theme themes[]={
 {{9,23,45},{115,173,190},{123,133,125},{88,112,143},{72,125,105},{190,222,231},{32,113,139},{14,49,88},{214,242,245},104,78,31,2,3},
 {{47,29,55},{245,173,104},{206,166,106},{155,91,72},{86,151,120},{248,213,145},{35,166,164},{27,91,122},{255,237,172},108,72,34,3,2},
 {{4,7,28},{71,94,153},{109,116,157},{77,90,134},{67,108,134},{200,221,255},{48,95,169},{16,30,82},{219,239,255},106,76,30,5,3},
 {{12,36,59},{143,223,217},{211,185,125},{133,113,142},{48,176,149},{242,152,158},{72,211,189},{24,125,167},{241,255,231},109,71,33,2,1},
 {{15,39,42},{142,196,147},{159,142,83},{96,113,94},{77,163,74},{209,227,143},{77,153,111},{26,83,84},{218,246,179},105,76,32,3,2},
 {{9,9,35},{87,101,157},{116,100,153},{84,73,136},{68,134,151},{229,151,248},{46,139,185},{27,39,103},{137,250,242},106,73,31,3,2},
 {{18,39,57},{151,210,195},{158,137,99},{110,129,131},{107,177,103},{217,222,181},{56,156,165},{27,92,121},{241,253,241},97,91,34,5,2},
 {{32,12,34},{192,109,82},{143,81,57},{80,68,89},{119,99,83},{242,164,110},{92,110,145},{33,47,92},{218,225,244},99,88,34,5,2},
 {{23,27,54},{211,185,160},{181,149,112},{121,135,158},{115,171,155},{247,223,181},{51,162,182},{26,89,133},{255,248,218},103,79,33,3,3}
};
constexpr std::array<uint16_t,Depth+1> recips(){std::array<uint16_t,Depth+1> a{};for(unsigned z=2;z<=Depth;++z)a[z]=uint16_t(65536u/z);return a;}
constexpr auto reciprocal=recips();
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
// Nearest sampled mirrored land wins. Half-resolution vertical scratch
// is an explicit reflection-only approximation, not output downsampling.
void mirrorClaim(uint8_t* mirror,int top,int bottom,uint8_t code){
 top=clamp(top,0,kHeight);bottom=clamp(bottom,0,kHeight);
 if(top>=bottom)return;
 for(int y=top/2;y<(bottom+1)/2;++y)if(!mirror[y])mirror[y]=code;
}
class Hydro final:public Scene {
 const unsigned family_;unsigned world_=0;uint32_t seed_=0,frame_=0;
 int x_=0,y_=0,eye_=0,yaw_=0,horizon_=-1;
 uint8_t *bed_=nullptr,*mat_=nullptr,*surface_=nullptr,*light_=nullptr,*image_=nullptr;
 uint16_t colors_[256]{},sky_[kHeight]{};uint8_t levels_[Side]{};
 const Theme& theme()const{return themes[world_];}
 int horizon()const{return horizon_<0?theme().horizon:horizon_;}
 int center(int q8)const{const uint32_t p=uint32_t(q8)*2u+((seed_&255u)<<8);return 64*256+oscillate(p,4*256)+oscillate(p*2u+12000u,2*256);}
 int datum(unsigned x)const{x&=127u;const int fall=world_==6?48:world_==7?54:world_==8?36:0;return fall?(x<=96?100-int(x*unsigned(fall)/96u):100-fall+int((x-96u)*unsigned(fall)/32u)):56;}
 int desiredEye(int q8,float altitude)const{const unsigned x=unsigned(q8)&QMask;return lerp(datum(x>>8),datum((x>>8)+1),int(x&255u))+theme().margin+int(unit(altitude)*24.0f+0.5f);}
 static unsigned column(int x,int y){return ((unsigned(y)>>9)&Mask)*Side+((unsigned(x)>>9)&Mask);}
 void terrain(){
  for(unsigned x=0;x<Side;++x)levels_[x]=uint8_t(datum(x*2+1));
  for(unsigned y=0;y<Side;++y)for(unsigned x=0;x<Side;++x){const unsigned wx=x*2+1,wy=y*2+1,i=y*Side+x;
   const int a=noise(seed_,wx,wy,32),b=noise(seed_^0x51ed270bu,wx,wy,8),c=noise(seed_^0x9e3779b9u,wx,wy,4),level=levels_[x];
   const int d=std::abs(int(wy)-center(int(wx*256))/256),ridge=255-std::abs(2*b-255);
   int h=level-16;unsigned m=0;
   switch(world_){
    case 0:{const int land=std::max(0,a-105);h=level-17+land*land/205+b/23;m=h>level+24?1u:2u;break;}
    case 1:{const int island=std::max(0,a-132);h=level-12+island*island/240+b/31;m=h>level+12?2u:0u;if(ridge>224&&h<level+3){h+=5;m=3;}break;}
    case 2:{const int land=std::max(0,a-121);h=level-25+land*land/160+b/22;m=h>level+12?1u:0u;if(h>level+16&&c>215)h+=14;break;}
    case 3:{const int atoll=std::max(0,62-std::abs(a-165));h=level-16+atoll*ridge/220;m=atoll>32?3u:0u;if(h>level+9){h=level+9+c/24;m=1;}break;}
    case 4:{const int bank=std::max(0,a-118);h=level-10+bank*bank/290+b/36;m=bank>42?2u:0u;if(bank>32)h+=16+(bank-32)/2;if(ridge>215&&h>level-8&&h<level+8){h+=7;m=2;}break;}
    case 5:{const int island=std::max(0,a-115);h=level-14+island*island/260+b/27;m=ridge>205?3u:1u;if(h<level+4&&ridge>213)h+=5;break;}
    case 6:{const int tier=std::min(8,std::max(0,d-10+(a-128)/40)/3);h=level-14+tier*12+b/29;m=tier<2?0u:tier%3==0?2u:1u;break;}
    case 7:{const int tier=std::min(8,std::max(0,d-9)/4);h=level-12+tier*13+a/18;m=tier<2?0u:1u;if(tier>3&&ridge>174&&(wx&7u)<4){h+=14+c/20;m=3;}break;}
    default:{const int tier=std::min(6,std::max(0,d-11+(a-128)/32)/4);h=level-12+tier*8+b/22;m=tier<2?0u:b>160?2u:1u;if(tier<2&&ridge>215)h+=5;break;}
   }
   const int lane=world_>=6?level-17:std::min(h,level-7);
   if(d<=5)h=lane;else if(d<16)h=lerp(lane,h,smooth((d-5)*256/11));
   bed_[i]=uint8_t(clamp(h,0,255));mat_[i]=uint8_t(m);
  }
 }
 void waves(){
  std::array<int8_t,Side> a{},b{},c{};const int amp=theme().waves;
  for(unsigned i=0;i<Side;++i){a[i]=int8_t(oscillate(i*3072u+frame_*191u,amp));b[i]=int8_t(oscillate(i*5120u-frame_*127u,amp));c[i]=int8_t(oscillate(i*2048u+frame_*73u,2));}
  for(unsigned y=0;y<Side;++y)for(unsigned x=0;x<Side;++x){const unsigned i=y*Side+x;const int delta=(int(a[(x+y)&Mask])+int(b[(x+Side-y)&Mask]))/2+c[(x*2+y)&Mask];
   const int level=levels_[x];surface_[i]=uint8_t(clamp(std::max(int(bed_[i]),level+delta),0,255));}
  for(unsigned y=0;y<Side;++y)for(unsigned x=0;x<Side;++x){const unsigned i=y*Side+x;const int h=surface_[i];if(h<=bed_[i]){light_[i]=0;continue;}
   const int sx=h-int(surface_[y*Side+((x+1u)&Mask)]),sy=h-int(surface_[((y+1u)&Mask)*Side+x]);
   // Offset the bottom lookup by the wave slope, constrained to submerged cells.
   const unsigned bx=(x+unsigned(sx>1?1:sx<-1?-1:0))&Mask,by=(y+unsigned(sy>1?1:sy<-1?-1:0))&Mask,bi=by*Side+bx;
   const int depth=h-int(bed_[i]),bottom=bed_[bi]<h?int(bed_[bi]):int(bed_[i]);
   const int caustic=std::max(0,7-std::abs(int(a[(x+y)&Mask])-int(b[(x+Side-y)&Mask]))*2);
   const int glint=std::max(0,7-std::abs(sx-1)*2-std::abs(sy+1));
   int shade=clamp(13+sx*2-sy+glint+(depth<=14?caustic*2+int(mat_[bi])*2-(h-bottom)/4:0),0,30);
   const bool foam=(depth<=3&&(sx>1||sy>1))||(world_>=6&&sx+sy>5)||(world_==2&&sx+sy>7);
   light_[i]=uint8_t(foam?223:((depth<=14?128:160)+shade));
  }
 }
 void colors(){const auto& t=theme();const RGB lands[]={t.shore,t.rock,t.plant,t.crystal};
  for(unsigned m=0;m<4;++m)for(int s=0;s<31;++s){const RGB dark=blend(lands[m],RGB{4,8,17},107),mist=blend(t.sky1,dark,82);
   const RGB col=s<8?blend(mist,dark,s*32):s<20?blend(dark,lands[m],(s-8)*23):blend(lands[m],RGB{255,245,224},(s-20)*13);colors_[1+m*31+unsigned(s)]=pack(col);}
  for(int s=0;s<32;++s){colors_[128+s]=pack(blend(blend(t.water,t.shore,40),t.foam,s*4));colors_[160+s]=pack(blend(t.deep,t.water,64+s*6));colors_[192+s]=pack(blend(blend(t.water,t.sky1,96),t.foam,s*4));}
  colors_[223]=pack(t.foam);
  for(unsigned m=0;m<4;++m)for(int s=0;s<8;++s)colors_[224+m*8+unsigned(s)]=pack(blend(t.water,lands[m],70+s*19));
 }
 void columns(unsigned begin,unsigned end,bool parallel){
  const int dx=sine(uint32_t(yaw_)+16384u),dy=sine(uint32_t(yaw_)),hor=horizon(),focal=theme().focal;
  for(unsigned w=begin;w<end;++w){const int x=int(voxelColumn(w,parallel,false)),rx=(dx-dy*(x-kWidth/2)/190)/128,ry=(dy+dx*(x-kWidth/2)/190)/128;
   uint32_t sx=uint32_t(x_+rx*2),sy=uint32_t(y_+ry*2);int ceiling=kHeight;uint8_t mirror[MirrorRows]={};int8_t distort[kHeight]={};
   for(unsigned z=2;z<=Depth;++z){const unsigned wx=(sx>>9)&Mask,wy=(sy>>9)&Mask,i=wy*Side+wx;sx+=uint32_t(rx);sy+=uint32_t(ry);
    const int bed=bed_[i],level=levels_[wx],h=surface_[i],fog=clamp((int(z)-34)*2,0,224);const unsigned m=mat_[i];
    if(bed>level+3){const int start=hor+voxelDivideByDepth((eye_-level)*focal,z,reciprocal[z]);
     const int finish=hor+voxelDivideByDepth((eye_-2*level+bed)*focal,z,reciprocal[z]);
     const int shade=clamp(voxelFog(20+(bed-int(bed_[wy*Side+((wx+1u)&Mask)])),4,fog),0,30);
     mirrorClaim(mirror,start,finish,uint8_t(224+m*8u+unsigned(shade/4)));
    }
    if(ceiling<=0)continue;
    const int n=(eye_-h)*focal;if(!voxelVisible(n,int(z),ceiling-hor))continue;
    const int top=std::max(0,hor+voxelDivideByDepth(n,z,reciprocal[z]));
    if(light_[i]){const int slope=h-int(surface_[wy*Side+((wx+1u)&Mask)]);const uint8_t code=light_[i];
     const int offset=clamp(slope*2+oscillate(frame_*97u+wx*1300u+wy*1700u,2),-12,12);
     for(int y=ceiling-1;y>=top;--y){image_[y*kWidth+x]=code;distort[y]=int8_t(offset);}
    }else{const int gx=bed-int(bed_[wy*Side+((wx+1u)&Mask)]),gy=bed-int(bed_[((wy+1u)&Mask)*Side+wx]);const int shade=clamp(voxelFog(clamp(18+gx*2-gy,8,29),4,fog),0,30);
     const int code=1+int(m)*31+shade;for(int y=ceiling-1;y>=top;--y)image_[y*kWidth+x]=uint8_t(y==top?std::min(1+int(m)*31+30,code+2):code);
    }ceiling=top;
   }
   for(int y=ceiling-1;y>=0;--y)image_[y*kWidth+x]=0;
   for(int y=ceiling;y<kHeight;++y){auto& code=image_[y*kWidth+x];if(code<128||code>=192)continue;
    const int shade=int(code)&31,src=clamp(y+int(distort[y]),0,kHeight-1)/2;const bool shallow=code<160;
    const int grazing=std::max(0,86-std::abs(y-hor));const int reflect=theme().mirror*20+grazing/2-(shallow?38:0)-std::abs(int(distort[y]))*2;
    // Coherent material ramps avoid screen-locked dither stripes. Roughness
    // and grazing angle choose a reflection ramp; wave normals perturb it.
    if(reflect>28){
     if(mirror[src])code=mirror[src];else code=uint8_t(192+clamp(shade+grazing/12,0,30));
    }
    // Narrow world-wave-modulated solar/lunar glitter, not a second light ray.
    const int sunx=world_==1?235:world_==2?78:247;
    const int sparkle=std::max(0,18-std::abs(x-sunx)/2-std::abs(int(distort[y]))*2);
    if(!shallow&&sparkle>8&&shade>18&&code<224)code=uint8_t(192+clamp(shade+sparkle/2,0,30));
   }
  }
 }
 void project(ComputeExecutor* worker){for(int y=0;y<kHeight;++y)sky_[y]=pack(blend(theme().sky0,theme().sky1,clamp(y*255/std::max(1,horizon()),0,255)));if(!worker){columns(0,kWidth,false);return;}worker->forRows(kWidth,[](void* p,unsigned a,unsigned b){static_cast<Hydro*>(p)->columns(a,b,true);},this);}
 public:
 explicit Hydro(unsigned family):family_(family){}
 const SceneInfo& info()const override{return kInfo[HydroMirrorIndex+family_];}
 bool supportsParallelUpdate()const override{return true;}
 bool init(Arena& a,uint32_t seed,unsigned preset)override{bed_=a.array<uint8_t>(Cells);mat_=a.array<uint8_t>(Cells);surface_=a.array<uint8_t>(Cells);light_=a.array<uint8_t>(Cells);image_=a.array<uint8_t>(Pixels);if(!bed_||!mat_||!surface_||!light_||!image_)return false;
  world_=family_*3+preset%3;seed_=seed?seed:info().default_seed;frame_=0;horizon_=-1;x_=9*256;y_=center(x_);eye_=desiredEye(x_,0.5f);yaw_=clamp((center(x_+256)-center(x_-256))*18,-5000,5000);terrain();colors();waves();project(nullptr);return !a.failed();}
 // Surface waves feed camera clearance, so rebuild them for each context.
 // Reproject only after the last context because images are not simulation input.
 void advanceFrame(const FrameContext& f){++frame_;waves();const int step=9+int(unit(f.params.x)*12.0f+0.5f),nx=(x_+step)&QMask,ny=center(nx),ne=clamp(desiredEye(nx,f.params.y),eye_-2,eye_+2);
  if(ne>int(surface_[column(nx,ny)])+8){x_=nx;y_=ny;eye_=ne;}yaw_=clamp((center(x_+256)-center(x_-256))*18,-5000,5000);horizon_=f.horizon_row>=32?clamp(f.horizon_row,32,144):-1;}
 void update(const FrameContext& f)override{advanceFrame(f);project(f.compute);}
 void updateBatch(const FrameContext* frames,unsigned count)override{if(!count)return;for(unsigned i=0;i<count;++i)advanceFrame(frames[i]);project(frames[count-1].compute);}
 void setHorizonRow(int16_t row,const Parameters&)override{horizon_=row>=32?clamp(row,32,144):-1;project(nullptr);}
 void renderSpan(int x,int y,int count,uint16_t* dst,const RenderContext& r)const override{const int sunx=world_==1?235:world_==2?78:247,suny=world_==2?35:29,rad=world_==1?23:world_==2?17:12;const uint16_t glow=pack(theme().foam);
  for(int k=0;k<count;++k){const int px=x+k;const unsigned code=image_[y*kWidth+px];if(code){dst[k]=(world_==5&&code>=128&&code<160)?mix565(colors_[code],r.palette[220],42):colors_[code];continue;}
   uint16_t c=sky_[y];const int a=px-sunx,b=y-suny,d=a*a+b*b;if(d<rad*rad)c=mix565(glow,sky_[y],unsigned(clamp(30+a*3+b*3,0,144)));else if(d<(rad+9)*(rad+9))c=mix565(c,glow,68);
   if((world_==2||world_==5)&&y<85&&(px&3)==1&&(y&3)==1&&(mix(seed_+unsigned(px)*71u+unsigned(y)*319u)&63u)==0)c=glow;
   dst[k]=c;}}
 uint64_t stateHash()const override{uint64_t h=hashBytes(bed_,Cells);h=hashBytes(mat_,Cells,h);h=hashBytes(surface_,Cells,h);h=hashBytes(light_,Cells,h);h=hashBytes(image_,Pixels,h);h=hashWord(h,world_);h=hashWord(h,seed_);h=hashWord(h,frame_);h=hashWord(h,unsigned(x_));h=hashWord(h,unsigned(y_));h=hashWord(h,unsigned(eye_));h=hashWord(h,unsigned(yaw_));return hashWord(h,unsigned(horizon_));}
#if !defined(ARDUINO)
 void audit(HydroAudit& a)const{unsigned wet=0,shallow=0;bool valid=true;for(unsigned i=0;i<Cells;++i){wet+=surface_[i]>bed_[i];shallow+=surface_[i]>bed_[i]&&surface_[i]-bed_[i]<=14;valid=valid&&surface_[i]>=bed_[i]&&bool(light_[i])==(surface_[i]>bed_[i]);}a={x_,y_,eye_,surface_[column(x_,y_)],frame_,wet,shallow,valid};}
#endif
};
static_assert(Cells*4+Pixels==93184,"arena accounting");
static_assert(sizeof(Hydro)<1280,"bounded scene object");
}
Scene* makeHydroMirror(){return new(std::nothrow)Hydro(0);}
Scene* makeHydroShoals(){return new(std::nothrow)Hydro(1);}
Scene* makeHydroRivers(){return new(std::nothrow)Hydro(2);}
#if !defined(ARDUINO)
bool hydroReflectionOracle(){uint32_t rng=0x48594452u;for(unsigned trial=0;trial<128;++trial){std::array<uint8_t,MirrorRows> mirror{},reference{};
 for(unsigned j=0;j<128;++j){int a=int(random32(rng)%320)-40,b=int(random32(rng)%320)-40;if(a>b)std::swap(a,b);const uint8_t code=uint8_t(224+j%32);mirrorClaim(mirror.data(),a,b,code);
  for(int y=0;y<MirrorRows;++y){if(!reference[y]&&std::max(y*2,a)<std::min(y*2+2,b))reference[y]=code;if(reference[y]!=mirror[y])return false;}}
 }return true;}
bool inspectHydro(const Scene& s,HydroAudit& a){if(&s.info()!=&kInfo[HydroMirrorIndex]&& &s.info()!=&kInfo[HydroShoalsIndex]&& &s.info()!=&kInfo[HydroRiversIndex])return false;static_cast<const Hydro&>(s).audit(a);return true;}
#endif
}}

#endif
