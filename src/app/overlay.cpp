#include "visions/app.h"
#include <cctype>
#include <cstring>

namespace visions {
namespace {
// Independently drawn five-column glyphs; each byte is a seven-pixel column.
constexpr uint8_t alphabet[36][5] = {
 {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
 {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
 {65,65,127,65,65},{32,64,64,64,63},{127,8,20,34,65},{127,64,64,64,64},
 {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
 {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
 {63,64,64,64,63},{31,32,64,32,31},{63,64,56,64,63},{99,20,8,20,99},
 {7,8,112,8,7},{97,81,73,69,67},
 {62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
 {24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
 {54,73,73,73,54},{6,73,73,41,30}
};
uint8_t glyph(char ch,int col) {
  ch=static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
  if(ch>='A'&&ch<='Z') return alphabet[ch-'A'][col];
  if(ch>='0'&&ch<='9') return alphabet[ch-'0'+26][col];
  if(ch=='-') return 8;
  if(ch==':') return col==2?36:0;
  if(ch=='.') return col==2?64:0;
  if(ch=='/') { constexpr uint8_t c[5]={64,32,16,8,4}; return c[col]; }
  if(ch=='<') { constexpr uint8_t c[5]={8,20,34,65,0}; return c[col]; }
  if(ch=='>') { constexpr uint8_t c[5]={0,65,34,20,8}; return c[col]; }
  return 0;
}
void textSpan(int span_x,int y,int n,uint16_t* out,int tx,int ty,const char* text,uint16_t color) {
  if(y<ty||y>=ty+7) return;
  const int len=static_cast<int>(std::strlen(text));
  for(int i=0;i<n;++i) {
    const int px=span_x+i-tx;
    if(px<0||px>=len*6||px%6==5) continue;
    if(glyph(text[px/6],px%6)&(1u<<(y-ty))) out[i]=color;
  }
}
}
void App::overlaySpan(int x,int y,int count,uint16_t* out) const {
  if(!hud_||!scene_) return;
  if(inHudBand(y)) {
    for(int i=0;i<count;++i) out[i]=rgb565(8,13,22);
    for(int i=0;i<count;++i) {
      const int px=x+i;
      const bool divider = y<kHeaderInk ? (px==kArrowWidth || px==kWidth-kArrowWidth)
                                         : (px>0 && px%kFooterWidth==0);
      if(divider || y==kHeaderInk-1 || y==kHeight-kFooterInk) out[i]=rgb565(49,73,92);
    }
  } else return;
  const uint16_t white=rgb565(218,234,238),accent=rgb565(80,220,200),muted=rgb565(128,154,168);
  textSpan(x,y,count,out,kArrowWidth/2-3,(kHeaderInk-kGlyphHeight)/2,"<",accent);
  textSpan(x,y,count,out,kWidth-kArrowWidth/2-3,(kHeaderInk-kGlyphHeight)/2,">",accent);
  const char* name=model_==SceneModel::Float?"MORPHOGEN FP32":model_==SceneModel::FirstOrder?"FLUID FIRST-ORDER":scene_->info().name;
  textSpan(x,y,count,out,(kWidth-static_cast<int>(std::strlen(name))*6)/2,kHudMargin,name,white);
  const char* preset_name=scene_->info().presets[preset_];
  textSpan(x,y,count,out,(kWidth-static_cast<int>(std::strlen(preset_name))*6)/2,kHudMargin+kGlyphHeight+kLineGap,preset_name,muted);
  constexpr int footerTextY = kHeight-kFooterInk+kHudMargin;
  textSpan(x,y,count,out,19,footerTextY,"PALETTE",accent);
  textSpan(x,y,count,out,105,footerTextY,paused_?"PLAY":"PAUSE",white);
  textSpan(x,y,count,out,185,footerTextY,"RESET",white);
  textSpan(x,y,count,out,268,footerTextY,"HIDE",muted);
}
} // namespace visions
