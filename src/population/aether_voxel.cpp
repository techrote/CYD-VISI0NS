// Reviewed PR scene; opt-in roster, original renderer retained.
#if defined(VISIONS_PR_SCENES_028_036)
#include "visions/population/common.h"
#include "visions/population/voxel_projection.h"
#include "visions/population/volume_voxel.h"
#include "visions/population/aether_voxel.h"
#include <array>
namespace visions { namespace population {
namespace {
constexpr int Side=64,Mask=63,Cells=4096,QMask=32767,Pixels=kWidth*kHeight;
constexpr unsigned Count=512,TileWidth=16,Tiles=kWidth/TileWidth,Words=Count/32,Depth=168;
struct RGB { uint8_t r,g,b; };
struct Theme { RGB sky0,sky1,water,soil,rock,plant,particle,highlight; int horizon,focal,margin; };
constexpr Theme themes[]={
 {{6,15,30},{91,142,157},{19,77,103},{103,112,105},{65,90,109},{87,137,119},{111,189,226},{226,244,255},100,80,29},
 {{23,38,65},{175,203,217},{63,106,140},{164,193,205},{126,155,185},{210,226,233},{208,230,246},{255,255,255},105,77,39},
 {{54,30,26},{231,176,104},{94,65,61},{174,105,54},{139,75,46},{206,143,77},{221,160,81},{255,235,161},106,69,42},
 {{4,11,23},{38,105,94},{22,79,88},{50,80,65},{63,109,100},{72,150,96},{173,246,101},{255,250,187},107,73,28},
 {{21,33,46},{153,193,132},{47,115,113},{112,112,75},{109,132,105},{85,158,89},{247,189,93},{255,243,186},104,76,35},
 {{4,25,48},{77,173,181},{21,96,150},{163,131,122},{106,114,174},{91,169,156},{104,235,217},{235,253,255},107,76,31},
 {{9,9,31},{106,65,122},{45,60,112},{114,91,125},{102,87,133},{165,114,164},{255,142,77},{255,244,175},110,72,39},
 {{8,10,38},{72,104,158},{30,72,119},{89,93,145},{69,88,149},{117,116,176},{70,224,242},{219,251,255},108,77,37},
 {{40,10,24},{222,108,60},{143,34,19},{138,73,50},{151,86,55},{193,127,59},{255,155,44},{255,239,152},97,88,30}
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
// Persistent Q8 toroidal X/Y, Q4 height, fixed integer velocities and lifetime.
struct Particle { uint16_t x,y,z,life; int8_t vx,vy,vz; uint8_t tone; };
struct Sprite { int16_t x,y; int8_t slant,spare; uint8_t depth,rx,ry,kind,code,halo; };
static_assert(sizeof(Particle)==12&&sizeof(Sprite)==12,"bounded layouts");
static_assert(Cells*2+Count*(sizeof(Particle)+sizeof(Sprite))+Tiles*Words*4+Pixels==98560,"arena accounting");
int wrapped(int a,int b){return int(unsigned(a-b+16384)&QMask)-16384;}
// Strict depth test, stable ties: terrain before particles, then ID order.
inline void claim(uint8_t* depth,uint8_t* image,int y,int x,uint8_t z,uint8_t code){if(z<depth[y]){depth[y]=z;image[y*kWidth+x]=code;}}
class Aether final : public Scene {
 const unsigned family_;unsigned world_=0;uint32_t seed_=0,frame_=0;
 int x_=0,y_=0,eye_=0,yaw_=0,horizon_=-1;unsigned projected_=0;
 uint8_t *height_=nullptr,*material_=nullptr,*image_=nullptr;
 Particle* particles_=nullptr;Sprite* sprites_=nullptr;uint32_t* tiles_=nullptr;
 uint16_t colors_[256]{},sky_[kHeight]{};uint8_t cloud_[kWidth]{};
 const Theme& theme()const{return themes[world_];}
 int horizon()const{return horizon_<0?theme().horizon:horizon_;}
 int center(int q8)const{const uint32_t p=uint32_t(q8)*2u+((seed_&255u)<<8);return 64*256+oscillate(p,3*256)+oscillate(p*2u+16000u,2*256);}
 int datum(unsigned x)const{x&=127u;if(world_==8)return x<=96?100-int(x*52u/96u):48+int((x-96u)*52u/32u);return world_==2?36:world_==5?28:world_==6?42:44;}
 int desiredEye(int q8,float altitude)const{const unsigned x=unsigned(q8)&QMask;return lerp(datum(x>>8),datum((x>>8)+1),int(x&255u))+theme().margin+int(unit(altitude)*24.0f+0.5f);}
 static unsigned column(int x,int y){return ((unsigned(y)>>9)&Mask)*Side+((unsigned(x)>>9)&Mask);}
 void terrain(){
  for(unsigned y=0;y<Side;++y)for(unsigned x=0;x<Side;++x){const unsigned wx=x*2+1,wy=y*2+1,i=y*Side+x;
   const int a=noise(seed_,wx,wy,32),b=noise(seed_^0x51ed270bu,wx,wy,8),c=noise(seed_^0x9e3779b9u,wx,wy,4),base=datum(wx);
   const int d=std::abs(int(wy)-center(int(wx*256))/256);int h=base;unsigned m=1;
   switch(world_){
    case 0:{const int island=std::max(0,a-108);h=base+island*island/275+b/24;m=island<22?0u:island<49?1u:2u;if(m==0)h=base;break;}
    case 1:{const int ridge=255-std::abs(2*a-255);h=base+std::max(0,ridge-126)*std::max(0,b-85)/235+b/26;m=h>base+20?2u:3u;break;}
    case 2:{const int wave=sine(wx*768u+wy*1280u+unsigned(a)*64u);h=base+(wave+32768)/1800+b/48;m=wave>17000?3u:wave<-18000?2u:1u;break;}
    case 3:{const int bank=std::max(0,a-124);h=base+bank*bank/410+b/42;m=bank<28?0u:3u;if(m==0)h=base;break;}
    case 4:{const int lx=int(wx&15u)-8,ly=int(wy&15u)-8,r2=lx*lx+ly*ly;const uint32_t key=mix(seed_^(wx/16)*0x9e3779b9u^(wy/16)*0x85ebca6bu);const int crown=std::max(0,42-r2);h=base+a/20+crown*(2+int(key&3u))/5;m=crown>8?3u:1u;break;}
    case 5:{const int ring=std::max(0,60-std::abs(a-160));h=base+ring*(b+40)/240;m=ring<14||b<85?0u:b>185?3u:2u;if(m==0)h=base;break;}
    case 6:{const int lx=int(wx&31u)-16,ly=int(wy&31u)-16,r2=lx*lx+ly*ly;const int rim=std::max(0,62-std::abs(r2-125));h=base+a/18+rim/3;m=rim>28?2u:1u;break;}
    case 7:{const int fault=std::abs(noise(seed_^0x4f4e494fu,wx,wy,16)-128);h=base+std::max(0,a-115)/3+std::min(fault,18);m=fault<6?0u:b>182?3u:2u;if(m==0)h=base;break;}
    default:{const int tier=std::min(7,std::max(0,d-8+(a-128)/32)/4);h=base+tier*12+b/30;m=tier==0?0u:tier%3==0?1u:2u;if(tier>=3&&c>215)h+=14;break;}
   }
   if(d<=6){h=base;if(world_==0||world_==3||world_==5||world_==8)m=0;}
   else if(d<18)h=lerp(base,h,smooth((d-6)*256/12));
   height_[i]=uint8_t(clamp(h,0,255));material_[i]=uint8_t(m);
  }
 }
 void spawn(unsigned i,bool first){
  uint32_t rng=mix(seed_^i*0x9e3779b9u^frame_*0x85ebca6bu);if(!rng)rng=1;
  auto rand=[&](unsigned n){return random32(rng)%n;};auto& p=particles_[i];p.x=uint16_t(rand(32768));p.y=uint16_t(rand(32768));
  if(world_==7){const unsigned cx=(p.x>>13)*8192u+4096u,cy=(p.y>>13)*8192u+4096u;
   const uint32_t angle=rand(65536);const int radius=5*256+int(rand(8*256));
   p.x=uint16_t(unsigned(int(cx)+oscillate(angle,radius))&QMask);p.y=uint16_t(unsigned(int(cy)+oscillate(angle+16384u,radius))&QMask);
  }
  const int ground=height_[column(p.x,p.y)];int z=ground+12+int(rand(105));p.life=uint16_t(90+rand(470));p.tone=uint8_t(rand(32));
  switch(world_){
   case 0:p.vx=int8_t(17+rand(30));p.vy=int8_t(8+rand(20));p.vz=int8_t(-24-int(rand(30)));if(!first)z=ground+115+int(rand(36));break;
   case 1:p.vx=int8_t(10+rand(22));p.vy=int8_t(-12+int(rand(25)));p.vz=int8_t(-5-int(rand(8)));if(!first)z=ground+105+int(rand(32));break;
   case 2:p.vx=int8_t(60+rand(48));p.vy=int8_t(16+rand(35));p.vz=int8_t(-3+int(rand(7)));z=ground+4+int(rand(70));break;
   case 3:p.vx=int8_t(-18+int(rand(37)));p.vy=int8_t(-18+int(rand(37)));p.vz=int8_t(-2+int(rand(5)));z=ground+8+int(rand(54));break;
   case 4:p.vx=int8_t(10+rand(28));p.vy=int8_t(-16+int(rand(33)));p.vz=int8_t(2+rand(7));z=ground+(first?8+int(rand(100)):6+int(rand(20)));break;
   case 5:p.vx=int8_t(-10+int(rand(21)));p.vy=int8_t(-8+int(rand(17)));p.vz=int8_t(5+rand(13));z=ground+(first?6+int(rand(85)):3+int(rand(10)));break;
   case 6:p.vx=int8_t(82+rand(40));p.vy=int8_t(-28-int(rand(35)));p.vz=int8_t(-20-int(rand(30)));z=ground+(first?30+int(rand(140)):130+int(rand(50)));break;
   case 7:p.vx=0;p.vy=0;p.vz=int8_t(2+rand(5));z=ground+(first?12+int(rand(125)):8+int(rand(32)));break;
   default:p.vx=int8_t(12+rand(50));p.vy=int8_t(-12+int(rand(25)));p.vz=int8_t(3+rand(12));z=ground+(first?8+int(rand(120)):5+int(rand(30)));break;
  }
  p.z=uint16_t(clamp(z,0,255)*16);
 }
 void advance(){for(unsigned i=0;i<Count;++i){auto& p=particles_[i];const uint32_t q=frame_*117u+i*2381u;
  int vx=p.vx,vy=p.vy,vz=p.vz;
  if(world_==1||world_==3||world_==4||world_==5||world_==8){vx+=oscillate(q,8);vy+=oscillate(q+16384u,8);}
  if(world_==3)vz+=oscillate(q*2u,3);
  if(world_==7){const int dx=int(p.x&8191u)-4096,dy=int(p.y&8191u)-4096;vx=clamp(-dy/42-dx/380,-96,96);vy=clamp(dx/42-dy/380,-96,96);vz+=oscillate(q,4);}
  p.x=uint16_t(unsigned(int(p.x)+vx)&QMask);p.y=uint16_t(unsigned(int(p.y)+vy)&QMask);
  const int z=int(p.z)+vz,ground=int(height_[column(p.x,p.y)])*16;
  if(!p.life||z<=ground+20||z>4080||z>ground+16*180){spawn(i,false);continue;}p.z=uint16_t(z);--p.life;
 }}
 void colors(){const auto& t=theme();const RGB base[]={t.water,t.soil,t.rock,t.plant};
  for(unsigned m=0;m<4;++m)for(int s=0;s<31;++s){const RGB shadow=blend(base[m],RGB{5,8,17},105),mist=blend(t.sky1,shadow,100);RGB c=s<8?blend(mist,shadow,s*32):s<20?blend(shadow,base[m],(s-8)*23):blend(base[m],RGB{250,242,216},(s-20)*13);colors_[1+m*31+unsigned(s)]=pack(c);}
  for(int s=0;s<64;++s){colors_[128+s]=pack(blend(t.sky1,t.particle,s*255/63));colors_[192+s]=pack(blend(t.particle,t.highlight,s*255/63));}}
 void prepare(){const int dx=sine(uint32_t(yaw_)+16384u),dy=sine(uint32_t(yaw_)),hor=horizon(),focal=theme().focal;
  for(int y=0;y<kHeight;++y)sky_[y]=pack(blend(theme().sky0,theme().sky1,clamp(y*255/std::max(1,hor),0,255)));
  for(unsigned x=0;x<unsigned(kWidth);++x)cloud_[x]=uint8_t(42+oscillate(x*203u+frame_*11u,14)+oscillate(x*517u+frame_*19u,7));
  std::fill(tiles_,tiles_+Tiles*Words,0u);projected_=0;
  for(unsigned i=0;i<Count;++i){auto& s=sprites_[i];s=Sprite{};const auto& p=particles_[i];const int wx=wrapped(p.x,x_),wy=wrapped(p.y,y_);
   const int forward=(wx*dx+wy*dy)/32768,side=(-wx*dy+wy*dx)/32768;if(forward<3*256||forward>90*256)continue;
   const int d=(forward+255)/256,px=kWidth/2+side*190/forward,py=hor+(eye_*16-int(p.z))*focal*16/forward;
   int rx=1,ry=1,slant=0;unsigned kind=1;
   switch(world_){
    case 0:kind=0;ry=clamp(84/d+2,3,18);slant=clamp(ry/3,1,5);rx=slant+1;break;
    case 1:kind=2;rx=ry=clamp(30/d+1,1,7);break;
    case 2:kind=3;rx=clamp(100/d+2,3,15);ry=clamp(28/d+1,1,5);break;
    case 3:kind=1;rx=ry=clamp(36/d+1,1,8);break;
    case 4:kind=2;rx=clamp(26/d+1,1,6);ry=clamp(48/d+1,1,8);break;
    case 5:kind=4;rx=ry=clamp(48/d+1,1,9);break;
    case 6:kind=0;ry=clamp(96/d+3,3,21);slant=-clamp(ry/2,1,9);rx=std::abs(slant)+1;break;
    case 7:kind=1;rx=ry=clamp(63/d+1,1,10);break;
    default:kind=0;ry=clamp(46/d+1,1,11);slant=-clamp(ry/3,1,4);rx=std::abs(slant)+1;break;
   }
   if(px+rx<0||px-rx>=kWidth||py+ry<0||py-ry>=kHeight)continue;
   s.x=int16_t(px);s.y=int16_t(py);s.depth=uint8_t(d);s.rx=uint8_t(rx);s.ry=uint8_t(ry);s.slant=int8_t(slant);s.kind=uint8_t(kind);
   const int twinkle=world_==3||world_==7?oscillate(frame_*119u+i*1373u,20):0;s.code=uint8_t(clamp(240-d/2+int(p.tone)/3+twinkle,170,255));s.halo=uint8_t(clamp(int(s.code)-60,128,200));
   const unsigned a=unsigned(std::max(0,px-rx))/TileWidth,b=unsigned(std::min(kWidth-1,px+rx))/TileWidth;
   for(unsigned tile=a;tile<=b;++tile)tiles_[tile*Words+i/32]|=uint32_t(1)<<(i&31u);
   ++projected_;
  }}
 void drawSprite(const Sprite& s,int x,uint8_t* depth){const int dx=x-int(s.x);if(std::abs(dx)>s.rx)return;
  const int rx=s.rx,ry=s.ry,rx2=rx*rx,ry2=ry*ry,area=rx2*ry2;
  for(int y=std::max(0,int(s.y)-ry);y<=std::min(kHeight-1,int(s.y)+ry);++y){
   if(s.depth>=depth[y])continue;
   const int dy=y-int(s.y);uint8_t code=0;
   if(s.kind==0){const int offset=dx-dy*int(s.slant)/ry;if(offset==0)code=dy>=0?s.code:s.halo;else if(std::abs(offset)==1&&s.depth<18)code=s.halo;}
   else{const int r=dx*dx*ry2+dy*dy*rx2;if(r>area)continue;
    if(s.kind==4){if(r>=area*2/5||rx==1)code=r>area*3/4?s.halo:s.code;}
    else if(s.kind==2){if(dx==0||dy==0||r<=area/4)code=s.code;else if(((x+y)&1)==0)code=s.halo;}
    else if(s.kind==3){if(r<=area/2||((x+y)&3)==0)code=s.halo;}
    else if(r<=area/3)code=s.code;else if(((x+y)&1)==0)code=s.halo;
   }if(code)claim(depth,image_,y,x,s.depth,code);
  }}
 void columns(unsigned a,unsigned b,bool parallel){const int dx=sine(uint32_t(yaw_)+16384u),dy=sine(uint32_t(yaw_)),hor=horizon(),focal=theme().focal;
  for(unsigned w=a;w<b;++w){const int x=int(voxelColumn(w,parallel,false)),rx=(dx-dy*(x-kWidth/2)/190)/128,ry=(dy+dx*(x-kWidth/2)/190)/128;
   uint32_t sx=uint32_t(x_+rx*2),sy=uint32_t(y_+ry*2);int ceiling=kHeight;uint8_t depth[kHeight];std::fill(depth,depth+kHeight,uint8_t(255));
   for(unsigned z=2;z<=Depth&&ceiling>0;++z){const unsigned wx=(sx>>9)&Mask,wy=(sy>>9)&Mask,i=wy*Side+wx;sx+=uint32_t(rx);sy+=uint32_t(ry);
    const int h=height_[i],n=(eye_-h)*focal;if(!voxelVisible(n,int(z),ceiling-hor))continue;
    const int top=std::max(0,hor+voxelDivideByDepth(n,z,reciprocal[z]));const unsigned m=material_[i];int shade=18+(h-int(height_[wy*Side+((wx+1)&Mask)]))*2-(h-int(height_[((wy+1)&Mask)*Side+wx]));
    if(m==0)shade+=oscillate(wx*3100u+wy*1700u+frame_*41u,6);
    shade=clamp(voxelFog(clamp(shade,8,28),4,clamp((int(z)-34)*2,0,224)),0,30);const int code=1+int(m)*31+shade;
    for(int y=ceiling-1;y>=top;--y){depth[y]=uint8_t(z);image_[y*kWidth+x]=uint8_t(y==top?std::min(1+int(m)*31+30,code+2):code);}ceiling=top;
   }
   for(int y=ceiling-1;y>=0;--y)image_[y*kWidth+x]=0;
   const uint32_t* list=tiles_+(unsigned(x)/TileWidth)*Words;
   for(unsigned word=0;word<Words;++word){uint32_t bits=list[word];while(bits){const unsigned bit=volumeFirstBit(bits);bits&=bits-1;drawSprite(sprites_[word*32+bit],x,depth);}}
  }}
 void project(ComputeExecutor* worker){prepare();if(!worker){columns(0,kWidth,false);return;}worker->forRows(kWidth,[](void* p,unsigned a,unsigned b){static_cast<Aether*>(p)->columns(a,b,true);},this);}
 public:
 explicit Aether(unsigned f):family_(f){}
 const SceneInfo& info()const override{return kInfo[AetherStormIndex+family_];}
 bool supportsParallelUpdate()const override{return true;}
 bool init(Arena& a,uint32_t seed,unsigned preset)override{height_=a.array<uint8_t>(Cells);material_=a.array<uint8_t>(Cells);particles_=a.array<Particle>(Count);sprites_=a.array<Sprite>(Count);tiles_=a.array<uint32_t>(Tiles*Words);image_=a.array<uint8_t>(Pixels);if(!height_||!material_||!particles_||!sprites_||!tiles_||!image_)return false;
  world_=family_*3+preset%3;seed_=seed?seed:info().default_seed;frame_=0;horizon_=-1;x_=9*256;y_=center(x_);eye_=desiredEye(x_,0.5f);yaw_=clamp((center(x_+256)-center(x_-256))*18,-5000,5000);terrain();colors();for(unsigned i=0;i<Count;++i)spawn(i,true);project(nullptr);return !a.failed();}
 // Particle motion and camera clearance advance for every supplied context;
 // only their final sprite/tile/native-image projection is omitted between them.
 void advanceFrame(const FrameContext& f){++frame_;advance();const int step=9+int(unit(f.params.x)*12.0f+0.5f),nx=(x_+step)&QMask,ny=center(nx),ne=clamp(desiredEye(nx,f.params.y),eye_-2,eye_+2);
  if(ne>int(height_[column(nx,ny)])+8){x_=nx;y_=ny;eye_=ne;}yaw_=clamp((center(x_+256)-center(x_-256))*18,-5000,5000);horizon_=f.horizon_row>=32?clamp(f.horizon_row,32,144):-1;}
 void update(const FrameContext& f)override{advanceFrame(f);project(f.compute);}
 void updateBatch(const FrameContext* frames,unsigned count)override{if(!count)return;for(unsigned i=0;i<count;++i)advanceFrame(frames[i]);project(frames[count-1].compute);}
 void setHorizonRow(int16_t row,const Parameters&)override{horizon_=row>=32?clamp(row,32,144):-1;project(nullptr);}
 void renderSpan(int x,int y,int count,uint16_t* dst,const RenderContext& r)const override{const auto& t=theme();const uint16_t glow=pack(t.highlight),haze=pack(t.sky1);const int sunx=world_==6?212:246,suny=world_==6?37:29,rad=world_==2?19:world_==6?23:12;
  for(int k=0;k<count;++k){const int px=x+k;const unsigned code=image_[y*kWidth+px];if(code){dst[k]=code>=192?mix565(colors_[code],r.palette[220],24):colors_[code];continue;}
   uint16_t c=sky_[y];const int a=px-sunx,b=y-suny,d=a*a+b*b;if(world_!=0&&world_!=3&&d<rad*rad)c=mix565(glow,haze,unsigned(clamp(45+a*3+b*3,0,150)));else if(d<(rad+10)*(rad+10))c=mix565(c,glow,42);
   const int band=std::abs(y-int(cloud_[px])-(world_==7?0:18));if(band<13)c=mix565(c,world_==7?colors_[185]:haze,unsigned((13-band)*(world_==7?13:6)));
   if((world_==3||world_==6||world_==7)&&y<85&&(px&3)==1&&(y&3)==1&&(mix(seed_+unsigned(px)*71u+unsigned(y)*319u)&63u)==0)c=glow;
   dst[k]=c;
  }}
 uint64_t stateHash()const override{uint64_t h=hashBytes(height_,Cells);h=hashBytes(material_,Cells,h);h=hashBytes(particles_,Count*sizeof(Particle),h);h=hashBytes(image_,Pixels,h);h=hashWord(h,world_);h=hashWord(h,seed_);h=hashWord(h,frame_);h=hashWord(h,unsigned(x_));h=hashWord(h,unsigned(y_));h=hashWord(h,unsigned(eye_));h=hashWord(h,unsigned(yaw_));return hashWord(h,unsigned(horizon_));}
#if !defined(ARDUINO)
 void audit(AetherAudit& a)const{
  unsigned live=0,projected=0;bool bins=true;
  for(unsigned i=0;i<Count;++i){const auto& p=particles_[i];const auto& s=sprites_[i];live+=p.x<=QMask&&p.y<=QMask&&p.z<=4080;projected+=s.depth!=0;
   for(unsigned tile=0;tile<Tiles;++tile){const bool actual=(tiles_[tile*Words+i/32]&(uint32_t(1)<<(i&31u)))!=0;
    const bool expected=s.depth&&int(s.x)+s.rx>=int(tile*TileWidth)&&int(s.x)-s.rx<int((tile+1)*TileWidth);
    bins=bins&&actual==expected;}
  }
  a={x_,y_,eye_,height_[column(x_,y_)],frame_,live,projected,bins&&projected==projected_};
 }
#endif
};
static_assert(sizeof(Aether)<1536,"bounded scene object");
}
Scene* makeAetherStorm(){return new(std::nothrow)Aether(0);}
Scene* makeAetherEcology(){return new(std::nothrow)Aether(1);}
Scene* makeAetherCosmos(){return new(std::nothrow)Aether(2);}
#if !defined(ARDUINO)
bool aetherDepthOracle(){std::array<uint8_t,Pixels> image{};uint32_t rng=0x41455448u;
 struct Hit {int y;uint8_t z,code;};
 for(unsigned trial=0;trial<128;++trial){image.fill(0);uint8_t depth[kHeight];std::fill(depth,depth+kHeight,uint8_t(255));std::array<Hit,128> hits{};
  // A terrain layer, then a randomized particle list including deliberate ties.
  for(int y=120;y<kHeight;++y)claim(depth,image.data(),y,17,40,17);
  for(unsigned j=0;j<hits.size();++j){auto& hit=hits[j];hit={int(random32(rng)%kHeight),uint8_t(j%4?2+random32(rng)%167:40),uint8_t(128+j)};claim(depth,image.data(),hit.y,17,hit.z,hit.code);}
  // Independent exhaustive nearest-hit reduction over the original list.
  for(int y=0;y<kHeight;++y){unsigned best=y>=120?40:255;uint8_t code=y>=120?17:0;
   for(const auto& hit:hits)if(hit.y==y&&hit.z<best){best=hit.z;code=hit.code;}
   if(depth[y]!=best||image[y*kWidth+17]!=code)return false;
   for(int x=0;x<kWidth;++x)if(x!=17&&image[y*kWidth+x])return false;}}
 return true;}
bool inspectAether(const Scene& s,AetherAudit& a){if(&s.info()!=&kInfo[AetherStormIndex]&& &s.info()!=&kInfo[AetherEcologyIndex]&& &s.info()!=&kInfo[AetherCosmosIndex])return false;static_cast<const Aether&>(s).audit(a);return true;}
#endif
}}

#endif
