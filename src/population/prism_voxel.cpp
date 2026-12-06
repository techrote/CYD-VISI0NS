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
 {{20,6,16},{58,19,32},{255,172,45},{72,211,242}},
 {{4,6,21},{12,25,43},{49,218,255},{255,121,58}},
 {{12,4,28},{27,15,48},{231,66,255},{58,245,207}},
 {{4,10,23},{17,26,44},{123,199,255},{255,220,113}},
 {{5,8,22},{24,21,38},{255,171,58},{55,152,255}},
 {{4,15,19},{17,33,32},{77,249,170},{255,128,212}},
 {{9,5,24},{23,15,45},{103,140,255},{255,214,97}},
 {{2,11,24},{6,30,46},{36,214,246},{103,255,170}},
 {{12,5,24},{35,19,40},{255,100,126},{167,146,255}},
 {{6,6,22},{21,18,37},{249,180,72},{100,225,255}},
 {{6,7,22},{23,19,45},{66,240,214},{180,85,255}},
 {{7,8,27},{25,20,41},{255,102,203},{96,173,255}},
 {{17,6,21},{46,18,34},{255,140,51},{128,111,255}},
 {{4,6,22},{21,16,40},{58,235,247},{252,77,186}},
 {{8,5,24},{30,12,46},{159,104,255},{63,251,199}},
 {{4,10,25},{18,24,48},{98,205,255},{255,207,88}},
 {{4,12,24},{13,31,45},{70,211,252},{255,188,84}},
 {{9,5,25},{32,17,47},{255,161,79},{128,162,255}},
 {{15,8,19},{43,22,31},{255,157,47},{82,230,222}},
 {{3,12,24},{10,31,42},{54,236,185},{116,142,255}},
 {{10,6,22},{33,16,43},{252,104,161},{96,227,251}},
 {{10,8,24},{30,22,39},{255,209,67},{115,237,177}},
 {{6,5,23},{22,17,42},{119,155,255},{250,82,210}},
 {{3,12,26},{16,26,45},{62,226,251},{255,162,81}},
 {{16,5,24},{46,15,38},{255,109,76},{120,153,255}},
 {{4,7,24},{16,22,44},{75,218,255},{244,169,80}},
 {{9,5,25},{27,14,43},{245,82,182},{70,240,217}},
 {{6,6,23},{23,18,45},{135,118,255},{255,187,88}},
 {{9,9,23},{30,20,38},{245,156,64},{86,194,255}},
 {{4,14,24},{12,33,46},{57,227,245},{253,187,91}},
 {{7,6,24},{24,16,40},{201,124,255},{86,248,161}},
 {{3,12,24},{13,28,46},{62,240,220},{134,132,255}},
 {{10,5,24},{30,16,43},{255,98,181},{82,213,255}},
 {{8,7,26},{27,21,43},{255,218,92},{116,157,255}},
 {{4,8,25},{20,25,46},{60,227,255},{255,117,174}},
 {{10,6,24},{29,15,46},{179,105,255},{97,242,194}},
 {{17,6,23},{46,16,37},{255,168,62},{94,178,255}},
 {{4,9,27},{13,26,45},{84,226,255},{246,141,90}},
 {{10,5,24},{29,15,45},{246,93,209},{81,234,198}},
 {{4,7,24},{22,22,44},{122,150,255},{250,213,102}},
 {{5,12,23},{17,29,44},{255,173,66},{77,197,255}},
 {{7,7,28},{27,18,47},{94,243,224},{191,122,255}},
 {{17,8,23},{40,22,40},{255,140,65},{88,231,247}},
 {{7,5,26},{28,17,44},{244,93,183},{104,207,255}},
 {{4,10,25},{20,26,43},{100,156,255},{255,211,98}},
 {{3,14,24},{12,34,43},{70,237,183},{168,130,255}},
 {{8,7,27},{27,20,44},{253,183,72},{89,207,255}},
 {{6,9,24},{19,25,43},{142,130,255},{92,246,218}},
 {{16,6,23},{44,17,35},{255,153,68},{120,161,255}},
 {{1,2,5},{3,5,9},{230,239,250},{83,185,239}},
 {{0,3,1},{2,8,3},{89,255,125},{255,207,74}},
 {{3,1,3},{8,3,7},{255,87,113},{255,213,95}},
 {{2,0,5},{5,2,10},{205,95,255},{51,224,255}},
 {{0,2,0},{2,7,1},{105,255,116},{235,221,95}},
 {{3,0,4},{8,2,9},{241,78,191},{86,151,255}},
 {{0,2,0},{1,6,2},{105,255,108},{213,250,196}},
 {{1,2,0},{5,5,1},{255,203,77},{86,217,245}},
 {{3,1,0},{8,4,1},{251,162,66},{255,86,77}},
 {{0,2,4},{1,6,10},{73,225,255},{232,247,255}},
 {{2,1,4},{5,3,10},{255,215,85},{173,111,255}},
 {{0,1,3},{3,5,9},{231,239,247},{255,196,79}},
 {{0,1,4},{2,6,10},{90,230,255},{255,100,111}},
 {{1,1,4},{5,3,8},{255,205,80},{126,199,255}},
 {{1,2,3},{4,5,9},{102,255,185},{196,155,255}},
 {{0,2,0},{2,6,1},{102,255,122},{255,236,155}},
 {{2,0,4},{6,2,9},{247,85,209},{92,229,250}},
 {{0,2,3},{1,6,7},{82,226,252},{255,218,105}},
 {{0,2,1},{2,7,3},{105,255,138},{211,252,202}},
 {{2,1,0},{7,4,1},{255,189,72},{255,103,92}},
 {{3,0,4},{8,2,9},{228,95,255},{91,234,225}},
 {{1,1,4},{4,4,10},{119,203,255},{255,176,81}},
 {{0,2,4},{2,6,11},{81,228,252},{243,245,255}},
 {{3,1,0},{9,4,1},{255,180,65},{98,232,218}}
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
 int route(unsigned q)const{const unsigned x=(q%Loop)/256;return world_==8?(x<=384?72-int(x*64u/384u):8+int((x-384u)*64u/128u)):world_==20?(x<=384?88-int(x*80u/384u):8+int((x-384u)*80u/128u)):world_==32?(x<=384?104-int(x*96u/384u):8+int((x-384u)*96u/128u)):world_==44?(x<=384?120-int(x*112u/384u):8+int((x-384u)*112u/128u)):world_==56?(x<=384?136-int(x*128u/384u):8+int((x-384u)*128u/128u)):world_==60?(x<=384?80-int(x*72u/384u):8+int((x-384u)*72u/128u)):world_==68?(x<=384?128-int(x*120u/384u):8+int((x-384u)*120u/128u)):world_==74?12+osc(x*128u,12):world_==78?(x<=384?96-int(x*88u/384u):8+int((x-384u)*88u/128u)):world_==80?(x<=384?120-int(x*112u/384u):8+int((x-384u)*112u/128u)):0;}
 int horizon()const{return horizon_>=32?horizon_:kHeight/2;}
 void colors(){const auto& t=theme();for(unsigned a=0;a<16;++a)for(unsigned b=0;b<16;++b){
  const unsigned x=a*a+8*a,y=b*b+8*b;
  auto ch=[&](unsigned p,unsigned q){return uint8_t(std::min(255u,(p*x+q*y)/345u));};
  colors_[a*16+b]=pack({ch(t.a.r,t.b.r),ch(t.a.g,t.b.g),ch(t.a.b,t.b.b)});
 }for(int y=0;y<kHeight;++y){const int f=y*256/kHeight;sky_[y]=pack({uint8_t(lerp(t.top.r,t.bottom.r,f,256)),uint8_t(lerp(t.top.g,t.bottom.g,f,256)),uint8_t(lerp(t.top.b,t.bottom.b,f,256))});}}
 void emit(Vec a,Vec b,unsigned channel,unsigned energy){
  a.x-=camX_;b.x-=camX_;a.y-=camY_;b.y-=camY_;
  if(!depthClip(a,b))return;
  const int z=(a.z+b.z)/512;int e=clamp((int(energy)*(320-z)+159)/320,0,15);
  if((world_==9||world_==11||world_==14||world_==15||world_==17||world_==21||world_==22||world_==23||world_==26||world_==27||world_==28||world_==29||world_==30||world_==32||world_>=33)&&z>84)e=(e*(320-z)+118)/236;
  if(!e)return;
  int ax=160+a.x*155/a.z,ay=horizon()-a.y*155/a.z,bx=160+b.x*155/b.z,by=horizon()-b.y*155/b.z;
  if(!screenClip(ax,ay,bx,by))return;
  if(count_==Capacity){++dropped_;return;}
  segments_[count_++]={int16_t(ax),int16_t(ay),int16_t(bx),int16_t(by),uint8_t(channel==0?e*16:channel==1?e:e*17),uint8_t(z<(world_>=57?34:52))};
 }
 Vec point(int z,int base,int x,int y)const{return {x*256,(base+y)*256,z};}
 Vec rp(int z,int base,uint32_t p,int rx,int ry,int lean=0)const{return point(z+osc(p,lean*256),base,osc(p,rx),osc(p+16384u,ry));}
 void ring(int z,int base,uint32_t phase,int rx,int ry,unsigned sides,unsigned channel,unsigned e,int lean=0,bool star=false){
  for(unsigned j=0;j<sides;++j){const uint32_t a=phase+j*65536u/sides,b=phase+(j+1)*65536u/sides;
   const int ra=star&&j%2?3:5,rb=star&&(j+1)%2?3:5;
   emit(rp(z,base,a,rx*ra/5,ry*ra/5,lean),rp(z,base,b,rx*rb/5,ry*rb/5,lean),channel,e);}
 }
 void wireBox(int z,int base,int cx,int cy,int rx,int ry,int rz,unsigned e){
  std::array<Vec,8> v{};for(unsigned i=0;i<8;++i)v[i]=point(z+((i&4u)?rz:-rz)*256,base,cx+((i&1u)?rx:-rx),cy+((i&2u)?ry:-ry));
  for(unsigned i=0;i<8;++i)for(unsigned bit:{1u,2u,4u})if(!(i&bit))emit(v[i],v[i|bit],bit==4?1u:0u,e);
 }
 Vec rotate(int z,int base,int x,int y,int depth,uint32_t p)const{
  const int u=osc(p+16384u,x)-osc(p,depth),v=osc(p,x)+osc(p+16384u,depth);
  return point(z+v*256,base,u,y);
 }
