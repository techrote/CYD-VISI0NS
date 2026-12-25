#pragma once
#include "mock_control.h"
#include <array>
#include <cstdlib>
#include <cstdint>
#include <thread>

namespace lgfx {
struct swap565_t {uint16_t raw;};
inline bool heap_capable_dma(const void* pointer){return pointer&&mock::dma_capable.load();}
// Narrow API test double. It does not model SPI clocks, DMA registers or a panel.
class LGFX_Device {
 public:
  std::array<uint16_t,320*240> image{};
  int width_value=320,height_value=240,depth_value=16;
  unsigned begins=0,ends=0,submissions=0,completions=0,windows=0;
  bool active=false;
  const swap565_t* pending=nullptr;
  int px=0,py=0,pw=0,ph=0;
  int stream_y=0;
  bool stream_window=false;
  uint64_t pending_hash=0;
  std::thread::id owner=std::this_thread::get_id();
  int width()const{return width_value;}
  int height()const{return height_value;}
  int getColorDepth()const{return depth_value;}
  static void check(bool value){if(!value)std::abort();}
  static uint64_t hash(const swap565_t* p,int n){
    uint64_t h=14695981039346656037ull;
    for(int i=0;i<n;++i){h^=p[i].raw;h*=1099511628211ull;}return h;
  }
  void startWrite(){check(std::this_thread::get_id()==owner&&!active&&!pending);active=true;++begins;}
  void endWrite(){check(std::this_thread::get_id()==owner&&active&&!pending);active=false;stream_window=false;++ends;}
  void setAddrWindow(int x,int y,int w,int h){
    check(std::this_thread::get_id()==owner&&active&&!pending&&x==0&&y==0&&w==320&&h==240);
    stream_y=0;stream_window=true;++windows;
  }
  void writePixelsDMA(const swap565_t* p,int count){
    check(std::this_thread::get_id()==owner&&active&&!pending&&stream_window&&count>0&&count%320==0);
    const int rows=count/320;check(stream_y+rows<=240);
    pending=p;px=0;py=stream_y;pw=320;ph=rows;stream_y+=rows;
    pending_hash=hash(p,count);++submissions;
  }
  void pushImageDMA(int x,int y,int w,int h,const swap565_t* p){
    check(std::this_thread::get_id()==owner&&active&&!pending);
    pending=p;px=x;py=y;pw=w;ph=h;pending_hash=hash(p,w*h);++submissions;
  }
  void waitDMA(){
    check(std::this_thread::get_id()==owner&&active&&pending);
    check(pending_hash==hash(pending,pw*ph));
    for(int y=0;y<ph;++y)for(int x=0;x<pw;++x){
      const uint16_t wire=pending[y*pw+x].raw;
      image[(py+y)*320+px+x]=static_cast<uint16_t>((wire<<8)|(wire>>8));
    }
    pending=nullptr;++completions;
  }
};
}
