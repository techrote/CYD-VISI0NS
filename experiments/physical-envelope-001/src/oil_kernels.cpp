#include "oil_kernels.h"
#include "mask_kernels.h"
namespace vl {
namespace {
inline uint32_t mix(uint32_t x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;return x^(x>>16);}
inline uint16_t rgb565(unsigned r,unsigned g,unsigned b){return (uint16_t)(((r&31U)<<11)|((g&63U)<<5)|(b&31U));}
inline uint16_t oilOp(uint16_t p,unsigned op){
 unsigned r=(p>>11)&31U,g=(p>>5)&63U,b=p&31U;
 switch(op&3U){
  case 0: return rgb565((r+2U>31U?31U:r+2U),(g+10U>63U?63U:g+10U),b+5U>31U?31U:b+5U);
  case 1: return rgb565(b,(r<<1)>63U?63U:(r<<1),g>>1);
  case 2: return (uint16_t)(p^0x8010U);
  default:return rgb565((r*3U)>>2,(g*3U)>>2,(b*3U)>>2);
 }
}
}
void renderOilBase(uint16_t *dst,int x0,int y0,int width,int rows,uint32_t frame){
 if(!dst||x0<0||y0<0||width<=0||rows<=0||x0>kOilWidth||y0>kOilHeight||width>kOilWidth-x0||rows>kOilHeight-y0)return;
 for(int y=0;y<rows;++y)for(int x=0;x<width;++x){
  uint32_t X=(uint32_t)(x+x0),Y=(uint32_t)(y+y0);
  uint32_t warp=((X*3U+Y*5U+frame*2U)^((X*Y)>>4))+((mix((X>>3)+(Y>>3)*41U+frame/3U)>>27)&31U);
  unsigned glow=(warp&31U);
  unsigned r=(glow>26U)?(glow-25U):0U;
  unsigned g=(glow>18U)?(glow-17U):0U;
  unsigned b=2U+((warp>>3)&7U);
  dst[(size_t)y*width+x]=rgb565(r,g,b);
 }
}
void fillOilPlanes(uint8_t *const planes[],int layers,uint32_t frame){
 if(!planes||!(layers==1||layers==2||layers==4))return;
 for(int l=0;l<layers;++l)if(!planes[l])return;
 for(int l=0;l<layers;++l)for(size_t i=0;i<kMaskFrameBytes;++i)planes[l][i]=0;
 for(unsigned y=0;y<(unsigned)kOilHeight;++y)for(unsigned x=0;x<(unsigned)kOilWidth;++x){
  for(int l=0;l<layers;++l){
   uint32_t q=x*(3U+l*2U)+y*(5U+l*4U)+frame*(2U+l*3U);
   q += ((x*y)>>(5U+(l&1))) + ((mix((x>>4)+(y>>4)*23U+frame/5U+l*97U)>>26)&63U);
   unsigned phase=q&63U;
   unsigned center=(9U+(unsigned)l*13U+((y+frame)>>(4U+(l&1))))&63U;
   unsigned d=(phase-center)&63U; if(d>32U)d=64U-d;
   if(d<(2U+(unsigned)(l==3))){size_t bit=(size_t)y*kOilWidth+x;planes[l][bit>>3]|=(uint8_t)(1U<<(bit&7U));}
  }
 }
}
void applyOilPlanes(uint16_t *pixels,const uint8_t *const planes[],size_t bit_offset,size_t count,int layers){
 constexpr size_t frame_pixels=static_cast<size_t>(kOilWidth)*kOilHeight;
 if(!pixels||!planes||!(layers==1||layers==2||layers==4)||bit_offset>frame_pixels||count>frame_pixels-bit_offset)return;
 for(int l=0;l<layers;++l)if(!planes[l])return;
 for(size_t i=0;i<count;++i){uint16_t p=pixels[i];size_t bit=bit_offset+i;for(int l=0;l<layers;++l)if(planes[l]&&(planes[l][bit>>3]&(1U<<(bit&7U))))p=oilOp(p,(unsigned)l);pixels[i]=p;}
}
}
