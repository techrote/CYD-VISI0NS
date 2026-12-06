#include "visions/population/common.h"
#include "visions/population/voxel_projection.h"
#include "visions/population/volume_voxel.h"
#include "visions/population/vault_voxel.h"
#include <array>

namespace visions { namespace population {
namespace {
constexpr int Side=64,Mask=63,QMask=32767,Cells=4096,Pixels=kWidth*kHeight;
constexpr unsigned MaxDepth=168;
struct RGB { uint8_t r,g,b; };
struct Theme { RGB sky0,sky1,water,stone,metal,light; int horizon,focal,margin; };
constexpr Theme themes[]={
  {{4,8,18},{39,61,77},{22,68,95},{83,99,122},{110,131,155},{86,219,255},108,87,36},
  {{16,4,12},{108,49,37},{168,32,9},{91,65,63},{145,108,76},{255,190,53},108,83,34},
  {{3,14,17},{53,100,77},{31,86,77},{72,104,73},{104,141,89},{164,251,118},104,79,35},
  {{10,28,48},{151,198,186},{24,113,147},{161,149,119},{191,172,124},{251,221,133},106,74,39},
  {{5,21,47},{114,176,203},{23,111,151},{96,124,164},{140,176,198},{138,247,250},107,79,34},
  {{12,8,26},{106,79,112},{40,72,122},{100,88,110},{164,140,143},{250,190,93},108,80,35},
  {{11,14,31},{108,131,152},{38,105,133},{120,102,103},{167,131,104},{255,213,112},102,88,35},
  {{5,16,37},{118,184,220},{24,100,147},{116,156,189},{186,225,235},{116,247,255},100,90,34},
  {{28,6,16},{145,65,48},{169,35,12},{107,65,67},{176,112,78},{255,193,47},102,84,35},
  {{8,24,48},{145,196,216},{31,109,150},{126,143,167},{183,172,132},{247,222,118},106,84,38},
  {{28,13,21},{204,127,71},{78,94,124},{161,102,67},{212,158,83},{255,207,72},106,79,36},
  {{9,18,50},{117,159,213},{30,91,149},{126,126,177},{177,205,232},{135,246,255},107,82,37},
  {{7,19,29},{92,144,125},{30,87,106},{88,123,134},{138,172,157},{112,237,204},106,80,35},
  {{24,10,14},{155,71,41},{137,40,17},{121,79,70},{186,125,77},{255,190,52},103,82,34},
  {{8,8,27},{94,104,157},{40,75,132},{107,107,154},{160,143,191},{213,190,255},110,77,37},
  {{6,17,20},{96,152,101},{30,88,73},{84,119,75},{123,173,89},{189,251,126},104,80,36},
  {{5,21,38},{89,171,181},{25,107,142},{99,149,153},{167,215,205},{112,248,238},106,78,34},
  {{13,10,28},{111,89,127},{52,72,116},{111,96,137},{163,137,171},{238,201,126},108,80,36},
  {{19,11,24},{174,130,91},{77,84,112},{145,109,83},{198,158,103},{255,219,134},100,88,35},
  {{5,16,38},{121,187,223},{27,99,150},{125,164,201},{205,231,242},{133,248,255},98,90,34},
  {{35,8,17},{211,104,48},{162,38,12},{124,73,62},{192,116,68},{255,202,48},99,86,34},
  {{7,20,43},{132,188,218},{28,105,149},{112,139,171},{171,194,204},{238,224,135},105,84,37},
  {{6,14,38},{104,168,210},{22,91,148},{101,124,168},{157,184,213},{96,237,255},104,82,36},
  {{22,10,24},{178,111,69},{116,53,31},{142,100,76},{195,139,84},{255,190,67},102,84,34},
  {{12,9,30},{121,106,153},{44,76,132},{112,99,148},{178,156,205},{226,208,255},108,78,37},
  {{17,18,34},{198,194,165},{61,103,131},{177,171,147},{216,207,178},{255,244,199},106,80,35},
  {{13,12,25},{126,122,126},{52,81,104},{106,102,105},{153,142,128},{234,185,111},104,84,35},
  {{5,19,31},{91,153,168},{31,99,126},{89,123,139},{139,172,180},{91,241,229},105,82,34},
  {{18,9,20},{158,84,53},{98,50,33},{129,91,72},{183,129,79},{255,186,58},101,86,34},
  {{7,10,30},{99,112,166},{36,81,134},{107,113,159},{165,159,205},{119,231,255},106,80,36},
  {{16,9,19},{139,95,79},{73,63,72},{123,103,94},{180,154,133},{246,219,173},105,82,35},
  {{4,19,35},{98,173,181},{27,107,140},{104,151,157},{170,211,205},{132,249,236},104,79,34},
  {{26,7,17},{184,83,49},{130,43,24},{137,84,70},{193,121,77},{255,202,71},100,88,34},
  {{8,12,25},{104,126,154},{48,71,103},{104,111,124},{173,128,75},{255,183,48},103,84,35},
  {{4,18,31},{82,145,158},{27,89,113},{90,119,125},{145,177,174},{100,247,233},104,82,34},
  {{12,8,29},{91,88,141},{43,70,120},{104,99,139},{170,145,191},{220,190,255},106,80,36},
  {{9,17,35},{113,167,193},{32,96,136},{121,131,157},{184,172,134},{255,221,109},106,82,35},
  {{18,10,29},{128,99,139},{64,72,116},{120,104,138},{194,151,187},{255,186,224},105,80,36},
  {{5,20,34},{92,161,181},{26,101,139},{91,141,159},{158,205,202},{115,247,237},105,80,34},
  {{9,24,22},{105,167,108},{37,91,74},{89,130,80},{135,183,96},{196,252,126},103,82,35},
  {{17,8,23},{141,88,69},{93,54,42},{125,92,78},{189,133,85},{255,187,61},102,84,34},
  {{9,11,31},{103,112,168},{43,77,129},{109,108,154},{165,145,204},{232,197,255},105,80,36},
  {{12,15,29},{112,145,155},{42,94,110},{111,121,127},{169,170,154},{109,242,225},103,84,35},
  {{22,9,19},{161,83,53},{105,48,31},{137,88,70},{198,125,72},{255,190,48},100,88,34},
  {{7,16,33},{99,150,195},{31,92,142},{106,130,168},{170,195,218},{129,244,255},102,86,35},
  {{13,8,24},{111,106,145},{48,74,112},{119,102,92},{189,133,72},{255,190,55},104,82,34},
  {{5,19,33},{92,158,178},{27,96,136},{92,132,145},{151,181,178},{96,244,232},104,80,34},
  {{9,10,31},{102,119,170},{42,79,133},{110,113,157},{176,157,205},{221,198,255},105,82,35},
  {{10,18,34},{132,174,196},{38,101,139},{129,139,159},{191,176,134},{255,219,103},104,82,35},
  {{22,10,24},{160,101,72},{105,55,37},{139,100,82},{196,139,83},{255,193,61},103,84,34},
  {{7,12,30},{100,114,165},{40,78,129},{109,108,151},{170,149,201},{230,203,255},105,80,36},
  {{5,20,27},{94,156,126},{31,92,75},{89,128,82},{140,181,98},{190,250,121},103,82,35},
  {{5,18,34},{91,157,180},{27,96,139},{94,138,158},{157,204,199},{110,246,234},104,80,34},
  {{16,9,22},{146,91,69},{91,52,39},{126,91,76},{188,132,80},{255,188,57},103,84,34},
  {{8,13,31},{110,126,168},{45,82,129},{112,119,157},{177,162,205},{230,205,255},100,86,35},
  {{15,13,27},{142,119,102},{61,81,105},{126,104,90},{188,151,104},{255,215,132},99,88,34},
  {{30,7,16},{190,89,47},{137,39,17},{139,80,63},{199,118,69},{255,201,45},99,88,34}
};
constexpr std::array<uint16_t,MaxDepth+1> reciprocals(){std::array<uint16_t,MaxDepth+1> a{};for(unsigned z=2;z<=MaxDepth;++z)a[z]=uint16_t(65536u/z);return a;}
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
// A column holds 32 independent 8-unit-high occupancy voxels and eight
// 2-bit material bands. Overhangs are finite solids, not ceiling half-spaces.
struct Builder {
  uint32_t bits=0;uint16_t materials=0;
  void add(int lo,int hi,unsigned m){
    const unsigned a=unsigned(clamp(lo,0,256)/8),b=unsigned((clamp(hi,0,256)+7)/8);
    if(a>=b)return;
    bits|=volumeBand(a,b);
    for(unsigned j=a/4;j<=(b-1)/4;++j){const unsigned shift=j*2;materials=uint16_t((materials&~(3u<<shift))|((m&3u)<<shift));}
  }
  void carve(int lo,int hi){const unsigned a=unsigned(clamp(lo,0,256)/8),b=unsigned((clamp(hi,0,256)+7)/8);if(a<b)bits&=~volumeBand(a,b);}
};
// Front-to-back projected spans claim each output pixel exactly once.
// Holes can survive between disjoint solids, unlike a single skyline.
struct Coverage {
  uint32_t free[8]={UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX,65535u};
  int remaining=kHeight,upper=0,lower=kHeight;
  void fill(int top,int bottom,uint8_t code,uint8_t* image,int column,uint8_t edgeCode=0){
    const int edge=top;
    top=std::max(top,upper);bottom=std::min(bottom,lower);if(top>=bottom)return;
    for(int w=top/32;w<=(bottom-1)/32;++w){
      uint32_t bits=free[w]&volumeBand(unsigned(std::max(0,top-w*32)),unsigned(std::min(32,bottom-w*32)));
      if(!bits)continue;
      free[w]&=~bits;
      while(bits){const unsigned bit=volumeFirstBit(bits);bits&=bits-1;const int y=w*32+int(bit);image[y*kWidth+column]=edgeCode&&y==edge?edgeCode:code;--remaining;}
    }
    if(top==upper){while(upper<lower&&!(free[upper/32]&(uint32_t(1)<<(upper&31))))++upper;}
    if(bottom==lower){while(lower>upper&&!(free[(lower-1)/32]&(uint32_t(1)<<((lower-1)&31))))--lower;}
  }
};
struct DynamicPrep {
  std::array<int16_t,Side> center{}; std::array<uint8_t,Side> datum{};
  std::array<uint32_t,64> key{}; std::array<int16_t,64> keyWave{};
  int16_t global0=0,global1=0;
};
class Vault final:public Scene {
  const unsigned family_;unsigned world_=0;uint32_t seed_=0,frame_=0;
  int x_=0,y_=0,eye_=0,yaw_=0,horizon_=-1;
  uint32_t* occupancy_=nullptr;uint16_t* materials_=nullptr;uint8_t* image_=nullptr;
  const DynamicPrep* dynamic_prep_=nullptr;
  uint16_t colors_[256]{};uint16_t sky_[kHeight]{};
  const Theme& theme()const{return themes[world_];}
  int horizon()const{return horizon_<0?theme().horizon:horizon_;}
  int center(int q8)const{const uint32_t p=uint32_t(q8)*2u+((seed_&255u)<<8);return 64*256+sine(p)*3*256/32768+sine(p*2u+12000u)*2*256/32768;}
  int datum(unsigned x)const{
    x&=127u;
    const int fall=world_==6?56:world_==7?48:world_==8?64:
      world_==18?72:world_==19?56:world_==20?80:
      world_==23?60:world_==28?68:world_==32?76:
      world_==42?64:world_==43?72:world_==44?88:
      world_==54?56:world_==55?64:world_==56?72:0;
    if(fall)return x<=96?104-int(x*unsigned(fall)/96u):104-fall+int((x-96u)*unsigned(fall)/32u);
    return world_==1?32:world_==3?24:world_==12?34:world_==16?36:40;
  }
  int desiredEye(int q8,float y)const{const unsigned x=unsigned(q8)&QMask;return lerp(datum(x>>8),datum((x>>8)+1),int(x&255u))+theme().margin+int(unit(y)*24.0f+0.5f);}
  unsigned depthLimit()const{return world_>=45?144u:MaxDepth;}
  void prepareDynamic(DynamicPrep& prep)const{
    for(unsigned gx=0;gx<Side;++gx){const unsigned wx=gx*2u+1u;prep.center[gx]=int16_t(center(int(wx*256u))/256);prep.datum[gx]=uint8_t(datum(wx));}
    if(world_<45)for(unsigned by=0;by<8;++by)for(unsigned bx=0;bx<8;++bx){
      const unsigned i=by*8+bx;const uint32_t key=mix(seed_^(bx*0x9e3779b9u)^(by*0x85ebca6bu));prep.key[i]=key;
      const uint32_t phase=world_==35?frame_*448u+(key&16383u):world_==40?frame_*352u+(key&32767u):frame_*512u+(key&8191u);
      prep.keyWave[i]=int16_t(sine(phase));
    }
    if(world_==34)prep.global0=int16_t(dynamicOsc(frame_*640u,7));
    else if(world_==37)prep.global0=int16_t(dynamicOsc(frame_*448u,7));
    else if(world_==41)prep.global0=int16_t(dynamicOsc(frame_*512u,5));
    else if(world_==43){prep.global0=int16_t(dynamicOsc(frame_*416u,27));prep.global1=int16_t(dynamicOsc(frame_*416u+32768u,27));}
    else if(world_==44)prep.global0=int16_t(dynamicOsc(frame_*384u,17));
    else if(world_==45||world_==47||world_==52||world_==55){prep.global0=int16_t(dynamicOsc(frame_*384u,18));prep.global1=int16_t(dynamicOsc(frame_*384u+32768u,18));}
    else if(world_==46||world_==50||world_==53||world_==56)prep.global0=int16_t(dynamicOsc(frame_*512u,7));
    else if(world_==48)prep.global0=int16_t(dynamicOsc(frame_*448u,8));
    else if(world_==49)prep.global0=int16_t(dynamicOsc(frame_*384u,12));
    else if(world_==51)prep.global0=int16_t(dynamicOsc(frame_*352u,12));
    else if(world_==54)prep.global0=int16_t(dynamicOsc(frame_*448u,10));
  }
#include "vault_advanced.inc"
  static unsigned column(int x,int y){return ((unsigned(y)>>9)&Mask)*Side+((unsigned(x)>>9)&Mask);}
  void build(){
    for(unsigned y=0;y<Side;++y)for(unsigned x=0;x<Side;++x){
      const unsigned wx=x*2+1,wy=y*2+1,i=y*Side+x;
      const int base=datum(wx),d=int(wy)-center(int(wx*256))/256,dist=std::abs(d);
      const int a=noise(seed_,wx,wy,32),b=noise(seed_^0x51ed270bu,wx,wy,8),c=noise(seed_^0x9e3779b9u,wx,wy,4);
      const uint32_t key=mix(seed_^(wx/16)*0x9e3779b9u^(wy/16)*0x85ebca6bu);
      const int lx=int(wx&15u)-8,ly=int(wy&15u)-8,q=std::max(std::abs(lx),std::abs(ly));
      const int rib=std::abs(int(wx&31u)-16);
      const bool wet=world_==1||world_==3||world_==4||world_==7||world_==8||
        world_==9||world_==16||world_==19||world_==21||world_==27||world_==31||world_==39;
      int h=base+(dist>8?std::max(0,a-115)/9+b/64:0);
      if(world_==0||world_==2||(world_>=6&&world_<=8)||(world_>=18&&world_<=20)||
         world_==23||world_==28||world_==32)
        h=base+std::min(7,std::max(0,dist-9)/4)*(world_==7||world_==19?9:10)+b/48;
      // Keep the complete camera-altitude envelope in open space. The base
      // ground remains intact even where finite decks span above the route.
      if(dist<=7)h=base;
      Builder v;v.add(0,h,wet&&h<=base+4?0u:1u);
      switch(world_){
        case 0: { // Basalt Catacombs: broad chambers, side niches and solid arches.
          const int vault=base+88+std::max(0,24-dist)*2;
          if(dist<=32&&!(c>221&&dist<10)){
            const int underside=vault+(rib>5?b/24:0);
            v.add(underside,base+164+a/18,1);
          }
          if(rib<=3&&dist<=28){
            const int spring=base+28+std::max(0,28-dist)*3;
            v.add(spring,vault+16,2);
          }
          if(dist>=13&&dist<23&&q<=2){v.add(h,base+56,2);v.add(base+56,base+70,3);}
          break;
        }
        case 1: { // Ember Foundry: furnace stacks, raised platforms, luminous molten channels.
          const int hx=std::abs(int(wx&31u)-16),hy=std::abs(dist-25);
          if(hx<=7&&hy<=8){
            const int t=std::max(hx,hy);
            v.add(h,base+65+int((key>>6)&15u)+(7-t)*4,2);
            if(t>=4&&t<=6)v.add(base+32,base+52,3);
            if(t<=2){v.add(base+82,base+137,1);v.add(base+137,base+149,3);}
          }
          if(rib<=4&&dist<=30){v.add(base+100,base+113,2);
            if(dist>=20&&dist<=24)v.add(h,base+100,2);
            if(dist<=14&&(wx&7u)<=3)v.add(base+92,base+100,3);}
          if(dist>8&&dist<13&&(wx&15u)<=3)v.add(h,base+28,3);
          break;
        }
        case 2: { // Viridian Rootvault: branching organic pillars and porous crowns.
          const int radius=5+int((key>>5)&3u),r2=lx*lx+ly*ly;
          if(dist>9&&r2<=radius*radius){
            const int top=base+86+int((key>>10)&15u),thick=(radius*radius-r2)/4;
            if(r2<=5)v.add(h,top,1);
            v.add(top-9-thick,top+9+thick/2,2);
            if(r2>8&&r2<radius*radius/2&&c>140)v.add(top-16-thick,top-9-thick,3);
          }
          if(rib<=4&&dist<=22){const int arch=base+45+std::max(0,23-dist)*3;
            v.add(arch,arch+15,2);if(dist>=18)v.add(h,arch,1);}
          if(dist>8&&q<=2&&c>184)v.add(h,h+18,3);
          break;
        }
        case 3: { // Sunken Ziggurats: open flooded plazas, stepped temple terraces.
          const int tx=std::abs(int(wx&31u)-16),ty=std::abs(dist-28);
          const int t=std::max(tx,ty);
          if(t<=12){
            const int tier=(12-t)/3;
            v.add(h,base+18+tier*17,1);
            if(t<=3)v.add(base+80,base+104,2);
            if(t<=1)v.add(base+104,base+120,3);
          }
          if(rib<=3&&dist<=18){v.add(base+96,base+108,2);
            if(dist>=15)v.add(h,base+96,1);}
          if(dist>9&&dist<=14&&q<3){v.add(h,base+32,2);v.add(base+32,base+48,3);}
          break;
        }
        case 4: { // Sapphire Aqueduct: connected elevated channels with pier openings.
          if(dist>=17&&dist<=23){v.add(base+92,base+108,2);
            if(rib<=3)v.add(h,base+92,1);
            if(dist==19||dist==21)v.add(base+108,base+116,3);}
          if(rib<=3&&dist<=23){
            const int arch=base+32+std::max(0,24-dist)*3;
            v.add(arch,base+111,2);
            if(dist>=20)v.add(h,base+92,1);
          }
          if(dist>=28&&dist<=33&&q<3){v.add(h,base+86,1);v.add(base+86,base+101,3);}
          break;
        }
        case 5: { // Obsidian Arcade: ornamented solid gates, window bays and spires.
          if(rib<=3&&dist<=29){
            const int vault=base+38+std::max(0,30-dist)*3;
            v.add(vault,vault+18,2);
            if(dist>=25)v.add(h,vault,1);
            if(rib<=1&&dist<=12)v.add(vault+18,vault+27,3);
          }
          if(dist>13&&q<=5){const int top=base+24+(6-q)*10;
            v.add(h,top,1);
            if(q<=2)v.add(top,top+24+int(key&15u),2);
            if(q<=1)v.add(top+24,top+42,3);
          }
          if(dist>=16&&dist<=20&&(wx&15u)>=5&&(wx&15u)<=9)v.add(base+91,base+107,2);
          break;
        }
        case 6: { // Faultline Descent: terraced mineral canyon and broken overpasses.
          if(dist>=12&&dist<=26&&rib<=3){
            const int deck=base+82+std::max(0,24-dist);
            v.add(deck,deck+15,2);
            if(dist>=22)v.add(h,deck,1);
          }
          if(rib<=2&&dist<16)v.add(base+98,base+111,2);
          if(dist>10&&b>165&&q<=3){v.add(h,h+26,1);if(c>165)v.add(h+26,h+40,3);}
          break;
        }
        case 7: { // Glacier Maw: interlocking ice ridges, finite ice bridges and crystals.
          const int thickness=13+b/22;
          if(dist<28&&rib<=4){
            const int underside=base+53+std::max(0,26-dist)*2;
            v.add(underside,underside+thickness,2);
            if(dist>=24)v.add(h,underside,1);
          }
          if(dist>=10&&q<4&&c>130){
            const int peak=base+26+(4-q)*13+int(key&7u);
            v.add(h,peak,2);if(q<=1)v.add(peak,peak+14,3);
          }
          if(dist>=12&&dist<=19&&rib>=9)v.add(base+94,base+106,2);
          break;
        }
        case 8: { // Furnace Deep: descent under solid lava-rock lintels and gantries.
          if(rib<=4&&dist<=29){
            const int vault=base+58+std::max(0,29-dist)*2;
            v.add(vault,vault+20,2);
            if(dist>=23)v.add(h,vault,1);
            if(dist<=12&&rib<=1)v.add(vault+20,vault+29,3);
          }
          if(dist>=16&&dist<23&&q<=3){v.add(h,base+64,1);v.add(base+64,base+80,3);}
          if(dist>=12&&dist<=16&&(wx&15u)>=3&&(wx&15u)<=9)v.add(base+91,base+105,2);
          break;
        }
        case 9: { // Sky Bastion: massive towers, suspended decks and open gate spans.
          const int bx=std::abs(int(wx&31u)-16),by=std::abs(dist-26);
          if(bx<=7&&by<=8){
            const int tier=std::max(bx,by);
            v.add(h,base+52+(7-tier)*7,1);
            if(tier<=4)v.add(base+64,base+103+(4-tier)*8,2);
            if(tier<=1)v.add(base+103,base+126,3);
          }
          if(rib<=3&&dist<=27){v.add(base+96,base+110,2);
            if(dist>=22)v.add(h,base+96,1);}
          if(dist>=14&&dist<=18&&(wx&15u)>=5&&(wx&15u)<=10)v.add(base+116,base+126,3);
          break;
        }
        case 10: { // Copper Citadel: terraced keep, corner towers and hot crown.
          const int tx=std::abs(int(wx&31u)-16),ty=std::abs(dist-27);
          const int tier=std::max(tx,ty);
          if(tier<=13){
            const int step=(13-tier)/3;
            v.add(h,base+20+step*14,1);
            if(tier<=7)v.add(base+48,base+91+step*6,2);
            if(tier<=3)v.add(base+91,base+118,1);
            if(tier<=1)v.add(base+118,base+137,3);
          }
          if((tx<=2||ty<=2)&&tier<=13)v.add(base+46,base+68,2);
          if(dist>=14&&dist<=18&&q<=2)v.add(h,base+38,3);
          break;
        }
        case 11: { // Crystal Keep: luminous crystalline buttresses and high bridgework.
          if(dist>10&&q<=4){
            const int peak=base+34+(5-q)*16+int((key>>8)&15u);
            v.add(h,peak,2);
            if(q<=2)v.add(peak,peak+18,3);
          }
          if(rib<=4&&dist<=29){
            const int deck=base+92+std::max(0,23-dist);
            v.add(deck,deck+14,2);
            if(dist>=24)v.add(h,deck,1);
            if(rib<=1&&dist<=13)v.add(deck+14,deck+27,3);
          }
          if(dist>=18&&dist<=22&&(wx&15u)<=3)v.add(base+111,base+122,3);
          break;
        }
        case 12: { // Reactor Spine: paired towers around an open luminous core.
          for(int side : {-1,1}){
            const int cx=side*23,dx=std::abs(d-cx);
            if(dx<=6&&rib<=7){
              const int t=std::max(dx,rib);
              v.add(h,base+58+(7-t)*5,1);
              if(t<=3)v.add(base+58,base+122+int((key>>6)&15u),2);
              if(t<=1)v.add(base+122,base+142,3);
            }
          }
          if(dist<=10&&rib<=2){v.add(base+82,base+101,3);}
          if(dist>=16&&dist<=20&&rib<=3)v.add(base+104,base+117,2);
          break;
        }
        case 13: { // Foundry Array: pylons, crossbeams, elevated work platforms.
          const int cellx=int(wx&15u)-8,celly=int(wy&15u)-8;
          const int pillar=std::max(std::abs(cellx),std::abs(celly));
          if(dist>9&&pillar<=2){
            const int top=base+72+int((key>>8)&31u);
            v.add(h,top,1);v.add(top,top+20,2);if((key&3u)==0)v.add(top+20,top+34,3);
          }
          if((wx&15u)>=5&&(wx&15u)<=10&&dist>=13&&dist<=31)v.add(base+89,base+103,2);
          if(rib<=2&&dist<=31){v.add(base+118,base+132,2);if(dist>=27)v.add(h,base+118,1);}
          if(dist>=10&&dist<=14&&(wx&7u)<=2)v.add(h,base+26,3);
          break;
        }
        case 14: { // Gearvault: radial block rings, hubs and axle bridges.
          const int gx=int(wx&31u)-16,gy=d;
          const int r2=gx*gx+gy*gy;
          if(r2>=85&&r2<=200){
            v.add(h,base+55+int((key>>9)&15u),2);
            if(((std::abs(gx)+std::abs(gy))&3)==0)v.add(base+55,base+73,3);
          }
          if(r2<36){v.add(h,base+73,1);v.add(base+73,base+105,2);v.add(base+105,base+117,3);}
          if(rib<=2&&dist<=30){v.add(base+112,base+125,2);if(dist>=26)v.add(h,base+112,1);}
          break;
        }
        case 15: { // Mycelial Palace: branching stems and layered luminous caps.
          const int radius=5+int((key>>4)&3u),r2=lx*lx+ly*ly;
          if(dist>8&&r2<=radius*radius){
            const int stem=base+66+int((key>>10)&15u),cap=(radius*radius-r2)/3;
            if(r2<=5)v.add(h,stem,1);
            v.add(stem-7-cap,stem+8+cap/2,2);
            if(r2<=radius*radius/2)v.add(stem+8,stem+20+cap/2,3);
          }
          if(rib<=3&&dist<=24){
            const int arch=base+50+std::max(0,23-dist)*2;
            v.add(arch,arch+14,2);if(dist>=20)v.add(h,arch,1);
          }
          break;
        }
        case 16: { // Coral Monoliths: porous stacked reef towers and shelves.
          const int radius=6+int((key>>5)&3u),r2=lx*lx+ly*ly;
          if(dist>8&&r2<radius*radius){
            const int top=base+54+int((key>>10)&31u),thick=(radius*radius-r2)/5;
            v.add(h,top,1);
            if(r2>8)v.carve(base+20,base+35);
            v.add(top-7-thick,top+9,2);
            if(c>170)v.add(top+9,top+19,3);
          }
          if(dist>=13&&dist<=19&&rib<=2)v.add(base+94,base+107,2);
          break;
        }
        case 17: { // Root Cathedral: buttress roots, overhead arches and glowing nodes.
          for(int side : {-1,1}){
            const int dd=std::abs(d-side*22);
            if(dd<=5&&rib<=5){
              const int top=base+78+std::max(0,5-dd)*6;
              v.add(h,top,1);v.add(top,top+18,2);
              if(dd<=1)v.add(top+18,top+31,3);
            }
          }
          if(rib<=4&&dist<=25){
            const int crown=base+68+std::max(0,24-dist)*2;
            v.add(crown,crown+17,2);if(dist>=21)v.add(h,crown,1);
          }
          if(dist>9&&q<=2&&c>150)v.add(h,h+24,3);
          break;
        }
        case 18: { // Sepulchre Steps: descending tomb terraces and lintel galleries.
          const int tier=std::min(7,std::max(0,dist-8+(a-128)/40)/4);
          v.add(h,base+10+tier*9,1);
          if(dist>=12&&dist<=27&&rib<=3){
            const int lintel=base+73+std::max(0,24-dist);
            v.add(lintel,lintel+15,2);if(dist>=23)v.add(h,lintel,1);
          }
          if(dist>=16&&dist<=21&&q<=3){v.add(h,base+49,2);if(q<=1)v.add(base+49,base+63,3);}
          break;
        }
        case 19: { // Icefall Ramparts: descending ice fortress and crystalline bridges.
          if(dist>=10&&dist<=25&&rib<=4){
            const int deck=base+61+std::max(0,24-dist)*2;
            v.add(deck,deck+16,2);if(dist>=22)v.add(h,deck,1);
          }
          if(dist>9&&q<=4&&c>115){
            const int peak=base+28+(5-q)*12+int(key&7u);
            v.add(h,peak,2);if(q<=1)v.add(peak,peak+15,3);
          }
          if(rib<=2&&dist<=16)v.add(base+96,base+109,2);
          break;
        }
        case 21: { // Tower Sea: dense exterior towers with high skybridges.
          const int cellx=int(wx&31u)-16,celly=int(wy&31u)-16;
          const int bx=std::abs(cellx),by=std::abs(celly),block=std::max(bx,by);
          if(dist>9&&block<=6){
            const int top=base+54+int((key>>7)&63u);
            v.add(h,top,1);v.add(top,top+14,2);
            if(block<=2&&((key>>4)&3u)==0)v.add(top+14,top+29,3);
          }
          if(rib<=2&&dist>=13&&dist<=29)v.add(base+104,base+116,2);
          if((wx&31u)>=7&&(wx&31u)<=10&&dist>=16&&dist<=24)v.add(base+86,base+99,2);
          break;
        }
        case 22: { // Skyrail Citadel: elevated twin rails, stations and tower pylons.
          for(int side : {-1,1}){
            const int dd=std::abs(d-side*21);
            if(dd<=3){v.add(base+92,base+105,2);if(rib<=2)v.add(h,base+92,1);}
            if(dd<=7&&rib<=4&&(wx&31u)<=7){const int top=base+62+int((key>>8)&31u);v.add(h,top,1);v.add(top,top+22,2);if(dd<=2)v.add(top+22,top+34,3);}
          }
          if(rib<=2&&dist<=27)v.add(base+116,base+128,2);
          if(dist>=11&&dist<=14&&(wx&15u)>=5&&(wx&15u)<=10)v.add(base+77,base+90,3);
          break;
        }
        case 23: { // Neon Quarry: descending terraced excavation and luminous seams.
          const int terrace=std::min(6,std::max(0,dist-8)/4);
          if(dist>8)v.add(h,base+9+terrace*9,1);
          if(rib<=3&&dist>=12&&dist<=30){const int deck=base+67+std::max(0,24-dist);v.add(deck,deck+13,2);if(dist>=25)v.add(h,deck,1);}
          if(dist>=15&&dist<=22&&q<=3){v.add(h,base+44,2);if(q<=1)v.add(base+44,base+61,3);}
          if((wx&15u)<=2&&dist>=10&&dist<=28)v.add(base+30,base+38,3);
          break;
        }
        case 24: { // Geode Basilica: faceted crystalline caverns and central nave.
          const int radius=6+int((key>>5)&3u),r2=lx*lx+ly*ly;
          if(dist>8&&r2<radius*radius){
            const int mid=base+58+int((key>>9)&31u),thick=(radius*radius-r2)/4;
            v.add(h,mid-8-thick,1);v.add(mid-8-thick,mid+10+thick,2);
            if(r2<=radius*radius/3)v.add(mid+10,mid+24+thick/2,3);
          }
          if(rib<=4&&dist<=26){const int crown=base+80+std::max(0,24-dist)*2;v.add(crown,crown+16,2);if(dist>=22)v.add(h,crown,1);}
          if(dist>=13&&dist<=18&&q<=2)v.add(base+104,base+118,3);
          break;
        }
        case 25: { // Salt Labyrinth: pale block walls, arches and luminous salt windows.
          const int lane=(int(wx/8u)+int(wy/8u))&1;
          if(dist>8&&((wx&15u)<=3||(wy&15u)<=3)){
            const int top=base+54+lane*18+int((key>>10)&15u);v.add(h,top,1);
            if((wx&15u)<=1||(wy&15u)<=1)v.add(top,top+16,2);
            if(((wx+wy)&15u)==0)v.add(top+16,top+26,3);
          }
          if(rib<=3&&dist<=23){const int arch=base+49+std::max(0,22-dist)*3;v.add(arch,arch+14,2);if(dist>=20)v.add(h,arch,1);}
          break;
        }
        case 26: { // Basalt Needles: clustered polygonal columns and overhead shelves.
          const int radius=3+int((key>>5)&3u),r2=lx*lx+ly*ly;
          if(dist>9&&r2<=radius*radius){const int top=base+46+int((key>>8)&63u);v.add(h,top,1);if(r2<=2)v.add(top,top+21,2);if((key&7u)==0)v.add(top+21,top+31,3);}
          if(rib<=2&&dist>=13&&dist<=27)v.add(base+94,base+108,2);
          if(dist>=18&&dist<=23&&(wx&15u)>=4&&(wx&15u)<=11)v.add(base+119,base+130,2);
          break;
        }
        case 27: { // Pipeline Expanse: blocky elevated pipes, supports and service towers.
          for(int side : {-1,1}){
            const int dd=std::abs(d-side*19);
            if(dd<=2)v.add(base+79,base+94,2);
            if(dd<=5&&rib<=2)v.add(h,base+79,1);
            if(dd<=8&&(wx&31u)<=5){const int top=base+52+int((key>>8)&31u);v.add(h,top,1);v.add(top,top+17,2);}
          }
          if(rib<=2&&dist<=30){v.add(base+108,base+120,2);if(dist>=27)v.add(h,base+108,1);}
          if(dist>=10&&dist<=14&&(wx&7u)<=2)v.add(base+34,base+45,3);
          break;
        }
        case 28: { // Conveyor Gorge: descending industrial terraces and overhead belts.
          const int terrace=std::min(6,std::max(0,dist-9)/4);v.add(h,base+8+terrace*8,1);
          for(int side : {-1,1}){const int dd=std::abs(d-side*21);if(dd<=4){v.add(base+63,base+76,2);if(rib<=2)v.add(h,base+63,1);}}
          if(rib<=3&&dist<=28){v.add(base+101,base+114,2);if(dist>=24)v.add(h,base+101,1);}
          if(dist>=14&&dist<=19&&(wx&15u)<=3)v.add(base+46,base+57,3);
          break;
        }
        case 29: { // Turbine Cathedral: massive machinery pylons and luminous axle halls.
          const int gx=int(wx&31u)-16,gy=d,r2=gx*gx+gy*gy;
          if(r2<49){v.add(h,base+67,1);v.add(base+67,base+112,2);v.add(base+112,base+126,3);}
          if(r2>=90&&r2<=220&&((std::abs(gx)+std::abs(gy))&3)<=1)v.add(base+55,base+82,2);
          if(rib<=3&&dist<=29){v.add(base+119,base+132,2);if(dist>=25)v.add(h,base+119,1);}
          if(dist>=16&&dist<=20&&q<=2)v.add(base+38,base+52,3);
          break;
        }
        case 30: { // Bone Palace: ribbed towers, arches and pale skeletal bridges.
          for(int side : {-1,1}){
            const int dd=std::abs(d-side*22);
            if(dd<=4&&rib<=5){const int top=base+72+std::max(0,4-dd)*8;v.add(h,top,1);v.add(top,top+18,2);if(dd<=1)v.add(top+18,top+30,3);}
          }
          if(rib<=4&&dist<=27){const int arch=base+60+std::max(0,25-dist)*2;v.add(arch,arch+15,2);if(dist>=23)v.add(h,arch,1);}
          if(dist>=12&&dist<=17&&q<=3)v.add(base+101,base+114,2);
          break;
        }
        case 31: { // Glass Forest: slender crystal trunks and elevated translucent-looking crowns.
          const int radius=4+int((key>>6)&3u),r2=lx*lx+ly*ly;
          if(dist>8&&r2<=radius*radius){const int top=base+72+int((key>>9)&31u);if(r2<=3)v.add(h,top,1);v.add(top-7,top+12+(radius*radius-r2)/4,2);if(r2<=radius*radius/2)v.add(top+12,top+25,3);}
          if(rib<=2&&dist>=14&&dist<=25)v.add(base+96,base+108,2);
          if(dist>=18&&dist<=22&&(wx&15u)<=2)v.add(base+118,base+128,3);
          break;
        }
        case 32: { // Meteor Vault: descending crater, suspended impact blocks and hot core bridges.
          const int wall=std::min(7,std::max(0,dist-8)/4);if(dist>8)v.add(h,base+10+wall*9,1);
          const int radius=5+int((key>>5)&3u),r2=lx*lx+ly*ly;
          if(dist>12&&r2<radius*radius&&c>110){const int mid=base+88+int((key>>9)&31u),thick=(radius*radius-r2)/4;v.add(mid-9-thick,mid+10+thick,2);if(r2<=3)v.add(mid+10,mid+22,3);}
          if(rib<=3&&dist<=28){v.add(base+106,base+119,2);if(dist>=25)v.add(h,base+106,1);}
          if(dist>=14&&dist<=20&&q<=2)v.add(base+48,base+63,3);
          break;
        }
#include "vault_advanced_cases.inc"
#include "vault_performance_cases.inc"
        default: { // Magma Basilica: descending volcanic nave and luminous lava buttresses.
          if(rib<=4&&dist<=29){
            const int vault=base+61+std::max(0,28-dist)*2;
            v.add(vault,vault+21,2);if(dist>=24)v.add(h,vault,1);
            if(rib<=1&&dist<=13)v.add(vault+21,vault+31,3);
          }
          if(dist>=14&&dist<=21&&q<=3){v.add(h,base+58,1);v.add(base+58,base+75,3);}
          if(dist>=10&&dist<=14&&(wx&15u)>=4&&(wx&15u)<=9)v.add(base+95,base+109,2);
          break;
        }
      }
      if(dist<=7)v.carve(base+theme().margin-16,base+theme().margin+24+16);
      occupancy_[i]=v.bits;materials_[i]=v.materials;
    }
  }
  void buildColors(){
    const auto& t=theme();const RGB base[]={t.water,t.stone,t.metal,t.light};
    for(unsigned floating=0;floating<2;++floating)for(unsigned m=0;m<4;++m)for(int s=0;s<31;++s){
      const RGB dark=blend(base[m],RGB{5,8,17},110),mist=blend(t.sky1,dark,85);
      RGB c=s<8?blend(mist,dark,s*32):s<20?blend(dark,base[m],(s-8)*23):blend(base[m],RGB{255,245,224},(s-20)*14);
      if(floating)c=blend(c,base[m],20);
      colors_[floating*128+1+m*31+unsigned(s)]=pack(c);
    }
  }
  void buildSky(){for(int y=0;y<kHeight;++y)sky_[y]=pack(blend(theme().sky0,theme().sky1,clamp(y*255/std::max(1,horizon()),0,255)));}
  void columns(unsigned begin,unsigned work_end,bool parallel){
    const int dx=sine(uint32_t(yaw_)+16384u),dy=sine(uint32_t(yaw_)),hor=horizon(),focal=theme().focal;
    const DynamicPrep* prep=dynamic_prep_;
    for(unsigned work=begin;work<work_end;++work){
      const int x=int(voxelColumn(work,parallel,true)),rx=(dx-dy*(x-kWidth/2)/190)/128,ry=(dy+dx*(x-kWidth/2)/190)/128;
      uint32_t sx=uint32_t(x_+rx*2),sy=uint32_t(y_+ry*2);Coverage visible;
      for(unsigned z=2,limit=depthLimit();z<=limit&&visible.remaining;++z){
        const unsigned wx=(sx>>9)&Mask,wy=(sy>>9)&Mask,i=wy*Side+wx;sx+=uint32_t(rx);sy+=uint32_t(ry);
        uint32_t bits=occupancy_[i];uint16_t mats=materials_[i];
        if(world_>=33)dynamicColumn(wx,wy,bits,mats,frame_,prep);
        while(bits){
          const unsigned lo=volumeFirstBit(bits),hi=volumeRunEnd(bits,lo);bits&=~volumeBand(lo,hi);
          // Group contiguous material bands inside the finite occupied run.
          // The occupancy shape and front-to-back ordering remain unchanged.
          unsigned start=lo;
          while(start<hi){
            const unsigned m=(mats>>((start/4u)*2u))&3u;
            unsigned end=std::min(hi,(start/4u+1u)*4u);
            while(end<hi&&((mats>>((end/4u)*2u))&3u)==m)end=std::min(hi,end+4u);
            const unsigned low=start;start=end;
            const int nTop=(eye_-int(end)*8)*focal,nBottom=(eye_-int(low)*8)*focal;
            if(!voxelVisible(nTop,int(z),visible.lower-hor)||!voxelVisible(-nBottom,int(z),hor-visible.upper))continue;
            const int top=hor+voxelDivideByDepth(nTop,z,reciprocal[z]),bottom=hor+voxelDivideByDepth(nBottom,z,reciprocal[z]);
            if(top>=bottom)continue;
            const uint32_t face=uint32_t(1)<<(end-1u);
            const int nx=(occupancy_[wy*Side+((wx+1u)&Mask)]&face)?0:1;
            const int ny=(occupancy_[((wy+1u)&Mask)*Side+wx]&face)?0:1;
            // Local occupancy-derived exposure, contact shading and stylised
            // emissive neighbour contribution; no secondary ray or extra map.
            const unsigned west=wy*Side+((wx-1u)&Mask),north=((wy-1u)&Mask)*Side+wx;
            const unsigned east=wy*Side+((wx+1u)&Mask),south=((wy+1u)&Mask)*Side+wx;
            const int enclosed=int(!nx)+int(!ny)+int(bool(occupancy_[west]&face))+int(bool(occupancy_[north]&face));
            int shade=20+nx*4-ny*2-enclosed+int((wx*3u+wy*7u+end)&3u);
            if(m==0)shade+=sine(wx*3100u+wy*1900u+frame_*31u)/4096;
            if(m==3)shade=25+sine(wx*3100u+wy*1900u+frame_*53u)/8192;
            else if(z<72){
              const unsigned shift=((end-1u)/4u)*2u;
              auto emits=[&](unsigned cell){return (occupancy_[cell]&face)&&((materials_[cell]>>shift)&3u)==3u;};
              shade+=int(emits(east))+int(emits(south))+int(emits(west))+int(emits(north));
            }
            shade=clamp(voxelFog(shade,m==3?8:4,clamp((int(z)-36)*2,0,224)),0,30);
            const unsigned band=(lo?128u:0u)+1u+m*31u;
            const uint8_t code=uint8_t(band+unsigned(shade));
            const uint8_t edge=uint8_t(band+unsigned(std::min(30,shade+(m==2||m==3?3:1))));
            visible.fill(top,bottom,code,image_,x,edge);
          }
        }
      }
    }
  }
  void project(ComputeExecutor* worker){
    std::fill(image_,image_+Pixels,uint8_t(0));
    DynamicPrep prep{};if(world_>=33){prepareDynamic(prep);dynamic_prep_=&prep;}
    if(!worker)columns(0,kWidth,false);
    else worker->forRows(kWidth,[](void* p,unsigned a,unsigned b){static_cast<Vault*>(p)->columns(a,b,true);},this);
    dynamic_prep_=nullptr;
  }
  uint32_t occupiedAt(unsigned i,uint32_t atFrame)const{
    uint32_t bits=occupancy_[i];
    if(world_>=33){uint16_t mats=materials_[i];dynamicColumn(i%Side,i/Side,bits,mats,atFrame);}
    return bits;
  }
  bool safe(int x,int y,int eye,uint32_t atFrame)const{
    const unsigned lo=unsigned(clamp(eye-9,0,255)/8),hi=unsigned(clamp(eye+9,0,255)/8+1);
    return !(occupiedAt(column(x,y),atFrame)&volumeBand(lo,hi));
  }
 public:
  explicit Vault(unsigned family):family_(family){}
  const SceneInfo& info()const override{return kInfo[VaultDepthsIndex+family_];}
  bool supportsParallelUpdate()const override{return true;}
  bool init(Arena& a,uint32_t seed,unsigned preset)override{
    occupancy_=a.array<uint32_t>(Cells);materials_=a.array<uint16_t>(Cells);image_=a.array<uint8_t>(Pixels);
    if(!occupancy_||!materials_||!image_)return false;
    world_=family_*3+preset%3;seed_=seed?seed:info().default_seed;frame_=0;horizon_=-1;x_=9*256;y_=center(x_);eye_=desiredEye(x_,0.5f);
    yaw_=clamp((center(x_+256)-center(x_-256))*18,-5000,5000);build();buildColors();buildSky();project(nullptr);return !a.failed()&&safe(x_,y_,eye_,frame_);
  }
  void update(const FrameContext& f)override{
    const int step=9+int(unit(f.params.x)*12.0f+0.5f),nx=(x_+step)&QMask,ny=center(nx),ne=clamp(desiredEye(nx,f.params.y),eye_-2,eye_+2);
    if(safe(nx,ny,ne,frame_+1u)){x_=nx;y_=ny;eye_=ne;}yaw_=clamp((center(x_+256)-center(x_-256))*18,-5000,5000);
    const int nextH=f.horizon_row>=32?clamp(f.horizon_row,32,144):-1;if(nextH!=horizon_){horizon_=nextH;buildSky();}++frame_;project(f.compute);
  }
  void setHorizonRow(int16_t row,const Parameters&)override{const int nextH=row>=32?clamp(row,32,144):-1;if(nextH!=horizon_){horizon_=nextH;buildSky();}project(nullptr);}
  void renderSpan(int x,int y,int count,uint16_t* dst,const RenderContext& r)const override{
    const int sunx=world_==5?218:246,suny=world_==7?45:29,rad=world_==7?18:12;
    const uint16_t sun=colors_[1+3*31+27];
    for(int k=0;k<count;++k){const int px=x+k;const unsigned code=image_[y*kWidth+px];
      if(code){const unsigned m=((code&127u)-1u)/31u;dst[k]=m==3?mix565(colors_[code],r.palette[220],40):colors_[code];continue;}
      uint16_t c=sky_[y];const int a=px-sunx,b=y-suny,d=a*a+b*b;
      if(world_>=3&&world_!=8){
        if(d<rad*rad)c=mix565(sun,colors_[1+2*31+17],unsigned(clamp(55+a*3+b*3,0,160)));
        else if(d<(rad+8)*(rad+8))c=mix565(c,sun,72);
      }
      dst[k]=c;
    }
  }
  uint64_t stateHash()const override{uint64_t h=hashBytes(occupancy_,Cells*sizeof(uint32_t));h=hashBytes(materials_,Cells*sizeof(uint16_t),h);h=hashBytes(image_,Pixels,h);
    h=hashWord(h,world_);h=hashWord(h,seed_);h=hashWord(h,frame_);h=hashWord(h,unsigned(x_));h=hashWord(h,unsigned(y_));h=hashWord(h,unsigned(eye_));h=hashWord(h,unsigned(yaw_));return hashWord(h,unsigned(horizon_));}
#if !defined(ARDUINO)
  void audit(VaultAudit& a)const{
    const auto i=column(x_,y_);
    unsigned changed=0;const uint64_t dynamic=dynamicSignature(changed);
    a={x_,y_,eye_,i,occupiedAt(i,frame_),frame_,dynamic,changed};
  }
#endif
};
static_assert(Cells*6+Pixels==101376,"arena accounting");
static_assert(sizeof(Vault)<1152,"bounded object");
}
Scene* makeVaultDepths(){return new(std::nothrow)Vault(0);}
Scene* makeVaultRelics(){return new(std::nothrow)Vault(1);}
Scene* makeVaultExpeditions(){return new(std::nothrow)Vault(2);}
Scene* makeVaultBastions(){return new(std::nothrow)Vault(3);}
Scene* makeVaultMachina(){return new(std::nothrow)Vault(4);}
Scene* makeVaultLiving(){return new(std::nothrow)Vault(5);}
Scene* makeVaultDeepways(){return new(std::nothrow)Vault(6);}
Scene* makeVaultSkylines(){return new(std::nothrow)Vault(7);}
Scene* makeVaultGeology(){return new(std::nothrow)Vault(8);}
Scene* makeVaultInfrastructure(){return new(std::nothrow)Vault(9);}
Scene* makeVaultXeno(){return new(std::nothrow)Vault(10);}
Scene* makeVaultKineticMachina(){return new(std::nothrow)Vault(11);}
Scene* makeVaultTransforming(){return new(std::nothrow)Vault(12);}
Scene* makeVaultBiomechanics(){return new(std::nothrow)Vault(13);}
Scene* makeVaultDynamicExpeditions(){return new(std::nothrow)Vault(14);}
Scene* makeVaultRapidMachina(){return new(std::nothrow)Vault(15);}
Scene* makeVaultLeanMonuments(){return new(std::nothrow)Vault(16);}
Scene* makeVaultPulseBiomes(){return new(std::nothrow)Vault(17);}
Scene* makeVaultVelocityDescents(){return new(std::nothrow)Vault(18);}
#if !defined(ARDUINO)
bool vaultCoverageOracle(){
  // Compare the actual visibility writer against a scalar nearest-span oracle.
  std::array<uint8_t,Pixels> image{};
  uint32_t rng=0x564f4c55u;
  for(unsigned trial=0;trial<128;++trial){
    image.fill(0);std::array<uint8_t,kHeight> ref{};Coverage c;
    for(unsigned j=0;j<128;++j){
      int a=int(random32(rng)%320)-40,b=int(random32(rng)%320)-40;
      if(a>b)std::swap(a,b);
      const uint8_t code=uint8_t(j+1),edge=uint8_t(129+j%127);c.fill(a,b,code,image.data(),17,edge);
      int remaining=0;
      for(int y=0;y<kHeight;++y){if(!ref[y]&&y>=a&&y<b)ref[y]=y==a?edge:code;if(!ref[y])++remaining;if(ref[y]!=image[y*kWidth+17])return false;}
      if(c.remaining!=remaining)return false;
    }
    for(int y=0;y<kHeight;++y)for(int x=0;x<kWidth;++x)if(x!=17&&image[y*kWidth+x])return false;
  }
  return true;
}
bool inspectVault(const Scene& s,VaultAudit& a){
  bool admitted=false;
  for(unsigned i=VaultDepthsIndex;i<=VaultVelocityDescentsIndex;++i)admitted=admitted||&s.info()==&kInfo[i];
  if(!admitted)return false;
  static_cast<const Vault&>(s).audit(a);return true;
}
#endif
}}
