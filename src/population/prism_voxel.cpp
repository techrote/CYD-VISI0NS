#include "visions/population/common.h"
#include "visions/population/prism_voxel.h"
#include <array>
namespace visions { namespace population {
namespace {
constexpr int BW=80,BH=60,Glow=BW*BH,Pixels=kWidth*kHeight,Capacity=1200;
constexpr int Near=12*256,Far=320*256,Loop=512*256,Spacing=32*256;
struct Vec { int x,y,z; };
struct Segment { int16_t x0,y0,x1,y1; uint8_t light,wide; };
static_assert(sizeof(Segment)==10,"compact segment");
static_assert(Pixels+2*Glow+Capacity*sizeof(Segment)==98400,"arena accounting");
struct RGB { uint8_t r,g,b; };
struct Theme { RGB top,bottom,a,b; };
constexpr Theme themes[]={
 {{3,6,20},{12,20,38},{35,230,247},{244,99,171}},
 {{7,7,22},{31,19,41},{255,205,89},{101,111,255}},
 {{10,4,24},{35,10,50},{238,55,234},{60,243,199}},
 {{2,16,26},{7,35,46},{31,238,181},{103,125,255}},
 {{7,9,22},{18,34,38},{231,191,83},{88,245,174}},
 {{6,9,30},{19,26,54},{125,133,255},{255,107,202}},
 {{4,12,28},{18,32,48},{72,229,255},{255,195,97}},
 {{13,6,26},{42,17,45},{255,115,71},{179,101,255}},
 {{20,6,16},{58,19,32},{255,172,45},{72,211,242}}
};
int clamp(int n,int a,int b){return std::max(a,std::min(b,n));}
int osc(uint32_t p,int a){return sine(p)*a/32768;}
int lerp(int a,int b,int t,int d){return (a*(d-t)+b*t)/d;}
uint8_t add(uint8_t a,uint8_t b){return uint8_t(std::min(15,int(a>>4)+int(b>>4))*16+std::min(15,int(a&15)+int(b&15)));}
uint8_t maximum(uint8_t a,uint8_t b){return uint8_t(std::max(a>>4,b>>4)*16+std::max(a&15,b&15));}
uint8_t half(uint8_t a){return uint8_t(((a>>4)/2)*16+(a&15)/2);}
uint8_t blendLight(uint8_t a,uint8_t b,int t){return uint8_t(((int(a>>4)*(4-t)+int(b>>4)*t+2)/4)*16+(int(a&15)*(4-t)+int(b&15)*t+2)/4);}
uint8_t blur(uint8_t a,uint8_t b,uint8_t c){return uint8_t(((int(a>>4)+2*int(b>>4)+int(c>>4)+2)/4)*16+(int(a&15)+2*int(b&15)+int(c&15)+2)/4);}
uint16_t pack(RGB c){return rgb565(c.r,c.g,c.b);}
uint16_t plus565(uint16_t a,uint16_t b){return uint16_t((std::min(31u,unsigned(a>>11)+unsigned(b>>11))<<11)|(std::min(63u,unsigned((a>>5)&63)+unsigned((b>>5)&63))<<5)|std::min(31u,unsigned(a&31)+unsigned(b&31)));}
// Clip camera-space segments before perspective division.
bool depthClip(Vec& a,Vec& b){
 if((a.z<Near&&b.z<Near)||(a.z>Far&&b.z>Far))return false;
 auto clip=[](Vec& p,const Vec& q,int z){const int d=q.z-p.z,t=z-p.z;p.x+=int(int64_t(q.x-p.x)*t/d);p.y+=int(int64_t(q.y-p.y)*t/d);p.z=z;};
 if(a.z<Near)clip(a,b,Near);else if(a.z>Far)clip(a,b,Far);
 if(b.z<Near)clip(b,a,Near);else if(b.z>Far)clip(b,a,Far);
 return true;
}
unsigned outcode(int x,int y){return (x<0?1u:x>=kWidth?2u:0u)|(y<0?4u:y>=kHeight?8u:0u);}
bool screenClip(int& ax,int& ay,int& bx,int& by){
 for(int i=0;i<8;++i){const unsigned a=outcode(ax,ay),b=outcode(bx,by);if(!(a|b))return true;if(a&b)return false;
  const unsigned c=a?a:b;int x=0,y=0;
  if(c&12u){y=c&4u?0:kHeight-1;x=ax+int(int64_t(bx-ax)*(y-ay)/(by-ay));}else{x=c&1u?0:kWidth-1;y=ay+int(int64_t(by-ay)*(x-ax)/(bx-ax));}
  if(a){ax=x;ay=y;}else{bx=x;by=y;}
 }return false;
}
class Prism final:public Scene {
 const unsigned family_;unsigned world_=0,travel_=0,phase_=0,seed_=0,frame_=0,count_=0,dropped_=0;
 int eye_=0,camX_=0,camY_=0,horizon_=-1,twist_=128;
 Segment* segments_=nullptr;uint8_t *image_=nullptr,*glow_=nullptr,*scratch_=nullptr;
 uint16_t colors_[256]{},sky_[kHeight]{};
 const Theme& theme()const{return themes[world_];}
 int route(unsigned q)const{const unsigned x=(q%Loop)/256;return world_==8?(x<=384?72-int(x*64u/384u):8+int((x-384u)*64u/128u)):0;}
 int horizon()const{return horizon_>=32?horizon_:kHeight/2;}
 void colors(){const auto& t=theme();for(unsigned a=0;a<16;++a)for(unsigned b=0;b<16;++b){
  const unsigned x=a*a+8*a,y=b*b+8*b;
  auto ch=[&](unsigned p,unsigned q){return uint8_t(std::min(255u,(p*x+q*y)/345u));};
  colors_[a*16+b]=pack({ch(t.a.r,t.b.r),ch(t.a.g,t.b.g),ch(t.a.b,t.b.b)});
 }for(int y=0;y<kHeight;++y){const int f=y*256/kHeight;sky_[y]=pack({uint8_t(lerp(t.top.r,t.bottom.r,f,256)),uint8_t(lerp(t.top.g,t.bottom.g,f,256)),uint8_t(lerp(t.top.b,t.bottom.b,f,256))});}}
 void emit(Vec a,Vec b,unsigned channel,unsigned energy){
  a.x-=camX_;b.x-=camX_;a.y-=camY_;b.y-=camY_;
  if(!depthClip(a,b))return;
  const int z=(a.z+b.z)/512,e=clamp((int(energy)*(320-z)+159)/320,0,15);
  if(!e)return;
  int ax=160+a.x*155/a.z,ay=horizon()-a.y*155/a.z,bx=160+b.x*155/b.z,by=horizon()-b.y*155/b.z;
  if(!screenClip(ax,ay,bx,by))return;
  if(count_==Capacity){++dropped_;return;}
  segments_[count_++]={int16_t(ax),int16_t(ay),int16_t(bx),int16_t(by),uint8_t(channel==0?e*16:channel==1?e:e*17),uint8_t(z<52)};
 }
 Vec point(int z,int base,int x,int y)const{return {x*256,(base+y)*256,z};}
 Vec rp(int z,int base,uint32_t p,int rx,int ry,int lean=0)const{return point(z+osc(p,lean*256),base,osc(p,rx),osc(p+16384u,ry));}
 void ring(int z,int base,uint32_t phase,int rx,int ry,unsigned sides,unsigned channel,unsigned e,int lean=0,bool star=false){
  for(unsigned j=0;j<sides;++j){const uint32_t a=phase+j*65536u/sides,b=phase+(j+1)*65536u/sides;
   const int ra=star&&j%2?3:5,rb=star&&(j+1)%2?3:5;
   emit(rp(z,base,a,rx*ra/5,ry*ra/5,lean),rp(z,base,b,rx*rb/5,ry*rb/5,lean),channel,e);}
 }
 void geometry(){count_=dropped_=0;const unsigned group=travel_/Spacing;const int offset=int(travel_%Spacing);
  for(int j=-1;j<=11;++j){const unsigned id=(group+unsigned(j))&15u;const int z=j*Spacing-offset,base=route(id*Spacing),next=route(((id+1)&15u)*Spacing);
   const uint32_t key=mix(seed_^id*0x9e3779b9u),p=phase_+id*4096u;
   switch(world_){
    case 0:
     ring(z,base,p,30,24,6,0,15);ring(z,base,p+5461u,24,19,6,1,13);
     for(unsigned i=0;i<6;++i){const uint32_t a=p+i*65536u/6u;emit(rp(z,base,a,30,24),rp(z+Spacing,next,a+4096u,30,24),i&1u,10);}break;
    case 1:
     ring(z,base,0,34,28,4,0,15);ring(z,base,8192u,28,22,4,1,12);
     for(int sign:{-1,1}){emit(point(z,base,sign*34,0),point(z+Spacing,next,sign*34,0),0,9);emit(point(z,base,sign*14,-24),point(z+Spacing,next,sign*14,-24),1,11);
      emit(point(z,base,sign*34,0),point(z+Spacing/2,base,sign*20,23),1,10);emit(point(z+Spacing/2,base,sign*20,23),point(z+Spacing,next,sign*34,0),0,11);}
     emit(point(z,base,0,28),point(z+Spacing,next,0,28),0,12);break;
    case 2:
     ring(z,base,p*2u,34,29,12,0,15,5,true);ring(z,base,0u-p,22,19,10,1,13,4,true);ring(z,base,p/2u,39,34,6,1,9);break;
    case 3:
     for(unsigned side=0;side<2;++side)for(unsigned k=0;k<8;++k){const uint32_t a=p+k*512u+side*32768u,b=p+(k+1)*512u+side*32768u;
      const int zz=z+int(k)*Spacing/8;emit(rp(zz,lerp(base,next,int(k),8),a,33,24),rp(zz+Spacing/8,lerp(base,next,int(k+1),8),b,33,24),side,15);}
     ring(z,base,p,33,24,8,1,7);break;
    case 4:
     for(int sign:{-1,1}){const int h=17+int(key&7u);const Vec a=point(z,base,sign*24,h),b=point(z+Spacing/2,base,sign*36,-h),c=point(z+Spacing,next,sign*24,h),d=point(z+Spacing/2,base,sign*23,4);
      emit(a,b,0,15);emit(b,c,1,13);emit(c,d,0,12);emit(d,a,1,15);emit(a,c,1,9);emit(d,b,0,15);}
     ring(z,base,p,39,31,5,0,7);break;
    case 5:
     for(int sign:{-1,1}){const int cx=sign*(24+int(key&7u)),cy=8+osc(p+unsigned(sign)*8192u,9),radius=9+osc(p,2);
      for(unsigned k=0;k<8;++k){const uint32_t a=k*8192u,b=(k+1)*8192u;Vec v=point(z+osc(a,radius*256),base,cx+osc(a+16384u,radius),cy),w=point(z+osc(b,radius*256),base,cx+osc(b+16384u,radius),cy);
       emit(v,w,0,15);emit(v,point(z,base,cx,cy+12),1,11);if(k%2==0)emit(v,point(v.z+osc(p+k*4096u,3*256),base,v.x/256,cy-15-osc(p+k*4096u,4)),1,13);}}
     break;
    case 6:
     for(int sign:{-1,1}){const int cx=sign*27,cy=osc(p,5);std::array<Vec,3> a{},b{};
      for(unsigned k=0;k<3;++k){const uint32_t t=p+k*65536u/3u;a[k]=point(z,base,cx+osc(t,12),cy+osc(t+16384u,15));b[k]=point(z+Spacing/2,base,cx+osc(t+8192u,12),cy+osc(t+24576u,15));}
      for(unsigned k=0;k<3;++k){emit(a[k],a[(k+1)%3],0,15);emit(b[k],b[(k+1)%3],1,13);emit(a[k],b[k],k&1u,12);}emit(point(z,base,sign*18,-22),point(z+Spacing,next,sign*18,-22),0,12);}break;
    case 7:
     ring(z,base,p,34,28,20,0,15,12);ring(z,base,0u-p,26,32,20,1,15,15);ring(z,base,p*2u,40,37,12,1,8,4);break;
    default:
     ring(z,base,p/3u,33,27,8,0,15,3);ring(z,base,p/3u+4096u,26,21,8,1,11);
     for(int sign:{-1,1}){emit(point(z,base,sign*23,-24),point(z+Spacing,next,sign*23,-24),1,14);emit(point(z,base,sign*32,0),point(z+Spacing,next,sign*32,0),0,10);}break;
   }
  }
 }
 void raster(unsigned a,unsigned b){const int y0=int(a)*4,y1=int(b)*4;std::fill(image_+y0*kWidth,image_+y1*kWidth,uint8_t(0));
  auto plot=[&](int x,int y,uint8_t c){if(unsigned(x)<unsigned(kWidth)&&y>=y0&&y<y1){auto& q=image_[y*kWidth+x];q=add(q,c);}};
  for(unsigned i=0;i<count_;++i){const auto& s=segments_[i];if(std::max(s.y0,s.y1)+1<y0||std::min(s.y0,s.y1)-1>=y1)continue;
   int x=s.x0,y=s.y0;const int dx=std::abs(s.x1-x),dy=-std::abs(s.y1-y),sx=x<s.x1?1:-1,sy=y<s.y1?1:-1;int error=dx+dy;
   for(int guard=0;guard<=kWidth+kHeight;++guard){plot(x,y,s.light);if(s.wide){if(dx>=-dy)plot(x,y+1,half(s.light));else plot(x+1,y,half(s.light));}if(x==s.x1&&y==s.y1)break;const int e=2*error;if(e>=dy){error+=dy;x+=sx;}if(e<=dx){error+=dx;y+=sy;}}
  }
  for(unsigned y=a;y<b;++y)for(int x=0;x<BW;++x){uint8_t v=0;for(int yy=0;yy<4;++yy)for(int xx=0;xx<4;++xx)v=maximum(v,image_[(y*4+yy)*kWidth+x*4+xx]);glow_[y*BW+x]=v;}
 }
 void horizontal(unsigned a,unsigned b){for(unsigned y=a;y<b;++y)for(int x=0;x<BW;++x){const auto* p=glow_+y*BW;scratch_[y*BW+x]=blur(p[std::max(0,x-1)],p[x],p[std::min(BW-1,x+1)]);}}
 void vertical(unsigned a,unsigned b){for(unsigned y=a;y<b;++y)for(int x=0;x<BW;++x)glow_[y*BW+x]=blur(scratch_[std::max(0,int(y)-1)*BW+x],scratch_[y*BW+x],scratch_[std::min(BH-1,int(y)+1)*BW+x]);}
 void project(ComputeExecutor* w){geometry();if(!w){raster(0,BH);horizontal(0,BH);vertical(0,BH);return;}
  w->forRows(BH,[](void* p,unsigned a,unsigned b){static_cast<Prism*>(p)->raster(a,b);},this);
  w->forRows(BH,[](void* p,unsigned a,unsigned b){static_cast<Prism*>(p)->horizontal(a,b);},this);
  w->forRows(BH,[](void* p,unsigned a,unsigned b){static_cast<Prism*>(p)->vertical(a,b);},this);}
 void camera(){eye_=route(travel_);camX_=osc(travel_/2u,4*256);camY_=eye_*256+osc(travel_,2*256);}
 public:
 explicit Prism(unsigned f):family_(f){}
 const SceneInfo& info()const override{return kInfo[PrismGatesIndex+family_];}
 bool supportsParallelUpdate()const override{return true;}
 bool init(Arena& a,uint32_t seed,unsigned preset)override{segments_=a.array<Segment>(Capacity);image_=a.array<uint8_t>(Pixels);glow_=a.array<uint8_t>(Glow);scratch_=a.array<uint8_t>(Glow);if(!segments_||!image_||!glow_||!scratch_)return false;world_=family_*3+preset%3;seed_=seed?seed:info().default_seed;frame_=0;travel_=9*256;phase_=seed_&65535u;twist_=128;horizon_=-1;camera();colors();project(nullptr);return !a.failed();}
 void update(const FrameContext& f)override{++frame_;travel_=(travel_+40u+unsigned(unit(f.params.x)*48.0f+0.5f))%Loop;twist_=int(unit(f.params.y)*256.0f+0.5f);phase_=(phase_+53u+unsigned(twist_/2))%(6u*65536u);horizon_=f.horizon_row>=32?clamp(f.horizon_row,32,144):-1;camera();project(f.compute);}
 void setHorizonRow(int16_t row,const Parameters&)override{horizon_=row>=32?clamp(row,32,144):-1;project(nullptr);}
 void renderSpan(int x,int y,int count,uint16_t* dst,const RenderContext& r)const override{const int gy=y/4,ny=std::min(gy+1,BH-1);const auto* a=glow_+gy*BW;const auto* b=glow_+ny*BW;
  for(int k=0;k<count;++k){const int px=x+k,gx=px/4,nx=std::min(gx+1,BW-1);const auto v=blendLight(blendLight(a[gx],a[nx],px&3),blendLight(b[gx],b[nx],px&3),y&3);const unsigned code=add(image_[y*kWidth+px],v);uint16_t c=plus565(sky_[y],colors_[code]);if(code>=238)c=mix565(c,r.palette[240],24);dst[k]=c;}}
 uint64_t stateHash()const override{uint64_t h=hashBytes(image_,Pixels);h=hashBytes(glow_,Glow,h);h=hashWord(h,world_);h=hashWord(h,seed_);h=hashWord(h,frame_);h=hashWord(h,travel_);h=hashWord(h,phase_);h=hashWord(h,unsigned(twist_));return hashWord(h,unsigned(horizon_));}
#if !defined(ARDUINO)
 void audit(PrismAudit& a)const{a={travel_,count_,dropped_,eye_,frame_};}
#endif
};
static_assert(sizeof(Prism)<1152,"bounded object");
}
Scene* makePrismGates(){return new(std::nothrow)Prism(0);}
Scene* makePrismLife(){return new(std::nothrow)Prism(1);}
Scene* makePrismExpeditions(){return new(std::nothrow)Prism(2);}
#if !defined(ARDUINO)
bool prismOracle(){
 for(unsigned a=0;a<256;++a)for(unsigned b=0;b<256;++b){const unsigned hi=std::min(15u,a/16+b/16),lo=std::min(15u,a%16+b%16);if(add(uint8_t(a),uint8_t(b))!=hi*16+lo)return false;}
 for(unsigned a=0;a<256;++a){if(blur(uint8_t(a),uint8_t(a),uint8_t(a))!=a)return false;for(int t=0;t<5;++t)if(blendLight(uint8_t(a),uint8_t(a),t)!=a)return false;}
 uint32_t rng=0x50524953u;for(unsigned i=0;i<100000;++i){auto coord=[&](){return int(random32(rng)%1000)-500;};Vec a{coord()*256,coord()*256,coord()*256},b{coord()*256,coord()*256,coord()*256};const bool expected=!(std::max(a.z,b.z)<Near||std::min(a.z,b.z)>Far);if(depthClip(a,b)!=expected)return false;if(expected&&(a.z<Near||a.z>Far||b.z<Near||b.z>Far))return false;
  int x=coord(),y=coord(),u=coord(),v=coord();if(screenClip(x,y,u,v)&&(outcode(x,y)||outcode(u,v)))return false;}
 return true;
}
bool inspectPrism(const Scene& s,PrismAudit& a){if(&s.info()!=&kInfo[PrismGatesIndex]&& &s.info()!=&kInfo[PrismLifeIndex]&& &s.info()!=&kInfo[PrismExpeditionsIndex])return false;static_cast<const Prism&>(s).audit(a);return true;}
#endif
}}
