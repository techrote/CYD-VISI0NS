#pragma once
#include "visions/app.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace visions::host {
using Clock=std::chrono::steady_clock;
inline uint64_t micros() { return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(Clock::now().time_since_epoch()).count()); }
inline void render(const App& app,uint16_t* frame) {
  if(!app.scene()) { std::fill(frame,frame+kWidth*kHeight,0); return; }
  const auto context=app.renderContext();
  for(int y=0;y<kHeight;++y) {
    app.scene()->renderSpan(0,y,kWidth,frame+y*kWidth,context);
    app.overlaySpan(0,y,kWidth,frame+y*kWidth);
  }
}
inline void writePPM(const std::string& path,const uint16_t* frame) {
  std::ofstream out(path,std::ios::binary);
  if(!out) throw std::runtime_error("Cannot write "+path);
  out<<"P6\n"<<kWidth<<" "<<kHeight<<"\n255\n";
  for(int i=0;i<kWidth*kHeight;++i) {
    const uint16_t c=frame[i];
    out.put(static_cast<char>((c>>11)*255/31));
    out.put(static_cast<char>(((c>>5)&63)*255/63));
    out.put(static_cast<char>((c&31)*255/31));
  }
  if(!out) throw std::runtime_error("Incomplete image write");
}
inline void writeBMP(const std::string& path,const uint16_t* frame) {
  // Explicit little-endian BMP headers, independent of host struct packing.
  // 320 RGB24 pixels occupy 960 bytes, already aligned to a four-byte row.
  std::ofstream out(path,std::ios::binary);
  if(!out)throw std::runtime_error("Cannot write "+path);
  const auto word=[&](uint32_t value,unsigned bytes){for(unsigned i=0;i<bytes;++i)out.put(static_cast<char>(value>>(8*i)));};
  constexpr uint32_t image_bytes=kWidth*kHeight*3;
  out.put('B');out.put('M');word(54+image_bytes,4);word(0,4);word(54,4);
  word(40,4);word(kWidth,4);word(kHeight,4);word(1,2);word(24,2);
  word(0,4);word(image_bytes,4);word(2835,4);word(2835,4);word(0,4);word(0,4);
  for(int y=kHeight-1;y>=0;--y)for(int x=0;x<kWidth;++x) {
    const uint16_t c=frame[y*kWidth+x];
    out.put(static_cast<char>((c&31)*255/31));
    out.put(static_cast<char>(((c>>5)&63)*255/63));
    out.put(static_cast<char>((c>>11)*255/31));
  }
  if(!out)throw std::runtime_error("Incomplete image write");
}
inline uint64_t percentile(std::vector<uint64_t> samples,unsigned p) {
  if(samples.empty()) return 0;
  std::sort(samples.begin(),samples.end());
  const size_t index=std::min(samples.size()-1,(samples.size()*p+99)/100-1);
  return samples[index];
}
int window(App& app,const std::string& smoke_capture="");
} // namespace visions::host
