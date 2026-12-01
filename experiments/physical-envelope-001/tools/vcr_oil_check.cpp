#include "../src/oil_flow.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <thread>
#include <vector>
namespace vl { namespace oil_predecessor {
void prepareOilFlow(uint32_t,unsigned);
void renderOilFlow(uint16_t*,int,int,int,int,uint32_t,unsigned);
} }
namespace {
using Variant=vl::OilFlowVariant;
using Image=std::vector<uint16_t>;
constexpr size_t Pixels=320U*240U;
unsigned gates=0;
void require(bool b,const char* message){++gates;if(!b)throw std::runtime_error(message);}
uint32_t fnv(const Image& image){uint32_t h=2166136261U;for(uint16_t p:image){h=(h^(p&255U))*16777619U;h=(h^(p>>8))*16777619U;}return h;}
void render(Image& image,uint32_t frame,unsigned preset,Variant variant){
 vl::prepareOilFlowVariant(frame,preset,variant);
 require(vl::oilFlowMatches(frame,preset,variant),"model preparation failed");
 vl::renderOilFlowPrepared(image.data(),0,0,320,240);
}
void testCropAndThreads(const Image& expected,uint32_t frame,unsigned preset,Variant variant){
 Image cropped(31U*13U+2U,0xdead),tile(Pixels),concurrent(Pixels);
 vl::renderOilFlowPrepared(cropped.data()+1,19,27,31,13);
 require(cropped.front()==0xdead&&cropped.back()==0xdead,"crop guard");
 bool crop=true;for(unsigned y=0;y<13;++y)for(unsigned x=0;x<31;++x)crop&=cropped[1U+y*31U+x]==expected[(y+27U)*320U+x+19U];
 require(crop,"unaligned crop equality");
 for(int rows:{4,8,16}){
  for(int y=0;y<240;y+=rows)vl::renderOilFlowPrepared(tile.data()+size_t(y)*320,0,y,320,rows);
  require(tile==expected,"strip equality");
 }
 vl::prepareOilFlowVariant(frame^0x51a7U,preset,variant);
 require(vl::beginOilFlow(frame,preset,variant),"fresh threaded frame admission");
 const unsigned rows=vl::oilFlowGridRows(),half=rows/2;
 std::thread worker([=]{vl::prepareOilFlowRows(half,rows);});
 vl::prepareOilFlowRows(0,half);worker.join();
 require(vl::finishOilFlow(),"threaded prepare finish");
 std::thread raster([&]{vl::renderOilFlowPrepared(concurrent.data()+120U*320U,0,120,320,120);});
 vl::renderOilFlowPrepared(concurrent.data(),0,0,320,120);raster.join();
 require(concurrent==expected,"parallel preparation/raster changed output");
}
void testFailureAndBounds(){
 Image old(Pixels),after(Pixels),guard(16,0xbeef);
 render(old,17,0,Variant::Reference);
 const size_t bytes=vl::oilFlowReservedGridBytes();require(bytes==19764,"reference grid reservation");
#if defined(VL_OIL_TEST_ALLOCATOR)
 vl::oilFlowTestFailNextAllocation();
 require(!vl::beginOilFlow(23,1,Variant::Fast),"allocation failure admitted model");
 require(std::strcmp(vl::oilFlowLastError(),"allocation-failed")==0,"allocation failure reason");
 require(vl::oilFlowMatches(17,0,Variant::Reference),"allocation failure lost old identity");
 vl::renderOilFlowPrepared(after.data(),0,0,320,240);
 require(after==old&&vl::oilFlowReservedGridBytes()==bytes,"allocation failure damaged old frame");
#else
 throw std::runtime_error("compile checker with VL_OIL_TEST_ALLOCATOR");
#endif
 render(after,23,1,Variant::Fast);
 require(vl::oilFlowActiveGridBytes()==5084&&vl::oilFlowReservedGridBytes()==5084,"FAST residency must shrink");
 require(!vl::beginOilFlow(0,3,Variant::Exact),"invalid preset admitted");
 require(!vl::beginOilFlow(0,0,static_cast<Variant>(99)),"invalid model admitted");
 require(vl::oilFlowMatches(23,1,Variant::Fast),"invalid request damaged previous state");
 vl::renderOilFlowPrepared(guard.data(),-1,0,1,1);vl::renderOilFlowPrepared(guard.data(),319,0,2,1);
 vl::renderOilFlowPrepared(guard.data(),0,239,1,2);vl::renderOilFlowPrepared(guard.data(),0,0,0,1);
 vl::renderOilFlowPrepared(nullptr,0,0,1,1);
 require(std::all_of(guard.begin(),guard.end(),[](uint16_t p){return p==0xbeef;}),"invalid raster writes");
 require(vl::beginOilFlow(17,0,Variant::Exact),"partial admission");
 const unsigned rows=vl::oilFlowGridRows();
 vl::prepareOilFlowRows(0,rows+1);require(!vl::finishOilFlow(),"invalid rows completed frame");
 vl::prepareOilFlowRows(0,rows/2);require(!vl::finishOilFlow(),"partial rows completed frame");
 vl::renderOilFlowPrepared(guard.data(),0,0,4,4);
 require(std::all_of(guard.begin(),guard.end(),[](uint16_t p){return p==0xbeef;}),"unfinished raster writes");
 vl::prepareOilFlowRows(rows/2,rows);require(vl::finishOilFlow(),"remaining rows rejected");
 require(vl::finishOilFlow(),"cached finish rejected");
 vl::renderOilFlowPrepared(after.data(),0,0,320,240);require(after==old,"recovered exact frame mismatch");
 require(!vl::beginOilFlow(17,0,Variant::Exact)&&vl::oilFlowMatches(17,0,Variant::Exact),"cache miss");
}
void checks(){
 Image original(Pixels),image(Pixels);
 const uint32_t historical[]={0x3db6142eU,0xe8d39a2eU,0x6418ae66U};
 for(unsigned preset=0;preset<3;++preset){
  for(uint32_t frame:{0U,1U,17U,56U,99U,142U,255U,1536U,65535U,1048574U,1048575U,1048576U,UINT32_MAX}){
   vl::oil_predecessor::renderOilFlow(original.data(),0,0,320,240,frame,preset);
   if(frame==17)require(fnv(original)==historical[preset],"frozen predecessor historical hash");
   for(unsigned model=0;model<4;++model){
    const Variant variant=static_cast<Variant>(model);render(image,frame,preset,variant);
    if(model<2)require(image==original,"reference/exact mismatch against frozen predecessor");
    testCropAndThreads(image,frame,preset,variant);
    if(frame==17||frame==56||frame==99||frame==142)
     std::printf("VCR_NATIVE_HASH,variant=%s,preset=%u,frame=%u,fnv32=%08x\n",vl::oilFlowVariantName(variant),preset,frame,fnv(image));
   }
  }
 }
 testFailureAndBounds();
 std::printf("PASS,vcr-oil-gates,count=%u,frozen_predecessor=20dc3aafe921455482ca889df9d8e634eac41312,exact_full_frame_comparisons=78\n",gates);
 std::puts("PASS,all-vcr-oil-checks");
}
} // namespace
int main(int argc,char** argv){
 try{
  if(argc!=1)throw std::runtime_error("usage: vcr_oil_check");
  (void)argv;checks();return 0;
 }catch(const std::exception& e){std::fprintf(stderr,"FAIL,vcr-oil,%s\n",e.what());return 1;}
}