#include "prism_more.inc"
#include "prism_lattice.inc"
#include "prism_sculptures.inc"
#include "prism_arcade.inc"
#include "prism_vector_more.inc"
 void extended(unsigned id,int z,int base,int next,uint32_t p,uint32_t key){
  switch(world_){
   case 9:{ // Torus Nexus: closed major/minor loops, rotating in three dimensions.
    if(id&1u)break;
    auto vertex=[&](unsigned a,unsigned b){const uint32_t u=a*65536u/12u,v=b*65536u/6u;const int r=25+osc(v+16384u,9),x=osc(u,r),y=osc(u+16384u,r),depth=osc(v,12);return rotate(z,base,x,y,depth,p/2u);};
    std::array<Vec,72> v{};for(unsigned a=0;a<12;++a)for(unsigned b=0;b<6;++b)v[a*6+b]=vertex(a,b);
    for(unsigned a=0;a<12;++a)for(unsigned b=0;b<6;++b){emit(v[a*6+b],v[((a+1)%12)*6+b],0,13);emit(v[a*6+b],v[a*6+(b+1)%6],1,11);}break;
   }
   case 10:{ // Moebius Ribbon: the final strip cross-section reverses its edges.
    if(id&1u)break;
    auto vertex=[&](unsigned j,int side){const uint32_t a=j*65536u/24u,t=j*32768u/24u+p;const int r=27+side*osc(t+16384u,8);return rotate(z,base,osc(a,r),osc(a+16384u,r),side*osc(t,14),p/2u);};
    for(unsigned j=0;j<24;++j){emit(vertex(j,-1),vertex(j+1,-1),0,15);emit(vertex(j,1),vertex(j+1,1),1,14);if(j%2==0)emit(vertex(j,-1),vertex(j,1),2,8);}break;
   }
   case 11:{ // Icosahedral Constellation: twelve vertices and thirty approximately equal edges.
    if(id&1u)break;
    for(int sign:{-1,1}){std::array<Vec,12> v{};std::array<std::array<int,3>,12> xyz{};unsigned n=0;
     for(int a:{-1,1})for(int b:{-1,1}){xyz[n++]={0,a*8,b*13};xyz[n++]={a*8,b*13,0};xyz[n++]={b*13,0,a*8};}
     for(unsigned i=0;i<12;++i){const auto& a=xyz[i];const int u=osc(p+16384u,a[0])-osc(p,a[2]),w=osc(p,a[0])+osc(p+16384u,a[2]);v[i]=point(z+w*256,base,sign*27+u,osc(p/2u,6)+a[1]);}
     for(unsigned a=0;a<12;++a)for(unsigned b=a+1;b<12;++b){const int x=xyz[a][0]-xyz[b][0],y=xyz[a][1]-xyz[b][1],d=xyz[a][2]-xyz[b][2];const int q=x*x+y*y+d*d;if(q>=240&&q<=270)emit(v[a],v[b],(a+b)&1u,13);}
    }break;
   }
   case 12:{ // Neon Metropolis: asymmetric towers, setbacks and elevated transit lines.
    for(int sign:{-1,1}){const int h=18+int((key>>(sign>0?9:0))&15u),cx=sign*(32+int(key&3u));wireBox(z,base,cx,h-23,9,h,10,12);wireBox(z,base,cx,2*h-21,5,3,6,10);
     emit(point(z,base,sign*18,-21),point(z+Spacing,next,sign*18,-21),1,15);emit(point(z,base,sign*25,17),point(z+Spacing,next,sign*25,17),0,10);}
    for(int x=-16;x<=16;x+=8)emit(point(z,base,x,-25),point(z+Spacing,next,x,-25),1,7);
    emit(point(z,base,-18,-25),point(z,base,18,-25),0,9);break;
   }
   case 13:{ // Lotus Vault: radial petal ribs with axial connectors.
    for(unsigned j=0;j<8;++j){const uint32_t a=p/3u+j*8192u;Vec prev=rp(z-8*256,base,a,16,13);
     for(unsigned k=1;k<=5;++k){const int radius=16+osc(k*65536u/10u,21),zz=z+int(k)*Spacing/5-8*256;const Vec v=rp(zz,lerp(base,next,int(k),5),a+k*700u,radius,radius*4/5);emit(prev,v,j&1u,14);prev=v;}}
    ring(z,base,p/3u,17,14,8,1,12);break;
   }
   case 14:{ // Hypercube Procession: rotate four-dimensional vertices, then project 4D->3D.
    if(id&1u)break;
    std::array<Vec,16> v{};
    for(unsigned i=0;i<16;++i){const int a=i&1u?16:-16,b=i&2u?16:-16,c=i&4u?16:-16,d=i&8u?16:-16;
     const int x=osc(p+16384u,a)-osc(p,d),w=osc(p,a)+osc(p+16384u,d),y=osc(p/2u+16384u,b)-osc(p/2u,c),depth=osc(p/2u,b)+osc(p/2u+16384u,c),den=56-w;
     v[i]=point(z+depth*56*256/den,base,x*56/den,y*56/den);}
    for(unsigned i=0;i<16;++i)for(unsigned bit:{1u,2u,4u,8u})if(!(i&bit))emit(v[i],v[i|bit],bit==8u?1u:0u,15);
    ring(z,base,p/3u,37,31,6,1,7);break;
   }
   case 15:{ // Wavefront Ocean: continuous oscillating wire surface below the camera.
    auto wave=[&](int x,int k){const int zz=z+k*Spacing/4,worldZ=int(id)*32+k*8;const int h=-21+osc(phase_+unsigned(x)*1024u+unsigned(worldZ)*512u,7)+osc(phase_*2u-unsigned(worldZ)*1024u+unsigned(x)*512u,3);return point(zz,lerp(base,next,k,4),x,h);};
    for(int k=0;k<4;++k)for(int x=-40;x<=40;x+=10){emit(wave(x,k),wave(x,k+1),1,12);if(x<40)emit(wave(x,k),wave(x+10,k),0,14);}
    for(int sign:{-1,1})emit(point(z,base,sign*40,8),point(z+Spacing,next,sign*40,8),0,7);break;
   }
   case 16:{ // Harmonic Organ: linked Fourier ribbons and vertical harmonics.
    for(int sign:{-1,1})for(unsigned strand=0;strand<3;++strand){auto vertex=[&](unsigned k){const uint32_t a=p+k*512u+strand*16384u;return point(z+int(k)*Spacing/8,lerp(base,next,int(k),8),sign*(21+int(strand)*6)+osc(a*2u,6),osc(a,18)+osc(a*3u,5));};
     for(unsigned k=0;k<8;++k)emit(vertex(k),vertex(k+1),strand&1u,14);if(strand==1){emit(vertex(0),point(z,base,sign*27,-25),1,8);emit(vertex(4),point(z+Spacing/2,base,sign*27,-25),0,8);}}
    break;
   }
   case 17:{ // Lissajous Bloom: closed three-axis harmonic curves.
    if(id&1u)break;
    for(unsigned strand=0;strand<2;++strand){auto vertex=[&](unsigned k){const uint32_t t=k*65536u/40u;return rotate(z,base,osc(t*3u+p+strand*8192u,32),osc(t*2u+strand*16384u,24),osc(t*5u+p/2u,14),p/3u);};
     for(unsigned k=0;k<40;++k)emit(vertex(k),vertex(k+1),strand,12);}
    break;
   }
   case 18:{ // Wormhole Weave: curved axial guide rails and offset octagonal ribs.
    auto vertex=[&](unsigned k,unsigned j){const unsigned t=id*32u+k*8u;const uint32_t a=phase_+t*128u+j*8192u;const int cx=osc(t*256u,10),cy=osc(t*128u,7),r=28+osc(t*512u+phase_,5);return point(z+int(k)*Spacing/4,lerp(base,next,int(k),4),cx+osc(a,r),cy+osc(a+16384u,r*4/5));};
    for(unsigned j=0;j<8;++j){emit(vertex(0,j),vertex(0,(j+1)%8),0,14);for(unsigned k=0;k<4;++k)emit(vertex(k,j),vertex(k+1,j),1,12);}break;
   }
   case 19:{ // Spiral Stairway: paired helical stair rails with repeated treads.
    for(unsigned strand=0;strand<2;++strand){auto vertex=[&](unsigned k,int r){const uint32_t a=phase_/2u+id*8192u+k*1024u+strand*32768u;return rp(z+int(k)*Spacing/8,lerp(base,next,int(k),8),a,r,r*3/4);};
     for(unsigned k=0;k<8;++k){emit(vertex(k,20),vertex(k,36),strand,13);emit(vertex(k,20),vertex(k+1,20),1,10);emit(vertex(k,36),vertex(k+1,36),0,15);}}
    break;
   }
   case 20:{ // Singularity Descent: nested offset funnel rings and long falling ribs.
    const int r=24+osc(id*4096u+phase_/2u,9),nr=24+osc(((id+1)&15u)*4096u+phase_/2u,9);
    ring(z,base,p, r+12,r+4,12,0,14,7);ring(z,base,0u-p,r,r*3/4,10,1,12,4);
    for(unsigned j=0;j<6;++j){const uint32_t a=p+j*65536u/6u;emit(rp(z,base,a,r+12,r+4,7),rp(z+Spacing,next,a+4096u,nr+12,nr+4,7),j&1u,14);}break;
   }
  }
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
    case 8:
     ring(z,base,p/3u,33,27,8,0,15,3);ring(z,base,p/3u+4096u,26,21,8,1,11);
     for(int sign:{-1,1}){emit(point(z,base,sign*23,-24),point(z+Spacing,next,sign*23,-24),1,14);emit(point(z,base,sign*32,0),point(z+Spacing,next,sign*32,0),0,10);}break;
    default:if(world_<21)extended(id,z,base,next,p,key);else if(world_<33)more(id,z,base,next,p);else if(world_<45)lattice(id,z,base,next,p,key);else if(world_<57)sculptures(id,z,base,next,p,key);else if(world_<69)arcade(id,z,base,next,p,key);else vectorArcade(id,z,base,next,p,key);break;
   }
  }
  if(world_>=57)arcadeHud();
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
 void camera(){eye_=route(travel_);camX_=(world_>=72&&world_<=74)||world_==80?roadCenter(travel_)+osc(travel_,2*256):osc(travel_/2u,4*256);camY_=eye_*256+osc(travel_,2*256);}
 public:
 explicit Prism(unsigned f):family_(f){}
 const SceneInfo& info()const override{return kInfo[PrismGatesIndex+family_];}
 bool supportsParallelUpdate()const override{return true;}
 bool init(Arena& a,uint32_t seed,unsigned preset)override{segments_=a.array<Segment>(Capacity);image_=a.array<uint8_t>(Pixels);glow_=a.array<uint8_t>(Glow);scratch_=a.array<uint8_t>(Glow);if(!segments_||!image_||!glow_||!scratch_)return false;world_=family_*3+preset%3;seed_=seed?seed:info().default_seed;frame_=0;travel_=9*256;phase_=seed_&65535u;twist_=128;horizon_=-1;camera();colors();project(nullptr);return !a.failed();}
 void update(const FrameContext& f)override{++frame_;travel_=(travel_+40u+unsigned(unit(f.params.x)*48.0f+0.5f))%Loop;twist_=int(unit(f.params.y)*256.0f+0.5f);phase_=(phase_+53u+unsigned(twist_/2))%(6u*65536u);horizon_=f.horizon_row>=32?clamp(f.horizon_row,32,144):-1;camera();project(f.compute);}
 void setHorizonRow(int16_t row,const Parameters&)override{horizon_=row>=32?clamp(row,32,144):-1;project(nullptr);}
 void renderSpan(int x,int y,int count,uint16_t* dst,const RenderContext& r)const override{const int gy=y/4,ny=std::min(gy+1,BH-1);const auto* a=glow_+gy*BW;const auto* b=glow_+ny*BW;
  for(int k=0;k<count;++k){const int px=x+k,gx=px/4,nx=std::min(gx+1,BW-1);const auto v=blendLight(blendLight(a[gx],a[nx],px&3),blendLight(b[gx],b[nx],px&3),y&3);const unsigned code=add(image_[y*kWidth+px],world_>=57?half(v):v);uint16_t c=plus565(sky_[y],colors_[code]);if(code>=238)c=mix565(c,r.palette[240],24);dst[k]=c;}}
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
Scene* makePrismTopology(){return new(std::nothrow)Prism(3);}
Scene* makePrismArchitecture(){return new(std::nothrow)Prism(4);}
Scene* makePrismHarmonics(){return new(std::nothrow)Prism(5);}
Scene* makePrismVoyages(){return new(std::nothrow)Prism(6);}
Scene* makePrismManifolds(){return new(std::nothrow)Prism(7);}
Scene* makePrismMonuments(){return new(std::nothrow)Prism(8);}
Scene* makePrismResonance(){return new(std::nothrow)Prism(9);}
Scene* makePrismGravity(){return new(std::nothrow)Prism(10);}
Scene* makePrismPolyhedra(){return new(std::nothrow)Prism(11);}
Scene* makePrismArcades(){return new(std::nothrow)Prism(12);}
Scene* makePrismFields(){return new(std::nothrow)Prism(13);}
Scene* makePrismInfinity(){return new(std::nothrow)Prism(14);}
Scene* makePrismCurvature(){return new(std::nothrow)Prism(15);}
Scene* makePrismMegastructures(){return new(std::nothrow)Prism(16);}
Scene* makePrismWeaves(){return new(std::nothrow)Prism(17);}
Scene* makePrismDeepflight(){return new(std::nothrow)Prism(18);}
Scene* makePrismVectorAssault(){return new(std::nothrow)Prism(19);}
Scene* makePrismTunnelWars(){return new(std::nothrow)Prism(20);}
Scene* makePrismBattlezoneHorizons(){return new(std::nothrow)Prism(21);}
Scene* makePrismArcadeFlux(){return new(std::nothrow)Prism(22);}
Scene* makePrismSpaceBattle(){return new(std::nothrow)Prism(23);}
Scene* makePrismVectorRacing(){return new(std::nothrow)Prism(24);}
Scene* makePrismVectorMazes(){return new(std::nothrow)Prism(25);}
Scene* makePrismPlanetary(){return new(std::nothrow)Prism(26);}
#if !defined(ARDUINO)
bool prismOracle(){
 for(unsigned a=0;a<256;++a)for(unsigned b=0;b<256;++b){const unsigned hi=std::min(15u,a/16+b/16),lo=std::min(15u,a%16+b%16);if(add(uint8_t(a),uint8_t(b))!=hi*16+lo)return false;}
 for(unsigned a=0;a<256;++a){if(blur(uint8_t(a),uint8_t(a),uint8_t(a))!=a)return false;for(int t=0;t<5;++t)if(blendLight(uint8_t(a),uint8_t(a),t)!=a)return false;}
 uint32_t rng=0x50524953u;for(unsigned i=0;i<100000;++i){auto coord=[&](){return int(random32(rng)%1000)-500;};Vec a{coord()*256,coord()*256,coord()*256},b{coord()*256,coord()*256,coord()*256};const bool expected=!(std::max(a.z,b.z)<Near||std::min(a.z,b.z)>Far);if(depthClip(a,b)!=expected)return false;if(expected&&(a.z<Near||a.z>Far||b.z<Near||b.z>Far))return false;
  int x=coord(),y=coord(),u=coord(),v=coord();if(screenClip(x,y,u,v)&&(outcode(x,y)||outcode(u,v)))return false;}
 return true;
}
bool inspectPrism(const Scene& s,PrismAudit& a){bool admitted=false;for(unsigned i=PrismGatesIndex;i<=PrismPlanetaryIndex;++i)admitted=admitted||&s.info()==&kInfo[i];if(!admitted)return false;static_cast<const Prism&>(s).audit(a);return true;}
#endif
}}
