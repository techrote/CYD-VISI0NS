#include "visions/display/damage.h"
#include <algorithm>

namespace visions::display {
void TileDamage::markAll(){
  bits_.fill(0xffffffffu);
  constexpr unsigned tail=(Columns*Rows)%32;
  if(tail)bits_.back()=(1u<<tail)-1;
}
bool TileDamage::empty()const{
  for(uint32_t word:bits_)if(word)return false;
  return true;
}
bool TileDamage::marked(unsigned column,unsigned row)const{
  if(column>=Columns||row>=Rows)return false;
  const unsigned bit=row*Columns+column;
  return (bits_[bit/32]&(1u<<(bit%32)))!=0;
}
void TileDamage::mark(Rect rect){
  rect=clipped(rect);if(rect.width<=0||rect.height<=0)return;
  const int left=rect.x/Tile,right=(rect.x+rect.width-1)/Tile;
  const int top=rect.y/Tile,bottom=(rect.y+rect.height-1)/Tile;
  for(int y=top;y<=bottom;++y)for(int x=left;x<=right;++x){
    const unsigned bit=static_cast<unsigned>(y*Columns+x);
    bits_[bit/32]|=1u<<(bit%32);
  }
}
Rect TileDamage::bounds()const{
  int left=Columns,top=Rows,right=0,bottom=0;
  for(int y=0;y<Rows;++y)for(int x=0;x<Columns;++x)if(marked(x,y)){
    left=std::min(left,x);top=std::min(top,y);right=std::max(right,x+1);bottom=std::max(bottom,y+1);
  }
  if(right<=left||bottom<=top)return {};
  return clipped({left*Tile,top*Tile,(right-left)*Tile,(bottom-top)*Tile});
}
bool TileDamage::rectangles(Rect* output,size_t capacity,size_t& count,bool& fallback)const{
  count=0;fallback=false;
  if(empty())return true;
  if(!output||capacity==0)return false;
  for(int y=0;y<Rows;++y){
    int x=0;
    while(x<Columns){
      if(!marked(x,y)){++x;continue;}
      const int start=x;
      while(x<Columns&&marked(x,y))++x;
      const int left=start*Tile,width=std::min(kWidth,x*Tile)-left;
      const int top=y*Tile,height=std::min(Tile,kHeight-top);
      bool merged=false;
      for(size_t i=0;i<count;++i)if(output[i].x==left&&output[i].width==width&&output[i].y+output[i].height==top){
        output[i].height+=height;merged=true;break;
      }
      if(merged)continue;
      if(count==capacity){output[0]=bounds();count=1;fallback=true;return true;}
      output[count++]={left,top,width,height};
    }
  }
  return true;
}
} // namespace visions::display
