#include "../src/oil_kernels.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr size_t N=static_cast<size_t>(vl::kOilWidth)*vl::kOilHeight;
constexpr size_t Guard=16;
void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }

// Independent channel oracle. No production helper or packed operator is called.
uint16_t op(uint16_t p,unsigned n) {
 unsigned r=p/2048U,g=(p/32U)%64U,b=p%32U;
 switch(n) {
 case 0: r=std::min(r+2U,31U);g=std::min(g+10U,63U);b=std::min(b+5U,31U);break;
 case 1: { const unsigned old_r=r;r=b;b=g/2U;g=old_r*2U;break; }
 case 2: return static_cast<uint16_t>(p^0x8010U);
 default:r=r*3U/4U;g=g*3U/4U;b=b*3U/4U;break;
 }
 return static_cast<uint16_t>(r*2048U+g*32U+b);
}
bool bit(const uint8_t* p,size_t i) { return (p[i/8U]&(1U<<(i%8U)))!=0; }
uint32_t fnv(const uint16_t* p,size_t n) {
 uint32_t h=2166136261U;
 for(size_t i=0;i<n;++i) { h=(h^(p[i]%256U))*16777619U;h=(h^(p[i]/256U))*16777619U; }
 return h;
}
void writePreview(const std::string& stem,const std::vector<uint16_t>& pixels) {
 std::ofstream ppm(stem+".ppm",std::ios::binary),raw(stem+".rgb565le",std::ios::binary);
 require(ppm.good()&&raw.good(),"cannot create preview files");
 ppm<<"P6\n320 240\n255\n";
 for(uint16_t p:pixels) {
  const unsigned r=(p>>11)&31U,g=(p>>5)&63U,b=p&31U;
  const char rgb[3]={static_cast<char>((r*255U+15U)/31U),static_cast<char>((g*255U+31U)/63U),static_cast<char>((b*255U+15U)/31U)};
  const char le[2]={static_cast<char>(p&255U),static_cast<char>(p>>8)};
  ppm.write(rgb,3);raw.write(le,2);
 }
 require(ppm.good()&&raw.good(),"cannot write preview files");
}
void exhaustiveOperators() {
 std::array<std::array<uint8_t,vl::kOilPlaneBytes>,4> storage{};
 const uint8_t* planes[4]={};for(int i=0;i<4;++i)planes[i]=storage[i].data();
 uint64_t cases=0;
 for(unsigned mask=0;mask<16;++mask) {
  for(unsigned l=0;l<4;++l)storage[l][0]=static_cast<uint8_t>((mask&(1U<<l))?8U:0U);
  for(unsigned value=0;value<65536;++value) {
   std::array<uint16_t,3> guard={0xdead,static_cast<uint16_t>(value),0xbeef};
   uint16_t expected=static_cast<uint16_t>(value);
   for(unsigned l=0;l<4;++l)if(mask&(1U<<l))expected=op(expected,l);
   vl::applyOilPlanes(guard.data()+1,planes,3,1,4);
   require(guard[0]==0xdead&&guard[1]==expected&&guard[2]==0xbeef,"exhaustive operator/order/guard mismatch");
   ++cases;
  }
 }
 std::printf("PASS,oil-operators,cases=%llu,colors=65536,mask_combinations=16,offset=3\n",static_cast<unsigned long long>(cases));
}
void invalidInputs() {
 std::vector<uint16_t> pixels(32,0x1234),saved=pixels;
 std::array<std::vector<uint8_t>,4> storage;
 uint8_t* writable[4]={};const uint8_t* planes[4]={};
 for(int l=0;l<4;++l) {storage[l].assign(vl::kOilPlaneBytes+Guard*2,0xa5);writable[l]=storage[l].data()+Guard;planes[l]=writable[l];}
 const auto original=storage;
 for(int layers: {-1,0,3,5,8}) {
  vl::applyOilPlanes(pixels.data(),planes,0,pixels.size(),layers);
  vl::fillOilPlanes(writable,layers,17);
  require(pixels==saved&&storage==original,"invalid layer count changed output");
 }
 for(size_t offset: {N+1,std::numeric_limits<size_t>::max()}) {
  vl::applyOilPlanes(pixels.data(),planes,offset,1,4);
  require(pixels==saved,"out-of-raster offset changed output");
 }
 for(size_t count: {size_t{2},std::numeric_limits<size_t>::max()}) {
  vl::applyOilPlanes(pixels.data(),planes,N-1,count,4);
  require(pixels==saved,"out-of-raster count changed output");
 }
 vl::applyOilPlanes(pixels.data(),planes,N,0,4);
 vl::applyOilPlanes(pixels.data(),planes,N,1,4);
 vl::applyOilPlanes(pixels.data(),nullptr,0,1,4);
 vl::applyOilPlanes(nullptr,planes,0,1,4);
 for(int missing=0;missing<4;++missing) {
  const uint8_t* partial[4]={planes[0],planes[1],planes[2],planes[3]};partial[missing]=nullptr;
  uint8_t* write_partial[4]={writable[0],writable[1],writable[2],writable[3]};write_partial[missing]=nullptr;
  vl::applyOilPlanes(pixels.data(),partial,0,pixels.size(),4);
  vl::fillOilPlanes(write_partial,4,17);
  require(pixels==saved&&storage==original,"null plane must make whole call a no-op");
 }
 vl::fillOilPlanes(nullptr,4,17);
 vl::renderOilBase(nullptr,0,0,1,1,17);
 for(const auto& rect: std::array<std::array<int,4>,8>{{{{-1,0,1,1}},{{0,-1,1,1}},{{0,0,0,1}},{{0,0,1,0}},{{320,0,1,1}},{{0,240,1,1}},{{319,0,2,1}},{{0,239,1,2}}}}) {
  vl::renderOilBase(pixels.data(),rect[0],rect[1],rect[2],rect[3],17);
  require(pixels==saved,"invalid substrate rectangle changed output");
 }
 require(pixels==saved,"invalid/null/empty range changed output");
 std::puts("PASS,oil-invalid,offset_overflow=count_overflow=null_planes=invalid_layers=invalid_rectangles=noop");
}
void frameChecks(const std::string& preview) {
 std::vector<uint16_t> full(N),tiled(N),base(N),oracle(N);
 std::array<std::vector<uint8_t>,4> storage;
 uint8_t* writable[4]={};const uint8_t* planes[4]={};
 for(int l=0;l<4;++l) {storage[l].assign(vl::kOilPlaneBytes+Guard*2,0xa5);writable[l]=storage[l].data()+Guard;planes[l]=writable[l];}
 for(uint32_t frame: {0U,1U,17U,255U}) for(int layers: {1,2,4}) {
  vl::fillOilPlanes(writable,layers,frame);
  for(const auto& plane:storage) {
   require(std::all_of(plane.begin(),plane.begin()+Guard,[](uint8_t x){return x==0xa5;}),"plane leading guard changed");
   require(std::all_of(plane.end()-Guard,plane.end(),[](uint8_t x){return x==0xa5;}),"plane trailing guard changed");
  }
  vl::renderOilBase(base.data(),0,0,320,240,frame);
  full=base;vl::applyOilPlanes(full.data(),planes,0,N,layers);
  oracle=base;
  for(size_t i=0;i<N;++i)for(int l=0;l<layers;++l)if(bit(planes[l],i))oracle[i]=op(oracle[i],static_cast<unsigned>(l));
  require(full==oracle,"independent frame operator oracle mismatch");
  for(int rows: {4,8,16}) {
   std::fill(tiled.begin(),tiled.end(),0xdead);
   for(int y=0;y<240;y+=rows) {
    vl::renderOilBase(tiled.data()+static_cast<size_t>(y)*320,0,y,320,rows,frame);
    vl::applyOilPlanes(tiled.data()+static_cast<size_t>(y)*320,planes,static_cast<size_t>(y)*320,static_cast<size_t>(rows)*320,layers);
   }
   require(full==tiled,"full-frame vs tiled mismatch");
  }
  for(size_t start: {size_t{0},size_t{1},size_t{7},size_t{8},size_t{9},N-17}) {
   const size_t count=std::min(size_t{17},N-start);
   std::vector<uint16_t> crop(base.begin()+start,base.begin()+start+count);
   vl::applyOilPlanes(crop.data(),planes,start,count,layers);
   require(std::equal(crop.begin(),crop.end(),full.begin()+start),"unaligned/tail application mismatch");
  }
  std::vector<uint16_t> small(13*7);
  vl::renderOilBase(small.data(),19,23,13,7,frame);
  for(int y=0;y<7;++y)for(int x=0;x<13;++x)require(small[static_cast<size_t>(y)*13+x]==base[static_cast<size_t>(y+23)*320+x+19],"base cropped rectangle mismatch");
  size_t set=0;for(int l=0;l<layers;++l)for(size_t i=0;i<N;++i)set+=bit(planes[l],i)?1U:0U;
  std::printf("PASS,oilslick,frame=%u,layers=%d,set_bits=%zu,hash=%08x,tiled=4:8:16_exact,oracle=exact,crops=exact\n",frame,layers,set,fnv(full.data(),N));
  if(frame==17&&!preview.empty())writePreview(preview+"-"+std::to_string(layers),full);
 }
 std::array<std::vector<uint8_t>,4> zero;
 const uint8_t* zeros[4]={};for(int l=0;l<4;++l){zero[l].resize(vl::kOilPlaneBytes);zeros[l]=zero[l].data();}
 for(int layers: {1,2,4}) {full=base;vl::applyOilPlanes(full.data(),zeros,0,N,layers);require(full==base,"zero planes changed frame");}
 std::puts("PASS,oil-zero-masks,layers=1:2:4,full_frame=noop");
}
}

int main(int argc,char** argv) {
 try {
  std::string preview;
  if(argc==3&&std::string(argv[1])=="--preview")preview=argv[2];
  else require(argc==1,"usage: oil_check [--preview path-prefix]");
  exhaustiveOperators();invalidInputs();frameChecks(preview);
  std::puts("PASS,all-oil-checks");return 0;
 } catch(const std::exception& e) {std::fprintf(stderr,"FAIL,oil,%s\n",e.what());return 1;}
}
