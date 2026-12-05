// Reviewed PR scene; opt-in roster, original renderer retained.
#if defined(VISIONS_PR_SCENES_028_036)
#include "visions/population/common.h"
#include "visions/population/voxel_projection.h"
#include "visions/population/nimbus_voxel.h"
#include <array>
namespace visions { namespace population {
namespace {
constexpr int Side=64,Mask=63,Cells=4096,QMask=32767,Pixels=kWidth*kHeight;
constexpr int CW=80,CH=48,Cache=CW*CH,Depth=168;
struct RGB { uint8_t r,g,b; };
struct Theme { RGB sky0,sky1,water,soil,rock,plant,cloud0,cloud1; int horizon,focal,margin,low,high,cut0,cut1; };
constexpr Theme themes[]={
 {{24,51,93},{167,210,226},{45,116,151},{157,166,158},{92,134,165},{100,156,137},{139,171,194},{251,253,249},108,78,64,30,136,102,131},
 {{43,17,50},{245,164,111},{105,97,135},{181,118,76},{132,86,104},{163,135,93},{161,96,123},{255,229,183},108,76,38,88,148,105,135},
 {{13,38,81},{146,204,233},{50,111,164},{193,216,224},{121,156,186},{153,190,199},{124,173,206},{235,253,255},110,75,40,92,144,132,118},
 {{16,42,84},{134,221,216},{35,135,169},{168,173,140},{111,164,180},{65,161,119},{137,200,199},{242,255,231},104,76,61,32,135,101,146},
 {{13,18,38},{91,110,133},{41,77,117},{104,104,115},{78,85,113},{90,121,118},{65,81,105},{184,203,208},108,80,34,80,133,88,103},
 {{13,38,48},{139,204,167},{32,125,133},{151,151,100},{100,145,123},{76,158,92},{115,166,145},{234,249,202},107,72,35,84,133,102,125},
 {{18,47,79},{170,210,221},{37,122,158},{142,143,111},{98,138,151},{81,158,116},{126,164,189},{245,255,245},100,83,40,16,119,113,131},
 {{24,16,41},{142,108,137},{53,77,131},{132,99,100},{87,78,106},{112,125,119},{92,94,133},{223,211,218},102,83,37,82,137,92,113},
 {{47,25,56},{239,182,126},{76,123,153},{193,145,94},{139,112,137},{126,166,116},{182,144,155},{255,242,195},101,79,38,18,126,113,130}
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
// Reject rays facing away from the plane. Depth units match terrain sampling.
uint8_t planeDepth(int numerator,int dy){
 if(!dy||!numerator||((dy<0)!=(numerator<0)))return 0;
 const int z=numerator/dy;return z>=4&&z<=Depth?uint8_t(z):0;
}
unsigned coverage(unsigned a,unsigned b){return a+(255u-a)*b/255u;}
uint8_t composite(uint8_t ground,uint8_t z,uint8_t z0,uint8_t z1,unsigned a,unsigned b){
 const unsigned alpha=coverage(z0&&z0<z?a:0,z1&&z1<z?b:0);
 if(!alpha)return ground;
 if(ground)return uint8_t(ground+std::min(5u,(alpha*5u+127u)/255u)*32u);
 return uint8_t(193u+alpha*62u/255u);
}
int sample(const uint8_t* field,uint32_t x,uint32_t y){
 const unsigned ix=(x>>9)&Mask,iy=(y>>9)&Mask;const int fx=int((x>>1)&255u),fy=int((y>>1)&255u);
 return lerp(lerp(field[iy*Side+ix],field[iy*Side+((ix+1)&Mask)],fx),lerp(field[((iy+1)&Mask)*Side+ix],field[((iy+1)&Mask)*Side+((ix+1)&Mask)],fx),fy);
}
// Native output reconstructs 80x48 cloud-cache centers (4x+1,5y+2).
int reconstruct(const uint8_t* field,int x,int y){
 const int u=clamp(x-1,0,(CW-1)*4),v=clamp(y-2,0,(CH-1)*5),ix=u/4,iy=v/5,fx=u%4,fy=v%5;
 const int nx=std::min(ix+1,CW-1),ny=std::min(iy+1,CH-1);
 return ((field[iy*CW+ix]*(4-fx)+field[iy*CW+nx]*fx)*(5-fy)+(field[ny*CW+ix]*(4-fx)+field[ny*CW+nx]*fx)*fy+10)/20;
}
class Nimbus final:public Scene {
 const unsigned family_;unsigned world_=0;uint32_t seed_=0,frame_=0;
 int x_=0,y_=0,eye_=0,yaw_=0,horizon_=-1;
 uint8_t *height_=nullptr,*material_=nullptr,*density_=nullptr,*cloud_=nullptr,*image_=nullptr;
 uint8_t depths_[2][kHeight]{};uint16_t colors_[193]{},sky_[kHeight]{};
 const Theme& theme()const{return themes[world_];}
 int horizon()const{return horizon_<0?theme().horizon:horizon_;}
 int center(int q8)const{const uint32_t p=uint32_t(q8)*2u+((seed_&255u)<<8);return 64*256+osc(p,4*256)+osc(p*2u+12000u,2*256);}
 int datum(unsigned x)const{x&=127u;const int fall=world_==6?48:world_==7?56:world_==8?36:0;return fall?(x<=96?96-int(x*unsigned(fall)/96u):96-fall+int((x-96u)*unsigned(fall)/32u)):40;}
 int desiredEye(int q8,float altitude)const{const unsigned x=unsigned(q8)&QMask;return lerp(datum(x>>8),datum((x>>8)+1),int(x&255u))+theme().margin+int(unit(altitude)*24.0f+0.5f);}
 static unsigned column(int x,int y){return ((unsigned(y)>>9)&Mask)*Side+((unsigned(x)>>9)&Mask);}
 void terrain(){
  for(unsigned y=0;y<Side;++y)for(unsigned x=0;x<Side;++x){const unsigned wx=x*2+1,wy=y*2+1,i=y*Side+x;
   const int a=noise(seed_,wx,wy,32),b=noise(seed_^0x51ed270bu,wx,wy,8),c=noise(seed_^0x9e3779b9u,wx,wy,4),base=datum(wx);
   const int d=std::abs(int(wy)-center(int(wx*256))/256),ridge=255-std::abs(2*b-255);int h=base;unsigned m=1;
   switch(world_){
    case 0:{const int mountain=std::max(0,a-98);h=base+mountain*mountain/175+b/20;m=h>base+55?2u:h>base+20?3u:0u;if(m==0)h=base;break;}
    case 1:{const int mesa=std::max(0,a-117)/5;h=base+mesa*2+b/27;m=mesa>15?2u:1u;if(mesa>18&&ridge>220)h+=12;break;}
    case 2:{const int peak=std::max(0,255-std::abs(2*a-255)-112);h=base+peak*ridge/490+b/28;m=h>base+25?2u:3u;break;}
    case 3:{const int island=std::max(0,a-110);h=base+island*island/175+b/21;m=h>base+48?2u:h>base+17?3u:0u;if(m==0)h=base;break;}
    case 4:{const int ravine=std::min(7,std::max(0,d-8)/4);h=base+ravine*8+b/22;m=ravine<1?0u:2u;break;}
    case 5:{const int hills=std::max(0,a-75);h=base+hills*ridge/730+b/40;m=ridge>185?3u:1u;break;}
    case 6:{const int tier=std::min(7,std::max(0,d-7+(a-128)/32)/4);h=base+tier*11+b/26;m=tier<1?0u:tier%3==0?3u:2u;break;}
    case 7:{const int tier=std::min(8,std::max(0,d-9)/4);h=base+tier*12+a/24;m=tier<1?0u:2u;if(tier>3&&ridge>200)h+=10+c/25;break;}
    default:{const int tier=std::min(6,std::max(0,d-10+(a-128)/32)/5);h=base+tier*9+b/25;m=tier<1?0u:b>155?3u:1u;break;}
   }
   if(d<=5)h=base;else if(d<16)h=lerp(base,h,smooth((d-5)*256/11));
   height_[i]=uint8_t(clamp(h,0,255));material_[i]=uint8_t(m);
   const int n0=noise(seed_^0x434c4f55u,wx,wy,32),n1=noise(seed_^0x464f4721u,wx,wy,8),n2=noise(seed_^0x57494e44u,wx,wy,4);
   density_[i]=uint8_t((n0*5+n1*2+n2)/8);
   const unsigned cy=world_==2?(wy*2u)&127u:wy;
   density_[Cells+i]=uint8_t((noise(seed_^0x414e5649u,wx,cy,32)*4+noise(seed_^0x43495252u,wx,wy,8)*3+n2)/8);
  }
 }
 void buildColors(){const auto& t=theme();const RGB base[]={t.water,t.soil,t.rock,t.plant};
  for(unsigned m=0;m<4;++m)for(int s=0;s<8;++s){const RGB dark=blend(base[m],RGB{6,11,24},112),mist=blend(t.sky1,dark,100);
   const RGB lit=s<2?blend(mist,dark,s*128):s<6?blend(dark,base[m],(s-2)*64):blend(base[m],RGB{255,248,226},(s-5)*61);
   for(unsigned fog=0;fog<6;++fog){const unsigned code=1+m*8u+unsigned(s)+fog*32u;colors_[code]=pack(blend(lit,t.cloud1,int(fog)*49));}
  }
 }
 void prepare(){const int hor=horizon(),focal=theme().focal,dx=sine(uint32_t(yaw_)+16384u),dy=sine(uint32_t(yaw_));
  for(int y=0;y<kHeight;++y)sky_[y]=pack(blend(theme().sky0,theme().sky1,clamp(y*255/std::max(1,hor),0,255)));
  // Horizontal slabs follow the local route datum in descending worlds.
  const unsigned q=unsigned(x_)&QMask;const int base=lerp(datum(q>>8),datum((q>>8)+1),int(q&255u)),altitudes[]={base+theme().low,base+theme().high};
  for(unsigned l=0;l<2;++l){const int n=(eye_-altitudes[l])*focal,cut=l?theme().cut1:theme().cut0,drift=osc(frame_*51u+l*8192u,7);
   for(int y=0;y<kHeight;++y)depths_[l][y]=planeDepth(n,y-hor);
   for(int row=0;row<CH;++row){const unsigned z=depths_[l][row*5+2];
    for(int col=0;col<CW;++col){int alpha=0;
     if(z){const int px=col*4+1,rx=(dx-dy*(px-kWidth/2)/190)/128,ry=(dy+dx*(px-kWidth/2)/190)/128;
      const uint32_t wx=uint32_t(x_+rx*int(z))+frame_*(l?17u:29u),wy=uint32_t(y_+ry*int(z))-frame_*(l?23u:11u);
      const int density=sample(density_+l*Cells,wx,wy);alpha=clamp((density+drift-cut)*(l?4:5),0,255);
      alpha=alpha*std::min(28,int(Depth)-int(z))/28;
     }
     cloud_[l*Cache+row*CW+col]=uint8_t(alpha);
    }
   }
  }
 }
 void columns(unsigned begin,unsigned end,bool parallel){const int dx=sine(uint32_t(yaw_)+16384u),dy=sine(uint32_t(yaw_)),hor=horizon(),focal=theme().focal;
  for(unsigned w=begin;w<end;++w){const int x=int(voxelColumn(w,parallel,false)),rx=(dx-dy*(x-kWidth/2)/190)/128,ry=(dy+dx*(x-kWidth/2)/190)/128;
   uint32_t sx=uint32_t(x_+rx*2),sy=uint32_t(y_+ry*2);int ceiling=kHeight;uint8_t depth[kHeight];std::fill(depth,depth+kHeight,uint8_t(255));
   for(int z=2;z<=Depth&&ceiling>0;++z){const unsigned wx=(sx>>9)&Mask,wy=(sy>>9)&Mask,i=wy*Side+wx;sx+=uint32_t(rx);sy+=uint32_t(ry);const int h=height_[i],n=(eye_-h)*focal;
    if(!voxelVisible(n,z,ceiling-hor))continue;
    const int top=std::max(0,hor+voxelDivideByDepth(n,unsigned(z),reciprocal[unsigned(z)]));const unsigned m=material_[i];int shade=5+(h-int(height_[wy*Side+((wx+1)&Mask)]))/3-(h-int(height_[((wy+1)&Mask)*Side+wx]))/4;
    if(m==0)shade+=osc(wx*3100u+wy*1700u+frame_*41u,2);
    shade=clamp(voxelFog(clamp(shade,2,6),1,clamp((z-34)*2,0,224)),0,7);
    const int code=1+int(m)*8+shade;for(int y=ceiling-1;y>=top;--y){depth[y]=uint8_t(z);image_[y*kWidth+x]=uint8_t(y==top?std::min(1+int(m)*8+7,code+1):code);}ceiling=top;
   }
   for(int y=ceiling-1;y>=0;--y)image_[y*kWidth+x]=0;
   for(int y=0;y<kHeight;++y){unsigned a=0,b=0;
    if(depths_[0][y]&&depths_[0][y]<depth[y])a=unsigned(reconstruct(cloud_,x,y));
    if(depths_[1][y]&&depths_[1][y]<depth[y])b=unsigned(reconstruct(cloud_+Cache,x,y));
    auto& code=image_[y*kWidth+x];code=composite(code,depth[y],depths_[0][y],depths_[1][y],a,b);
   }
  }
 }
 void project(ComputeExecutor* worker){prepare();if(!worker){columns(0,kWidth,false);return;}worker->forRows(kWidth,[](void* p,unsigned a,unsigned b){static_cast<Nimbus*>(p)->columns(a,b,true);},this);}
 public:
 explicit Nimbus(unsigned family):family_(family){}
 const SceneInfo& info()const override{return kInfo[NimbusSkiesIndex+family_];}
 bool supportsParallelUpdate()const override{return true;}
 bool init(Arena& a,uint32_t seed,unsigned preset)override{height_=a.array<uint8_t>(Cells);material_=a.array<uint8_t>(Cells);density_=a.array<uint8_t>(Cells*2);cloud_=a.array<uint8_t>(Cache*2);image_=a.array<uint8_t>(Pixels);if(!height_||!material_||!density_||!cloud_||!image_)return false;
  world_=family_*3+preset%3;seed_=seed?seed:info().default_seed;frame_=0;horizon_=-1;x_=9*256;y_=center(x_);eye_=desiredEye(x_,0.5f);yaw_=clamp((center(x_+256)-center(x_-256))*18,-5000,5000);terrain();buildColors();project(nullptr);return !a.failed();}
 // Camera and frame state advance for every context; final-only projection
 // rebuilds the height-tested cloud layers and indexed image before observation.
 void advanceFrame(const FrameContext& f){++frame_;const int step=9+int(unit(f.params.x)*12.0f+0.5f),nx=(x_+step)&QMask,ny=center(nx),ne=clamp(desiredEye(nx,f.params.y),eye_-2,eye_+2);
  if(ne>int(height_[column(nx,ny)])+8){x_=nx;y_=ny;eye_=ne;}yaw_=clamp((center(x_+256)-center(x_-256))*18,-5000,5000);horizon_=f.horizon_row>=32?clamp(f.horizon_row,32,144):-1;}
 void update(const FrameContext& f)override{advanceFrame(f);project(f.compute);}
 void updateBatch(const FrameContext* frames,unsigned count)override{if(!count)return;for(unsigned i=0;i<count;++i)advanceFrame(frames[i]);project(frames[count-1].compute);}
 void setHorizonRow(int16_t row,const Parameters&)override{horizon_=row>=32?clamp(row,32,144):-1;project(nullptr);}
 void renderSpan(int x,int y,int count,uint16_t* dst,const RenderContext& r)const override{const auto& t=theme();const uint16_t glow=pack(t.cloud1),shadow=pack(t.cloud0),sky=sky_[y];const int sunx=world_==1||world_==8?224:248,suny=32,rad=world_==1||world_==8?21:12;
  for(int k=0;k<count;++k){const int px=x+k;const unsigned code=image_[y*kWidth+px];if(code&&code<=192){dst[k]=colors_[code];continue;}
   uint16_t c=sky;const int a=px-sunx,b=y-suny,d=a*a+b*b;if(d<rad*rad)c=glow;else if(d<(rad+12)*(rad+12))c=mix565(c,glow,74);
   if(code>=193){const unsigned alpha=(code-193u)*255u/62u;const uint16_t tint=mix565(shadow,glow,std::min(255u,alpha*3u/2u));c=mix565(c,tint,alpha);}
   if(code>=246)c=mix565(c,r.palette[240],24);
   dst[k]=c;
  }}
 uint64_t stateHash()const override{uint64_t h=hashBytes(height_,Cells);h=hashBytes(material_,Cells,h);h=hashBytes(density_,Cells*2,h);h=hashBytes(cloud_,Cache*2,h);h=hashBytes(image_,Pixels,h);h=hashWord(h,world_);h=hashWord(h,seed_);h=hashWord(h,frame_);h=hashWord(h,unsigned(x_));h=hashWord(h,unsigned(y_));h=hashWord(h,unsigned(eye_));h=hashWord(h,unsigned(yaw_));return hashWord(h,unsigned(horizon_));}
#if !defined(ARDUINO)
 void audit(NimbusAudit& a)const{unsigned l[2]={};bool valid=true;for(unsigned j=0;j<2;++j)for(int row=0;row<CH;++row)for(int col=0;col<CW;++col){const unsigned v=cloud_[j*Cache+row*CW+col];l[j]+=v>0;valid=valid&&(!v||depths_[j][row*5+2]);}a={x_,y_,eye_,height_[column(x_,y_)],frame_,l[0],l[1],valid};}
#endif
};
static_assert(Cells*4+Cache*2+Pixels==100864,"arena accounting");
static_assert(sizeof(Nimbus)<1536,"bounded scene object");
}
Scene* makeNimbusSkies(){return new(std::nothrow)Nimbus(0);}
Scene* makeNimbusClimes(){return new(std::nothrow)Nimbus(1);}
Scene* makeNimbusExpeditions(){return new(std::nothrow)Nimbus(2);}
#if !defined(ARDUINO)
bool nimbusCloudOracle(){
 for(int n=-20000;n<=20000;n+=43)for(int dy=-240;dy<=240;++dy){const int z=dy?n/dy:0;const unsigned expect=(dy&&n&&((dy<0)==(n<0))&&z>=4&&z<=Depth)?unsigned(z):0;if(planeDepth(n,dy)!=expect)return false;}
 for(unsigned a=0;a<256;++a)for(unsigned b=0;b<256;++b){const unsigned ref=255u-((255u-a)*(255u-b)+254u)/255u;if(coverage(a,b)!=ref)return false;}
 // Exhaust representative equal/near/far/missing plane-depth cases using an
 // independently evaluated transparency product, including exact terrain ties.
 for(unsigned z:{2u,50u,168u,255u})for(unsigned z0:{0u,2u,49u,50u,51u,168u})for(unsigned z1:{0u,2u,49u,50u,51u,168u})for(unsigned a=0;a<256;a+=17)for(unsigned b=0;b<256;b+=17){
  const unsigned x=z0&&z0<z?a:0,y=z1&&z1<z?b:0;
  const unsigned opacity=255u-((255u-x)*(255u-y)+254u)/255u;
  const unsigned land=17u+(opacity*5u+127u)/255u*32u,sky=opacity?193u+opacity*62u/255u:0u;
  if(composite(17,uint8_t(z),uint8_t(z0),uint8_t(z1),a,b)!=land||composite(0,uint8_t(z),uint8_t(z0),uint8_t(z1),a,b)!=sky)return false;
 }
 std::array<uint8_t,Cache> constant{};for(unsigned v:{0u,1u,127u,255u}){constant.fill(uint8_t(v));for(int y=0;y<kHeight;++y)for(int x=0;x<kWidth;++x)if(reconstruct(constant.data(),x,y)!=int(v))return false;}
 return true;
}
bool inspectNimbus(const Scene& s,NimbusAudit& a){if(&s.info()!=&kInfo[NimbusSkiesIndex]&& &s.info()!=&kInfo[NimbusClimesIndex]&& &s.info()!=&kInfo[NimbusExpeditionsIndex])return false;static_cast<const Nimbus&>(s).audit(a);return true;}
#endif
}}

#endif
