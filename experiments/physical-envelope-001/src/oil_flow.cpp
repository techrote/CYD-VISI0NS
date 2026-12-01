#include "oil_flow.h"
#include "visual_noise.h"
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <cstdint>
namespace vl {
namespace {
constexpr unsigned MaxRows=61;
struct FrameState {
 uint32_t frame=0;
 unsigned preset=kOilFlowPresetCount;
 OilFlowVariant variant=OilFlowVariant::Reference;
 int step=4,cols=81,rows=61,ts=0,te=0;
 bool preparing=false,prepared=false;
};
FrameState state;
uint16_t *gridStorage=nullptr,*swirlGrid=nullptr,*eddyGrid=nullptr;
size_t gridBytes=0;
uint8_t rowReady[MaxRows]={};
constexpr uint8_t cosine[256]={255,255,255,255,254,254,254,253,253,252,251,250,250,249,248,246,245,244,243,241,240,238,237,235,234,232,230,228,226,224,222,220,218,215,213,211,208,206,203,201,198,196,193,190,188,185,182,179,176,173,170,167,165,162,158,155,152,149,146,143,140,137,134,131,128,124,121,118,115,112,109,106,103,100,97,93,90,88,85,82,79,76,73,70,67,65,62,59,57,54,52,49,47,44,42,40,37,35,33,31,29,27,25,23,21,20,18,17,15,14,12,11,10,9,7,6,5,5,4,3,2,2,1,1,1,0,0,0,0,0,0,0,1,1,1,2,2,3,4,5,5,6,7,9,10,11,12,14,15,17,18,20,21,23,25,27,29,31,33,35,37,40,42,44,47,49,52,54,57,59,62,65,67,70,73,76,79,82,85,88,90,93,97,100,103,106,109,112,115,118,121,124,127,131,134,137,140,143,146,149,152,155,158,162,165,167,170,173,176,179,182,185,188,190,193,196,198,201,203,206,208,211,213,215,218,220,222,224,226,228,230,232,234,235,237,238,240,241,243,244,245,246,248,249,250,250,251,252,253,253,254,254,254,255,255,255};
uint8_t contours[257],eddyLift[256],quant5[256],quant6[256];
const char* lastError="none";
#if defined(VL_OIL_TEST_ALLOCATOR)
bool failNextAllocation=false;
#endif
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
int cachedField(int x,int y,int t,NoiseRowCache* cache){
 const int wx=cache[0].sample(x*55/100+t)-32768;
 const int wy=cache[1].sample(x*55/100+21299-t*7/10)-32768;
 x=x+wx*13107/65536+t*3/10;
 y=y+wy*13107/65536-t*9/50;
 const int a=valueNoiseQ12(x,y);
 const int b=valueNoiseQ12(x*2+x*3/100+70042,y*2+y*3/100+15155);
 const int c=valueNoiseQ12(x*4+x*11/100+21709,y*4+y*11/100+122470);
 return (a*55+b*30+c*15)/100;
}
void initTables(){
 if(tablesReady)return;
 for(int i=0;i<256;++i){
  int q=(i*256-38011)*256/(52429-38011);q=std::min(256,std::max(0,q));
  eddyLift[i]=static_cast<uint8_t>(std::min(255,smooth(q)));
  quant5[i]=static_cast<uint8_t>((i*31+127)/255);
  quant6[i]=static_cast<uint8_t>((i*63+127)/255);
 }
 for(int i=0;i<=256;++i){int q=i*128*256/10486;q=std::min(256,std::max(0,q));contours[i]=static_cast<uint8_t>(255-std::min(255,smooth(q)));}
 tablesReady=true;
}
unsigned sample(const uint16_t* grid,int gx,int gy,int fx,int fy){
 // Retain predecessor fixed-step arithmetic, with no runtime division.
 constexpr int cols=81,step=4;
 const unsigned a=grid[gy*cols+gx]*(step-fx)+grid[gy*cols+gx+1]*fx;
 const unsigned b=grid[(gy+1)*cols+gx]*(step-fx)+grid[(gy+1)*cols+gx+1]*fx;
 return (a*(step-fy)+b*fy)>>4;
}
uint16_t colorReference(unsigned s,unsigned e){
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
uint16_t colorExact(unsigned s,unsigned e){
 unsigned d=(s*3U)&65535U;if(d>32768U)d=65536U-d;
 const unsigned line=contours[d>>7];
 const unsigned shade=184U+((s*107U)>>16)+((e*26U)>>16);
 const unsigned amplitude=8U+((line*66U)>>8)+((eddyLift[e>>8]*26U)>>8);
 const unsigned phase=((s*486U+e*154U)>>16)&255U;
 // #4b4348 mixed 55% with (0.20,0.18,0.21), then donor shade/rainbow.
 const unsigned r=((62U*shade)>>8)+((cosine[phase]*amplitude)>>8);
 const unsigned g=((55U*shade)>>8)+((cosine[(phase+85U)&255U]*amplitude)>>8);
 const unsigned b=((62U*shade)>>8)+((cosine[(phase+171U)&255U]*amplitude)>>8);
 return static_cast<uint16_t>((static_cast<unsigned>(quant5[r])<<11)|(static_cast<unsigned>(quant6[g])<<5)|quant5[b]);
}
uint16_t colorRich(unsigned s,unsigned e,int slopeX,int slopeY){
 // Reuse continuous fields for relief and a second contour family.
 const unsigned thickness=s+((e*3U)>>3);
 unsigned d=(thickness*5U)&65535U;if(d>32768U)d=65536U-d;
 unsigned de=(e*4U+s)&65535U;if(de>32768U)de=65536U-de;
 const unsigned line=contours[d>>7],fine=contours[de>>7];
 const unsigned phase=((s*640U+e*219U)>>16)&255U;
 const int light=std::max(-32,std::min(40,(slopeX-slopeY)/48));
 const unsigned shade=static_cast<unsigned>(174+light)+((s*78U)>>16)+((e*32U)>>16);
 const unsigned amplitude=24U+((line*92U)>>8)+((fine*24U)>>8)+((eddyLift[e>>8]*31U)>>8);
 const unsigned sheen=(line*static_cast<unsigned>(std::max(0,light+8)))>>8;
 const unsigned r=std::min(255U,((50U*shade)>>8)+((cosine[phase]*amplitude)>>8)+sheen);
 const unsigned g=std::min(255U,((48U*shade)>>8)+((cosine[(phase+85U)&255U]*amplitude)>>8)+sheen);
 const unsigned b=std::min(255U,((63U*shade)>>8)+((cosine[(phase+171U)&255U]*amplitude)>>8)+sheen);
 return static_cast<uint16_t>((static_cast<unsigned>(quant5[r])<<11)|(static_cast<unsigned>(quant6[g])<<5)|quant5[b]);
}
template<int step,bool rich>
void renderIncremental(uint16_t* dst,int x0,int y0,int width,int rows){
 constexpr int cols=kOilFlowWidth/step+1,divisor=step*step;
 for(int y=0;y<rows;++y){
  const int Y=y+y0,gy=Y/step,fy=Y%step;
  int x=0;
  while(x<width){
   const int X=x+x0,gx=X/step,fx=X%step;
   const int count=std::min(step-fx,width-x),i=gy*cols+gx;
   const int sLeft=swirlGrid[i]*(step-fy)+swirlGrid[i+cols]*fy;
   const int sRight=swirlGrid[i+1]*(step-fy)+swirlGrid[i+cols+1]*fy;
   const int eLeft=eddyGrid[i]*(step-fy)+eddyGrid[i+cols]*fy;
   const int eRight=eddyGrid[i+1]*(step-fy)+eddyGrid[i+cols+1]*fy;
   const int ds=sRight-sLeft,de=eRight-eLeft;
   int sn=sLeft*step+ds*fx,en=eLeft*step+de*fx;
   const int dyLeft=int(swirlGrid[i+cols])-swirlGrid[i];
   const int dyRight=int(swirlGrid[i+cols+1])-swirlGrid[i+1];
   int dy=dyLeft*step+(dyRight-dyLeft)*fx;
   for(int k=0;k<count;++k){
    const unsigned s=static_cast<unsigned>(sn)/static_cast<unsigned>(divisor);
    const unsigned e=static_cast<unsigned>(en)/static_cast<unsigned>(divisor);
    dst[static_cast<size_t>(y)*width+x+k]=rich?colorRich(s,e,ds/divisor,dy/divisor):colorExact(s,e);
    sn+=ds;en+=de;dy+=dyRight-dyLeft;
   }
   x+=count;
  }
 }
}
bool validRect(const uint16_t* dst,int x,int y,int width,int rows){
 return dst&&x>=0&&y>=0&&width>0&&rows>0&&x<=kOilFlowWidth&&y<=kOilFlowHeight&&width<=kOilFlowWidth-x&&rows<=kOilFlowHeight-y;
}
}
const char* oilFlowPresetName(unsigned p){constexpr const char* names[]={"marbled-film","broad-slick","fine-eddies"};return p<kOilFlowPresetCount?names[p]:"invalid";}
const char* oilFlowVariantName(OilFlowVariant v){
 constexpr const char* names[]={"reference","exact","fast","rich"};
 const unsigned index=static_cast<unsigned>(v);
 return index<kOilFlowVariantCount?names[index]:"invalid";
}
size_t oilFlowStateBytes(){
 return gridBytes+sizeof(state)+sizeof(gridStorage)+sizeof(swirlGrid)+sizeof(eddyGrid)+sizeof(gridBytes)+sizeof(rowReady)+sizeof(cosine)+sizeof(contours)+sizeof(eddyLift)+sizeof(quant5)+sizeof(quant6)+sizeof(tablesReady)+sizeof(lastError);
}
size_t oilFlowActiveGridBytes(){return gridStorage?static_cast<size_t>(state.cols)*state.rows*2U*sizeof(uint16_t):0;}
size_t oilFlowReservedGridBytes(){return gridBytes;}
const char* oilFlowLastError(){return lastError;}
bool oilFlowPrepared(){return state.prepared;}
bool oilFlowMatches(uint32_t frame,unsigned preset,OilFlowVariant variant){
 return state.prepared&&frame==state.frame&&preset==state.preset&&variant==state.variant;
}
unsigned oilFlowGridRows(){return static_cast<unsigned>(state.rows);}
bool beginOilFlow(uint32_t frame,unsigned preset,OilFlowVariant variant){
 if(preset>=kOilFlowPresetCount||static_cast<unsigned>(variant)>=kOilFlowVariantCount){lastError="invalid-request";return false;}
 if(oilFlowMatches(frame,preset,variant)){lastError="none";return false;}
 const int step=variant==OilFlowVariant::Fast?8:4;
 const int cols=kOilFlowWidth/step+1,rows=kOilFlowHeight/step+1;
 const size_t count=static_cast<size_t>(cols)*rows,bytes=count*2U*sizeof(uint16_t);
 if(bytes!=gridBytes){
  uint16_t* replacement=nullptr;
#if defined(VL_OIL_TEST_ALLOCATOR)
  if(failNextAllocation)failNextAllocation=false;
  else
#endif
  replacement=static_cast<uint16_t*>(std::malloc(bytes));
  if(!replacement){lastError="allocation-failed";return false;}
  // Owner has drained workers. A failed allocation retains the old model.
  std::free(gridStorage);gridStorage=replacement;gridBytes=bytes;
 }
 swirlGrid=gridStorage;eddyGrid=gridStorage+count;
 state.frame=frame;state.preset=preset;state.variant=variant;
 state.step=step;state.cols=cols;state.rows=rows;
 const Params& p=params[preset];
 const int f=static_cast<int>(frame&0xfffffU)*p.speedNumerator/p.speedDenominator;
 state.ts=f*17;state.te=f*28;state.prepared=false;state.preparing=true;
 std::memset(rowReady,0,sizeof(rowReady));initTables();lastError="none";
 return true;
}
void prepareOilFlowRows(unsigned begin,unsigned end){
 if(!state.preparing||begin>end||end>static_cast<unsigned>(state.rows))return;
 const Params& p=params[state.preset];
 const bool scalar=state.variant==OilFlowVariant::Reference;
 NoiseRowCache cache[4]; // 80 bytes per worker; no shared mutable cache.
 for(unsigned y=begin;y<end;++y){
  const int Y=static_cast<int>(y)*state.step;
  const int sy=Y*4096/(9*p.zoom),ey=Y*4096/(4*p.zoom)+11878;
  if(!scalar){
   cache[0].beginRow(sy*55/100-state.ts*3/5);
   cache[1].beginRow(sy*55/100+5325+state.ts*9/20);
   cache[2].beginRow(ey*55/100-state.te*3/5);
   cache[3].beginRow(ey*55/100+5325+state.te*9/20);
  }
  for(int x=0;x<state.cols;++x){
   const int X=x*state.step;
   const int sx=X*4096/(9*p.zoom),ex=X*4096/(4*p.zoom)+31539;
   const size_t i=static_cast<size_t>(y)*state.cols+x;
   swirlGrid[i]=static_cast<uint16_t>(scalar?field(sx,sy,state.ts):cachedField(sx,sy,state.ts,cache));
   eddyGrid[i]=static_cast<uint16_t>(scalar?field(ex,ey,state.te):cachedField(ex,ey,state.te,cache+2));
  }
  rowReady[y]=1;
 }
}
bool finishOilFlow(){
 if(state.prepared)return true;
 if(!state.preparing){lastError="incomplete-preparation";return false;}
 for(int y=0;y<state.rows;++y)if(!rowReady[y]){lastError="incomplete-preparation";return false;}
 state.preparing=false;state.prepared=true;lastError="none";return true;
}
void prepareOilFlowVariant(uint32_t frame,unsigned preset,OilFlowVariant variant){
 if(beginOilFlow(frame,preset,variant)){prepareOilFlowRows(0,oilFlowGridRows());finishOilFlow();}
}
void prepareOilFlow(uint32_t frame,unsigned preset){prepareOilFlowVariant(frame,preset,OilFlowVariant::Reference);}
void renderOilFlowPrepared(uint16_t* dst,int x0,int y0,int width,int rows){
 if(!state.prepared||!validRect(dst,x0,y0,width,rows))return;
 if(state.variant==OilFlowVariant::Exact){renderIncremental<4,false>(dst,x0,y0,width,rows);return;}
 if(state.variant==OilFlowVariant::Fast){renderIncremental<8,false>(dst,x0,y0,width,rows);return;}
 if(state.variant==OilFlowVariant::Rich){renderIncremental<4,true>(dst,x0,y0,width,rows);return;}
 for(int y=0;y<rows;++y){const int Y=y+y0,gy=Y/4,fy=Y%4;
  for(int x=0;x<width;++x){const int X=x+x0,gx=X/4,fx=X%4;
   dst[static_cast<size_t>(y)*width+x]=colorReference(sample(swirlGrid,gx,gy,fx,fy),sample(eddyGrid,gx,gy,fx,fy));
  }
 }
}
void renderOilFlow(uint16_t* dst,int x0,int y0,int width,int rows,uint32_t frame,unsigned preset){
 if(!validRect(dst,x0,y0,width,rows)||preset>=kOilFlowPresetCount)return;
 prepareOilFlow(frame,preset);
 if(oilFlowMatches(frame,preset,OilFlowVariant::Reference))renderOilFlowPrepared(dst,x0,y0,width,rows);
}
#if defined(VL_OIL_TEST_ALLOCATOR)
void oilFlowTestFailNextAllocation(){failNextAllocation=true;}
#endif
} // namespace vl
