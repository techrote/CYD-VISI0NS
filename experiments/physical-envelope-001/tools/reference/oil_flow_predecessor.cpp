// Frozen PR #12 oracle: 20dc3aafe921455482ca889df9d8e634eac41312.
// Original oil_flow.cpp blob 432b52cfeeafc9818f10312b3370a3040edcf2af.
// Only include path and namespace changed; do not optimise this reference.
#include "../../src/oil_flow.h"
#include <algorithm>
#include <cstdint>
namespace vl { namespace oil_predecessor {
namespace {
constexpr int Step=4,Cols=81,Rows=61;
uint16_t swirlGrid[Rows][Cols],eddyGrid[Rows][Cols];
constexpr uint8_t cosine[256]={255,255,255,255,254,254,254,253,253,252,251,250,250,249,248,246,245,244,243,241,240,238,237,235,234,232,230,228,226,224,222,220,218,215,213,211,208,206,203,201,198,196,193,190,188,185,182,179,176,173,170,167,165,162,158,155,152,149,146,143,140,137,134,131,128,124,121,118,115,112,109,106,103,100,97,93,90,88,85,82,79,76,73,70,67,65,62,59,57,54,52,49,47,44,42,40,37,35,33,31,29,27,25,23,21,20,18,17,15,14,12,11,10,9,7,6,5,5,4,3,2,2,1,1,1,0,0,0,0,0,0,0,1,1,1,2,2,3,4,5,5,6,7,9,10,11,12,14,15,17,18,20,21,23,25,27,29,31,33,35,37,40,42,44,47,49,52,54,57,59,62,65,67,70,73,76,79,82,85,88,90,93,97,100,103,106,109,112,115,118,121,124,127,131,134,137,140,143,146,149,152,155,158,162,165,167,170,173,176,179,182,185,188,190,193,196,198,201,203,206,208,211,213,215,218,220,222,224,226,228,230,232,234,235,237,238,240,241,243,244,245,246,248,249,250,250,251,252,253,253,254,254,254,255,255,255};
uint8_t contours[257],eddyLift[256];
uint32_t preparedFrame=0;
unsigned preparedPreset=kOilFlowPresetCount;
bool tablesReady=false;
struct Params{int zoom,speedNumerator,speedDenominator;};
constexpr Params params[]={{2,1,1},{4,3,4},{1,1,1}};
uint32_t hash(int x,int y){uint32_t h=static_cast<uint32_t>(x)*0x9e3779b1U^static_cast<uint32_t>(y)*0x85ebca77U;h^=h>>16;h*=0x7feb352dU;h^=h>>15;h*=0x846ca68bU;return h^(h>>16);}
int floor4096(int x){return x>=0?x/4096:-static_cast<int>((-static_cast<int64_t>(x)+4095)/4096);}
int smooth(int x){return (x*x*(768-2*x))>>16;}
int lerp(int a,int b,int f){return a+(b-a)*f/256;}
int noise(int x,int y){
 const int ix=floor4096(x),iy=floor4096(y);
 const int fx=smooth((x-ix*4096)>>4),fy=smooth((y-iy*4096)>>4);
 const int a=lerp(static_cast<int>(hash(ix,iy)>>16),static_cast<int>(hash(ix+1,iy)>>16),fx);
 const int b=lerp(static_cast<int>(hash(ix,iy+1)>>16),static_cast<int>(hash(ix+1,iy+1)>>16),fx);
 return lerp(a,b,fy);
}
int fbm(int x,int y){
 const int a=noise(x,y),b=noise(x*2+x*3/100+70042,y*2+y*3/100+15155);
 const int c=noise(x*4+x*11/100+21709,y*4+y*11/100+122470);
 return (a*55+b*30+c*15)/100;
}
int field(int x,int y,int t){
 const int wx=noise(x*55/100+t,y*55/100-t*3/5)-32768;
 const int wy=noise(x*55/100+21299-t*7/10,y*55/100+5325+t*9/20)-32768;
 return fbm(x+wx*13107/65536+t*3/10,y+wy*13107/65536-t*9/50);
}
void initTables(){
 if(tablesReady)return;
 for(int i=0;i<256;++i){
  int q=(i*256-38011)*256/(52429-38011);q=std::min(256,std::max(0,q));
  eddyLift[i]=static_cast<uint8_t>(std::min(255,smooth(q)));
 }
 for(int i=0;i<=256;++i){int q=i*128*256/10486;q=std::min(256,std::max(0,q));contours[i]=static_cast<uint8_t>(255-std::min(255,smooth(q)));}
 tablesReady=true;
}
unsigned sample(const uint16_t grid[Rows][Cols],int gx,int gy,int fx,int fy){
 const unsigned a=grid[gy][gx]*(Step-fx)+grid[gy][gx+1]*fx;
 const unsigned b=grid[gy+1][gx]*(Step-fx)+grid[gy+1][gx+1]*fx;
 return (a*(Step-fy)+b*fy)>>4;
}
uint16_t color(unsigned s,unsigned e){
 unsigned d=(s*3U)&65535U;if(d>32768U)d=65536U-d;
 const unsigned line=contours[d>>7];
 const unsigned shade=184U+((s*107U)>>16)+((e*26U)>>16);
 const unsigned amplitude=8U+((line*66U)>>8)+((eddyLift[e>>8]*26U)>>8);
 const unsigned phase=((s*486U+e*154U)>>16)&255U;
 // #4b4348 mixed 55% with (0.20,0.18,0.21), then donor shade/rainbow.
 const unsigned r=((62U*shade)>>8)+((cosine[phase]*amplitude)>>8);
 const unsigned g=((55U*shade)>>8)+((cosine[(phase+85U)&255U]*amplitude)>>8);
 const unsigned b=((62U*shade)>>8)+((cosine[(phase+171U)&255U]*amplitude)>>8);
 return static_cast<uint16_t>(((r*31U+127U)/255U<<11)|((g*63U+127U)/255U<<5)|((b*31U+127U)/255U));
}
}
const char* oilFlowPresetName(unsigned p){constexpr const char* names[]={"marbled-film","broad-slick","fine-eddies"};return p<kOilFlowPresetCount?names[p]:"invalid";}
size_t oilFlowStateBytes(){return sizeof(swirlGrid)+sizeof(eddyGrid)+sizeof(cosine)+sizeof(contours)+sizeof(eddyLift)+sizeof(preparedFrame)+sizeof(preparedPreset)+sizeof(tablesReady);}
void prepareOilFlow(uint32_t frame,unsigned preset){
 if(preset>=kOilFlowPresetCount)return;
 if(frame==preparedFrame&&preset==preparedPreset)return;
 initTables();const Params& p=params[preset];
 const int f=static_cast<int>(frame&0xfffffU)*p.speedNumerator/p.speedDenominator;
 // Q12 time steps approximate speed .057*2.2/30Hz and .057*3.6/30Hz.
 const int ts=f*17,te=f*28;
 for(int y=0;y<Rows;++y)for(int x=0;x<Cols;++x){
  const int X=x*Step,Y=y*Step;
  swirlGrid[y][x]=static_cast<uint16_t>(field(X*4096/(9*p.zoom),Y*4096/(9*p.zoom),ts));
  eddyGrid[y][x]=static_cast<uint16_t>(field(X*4096/(4*p.zoom)+31539,Y*4096/(4*p.zoom)+11878,te));
 }
 preparedFrame=frame;preparedPreset=preset;
}
void renderOilFlow(uint16_t* dst,int x0,int y0,int width,int rows,uint32_t frame,unsigned preset){
 if(!dst||preset>=kOilFlowPresetCount||x0<0||y0<0||width<=0||rows<=0||x0>kOilFlowWidth||y0>kOilFlowHeight||width>kOilFlowWidth-x0||rows>kOilFlowHeight-y0)return;
 prepareOilFlow(frame,preset);
 for(int y=0;y<rows;++y){const int Y=y+y0,gy=Y/Step,fy=Y%Step;
  for(int x=0;x<width;++x){const int X=x+x0,gx=X/Step,fx=X%Step;
   dst[static_cast<size_t>(y)*width+x]=color(sample(swirlGrid,gx,gy,fx,fy),sample(eddyGrid,gx,gy,fx,fy));
  }
 }
}
}

} // namespace vl
