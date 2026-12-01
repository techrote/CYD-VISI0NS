// Native-host matched workload study; these times are not ESP32 predictions.
#include "../src/oil_flow.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>
#if defined(__unix__)
#include <sys/utsname.h>
#endif
#ifndef __VERSION__
#define __VERSION__ "unknown"
#endif
#ifndef VCR_BENCH_FLAGS
#define VCR_BENCH_FLAGS "UNRECORDED"
#endif
namespace vl { namespace oil_predecessor {
void prepareOilFlow(uint32_t,unsigned);
void renderOilFlow(uint16_t*,int,int,int,int,uint32_t,unsigned);
} }
namespace {
using Variant=vl::OilFlowVariant;
using Image=std::vector<uint16_t>;
using Clock=std::chrono::steady_clock;
constexpr size_t Pixels=320U*240U;
void require(bool b,const char* message){if(!b)throw std::runtime_error(message);}
uint32_t fnv(const Image& image){uint32_t h=2166136261U;for(uint16_t p:image){h=(h^(p&255U))*16777619U;h=(h^(p>>8))*16777619U;}return h;}
void render(Image& image,uint32_t frame,unsigned preset,Variant model){
 vl::prepareOilFlowVariant(frame,preset,model);
 require(vl::oilFlowMatches(frame,preset,model),"model preparation failed");
 vl::renderOilFlowPrepared(image.data(),0,0,320,240);
}
void writeRaw(const std::string& path,const Image& image){
 std::ofstream out(path,std::ios::binary);for(uint16_t p:image){char b[2]={static_cast<char>(p&255U),static_cast<char>(p>>8)};out.write(b,2);}require(out.good(),"preview output failed");
}
void previews(const std::string& prefix){
 Image image(Pixels);
 for(unsigned preset=0;preset<3;++preset)for(unsigned model:{0U,2U,3U}){
  const Variant variant=static_cast<Variant>(model);
  for(unsigned i=0;i<48;++i){
   const unsigned frame=17+i*3;render(image,frame,preset,variant);
   char file[120];std::snprintf(file,sizeof(file),"-%s-p%u-f%03u.rgb565le",vl::oilFlowVariantName(variant),preset,i);
   writeRaw(prefix+file,image);
   std::printf("VCR_PREVIEW,variant=%s,preset=%u,sample=%u,frame=%u,fnv32=%08x\n",vl::oilFlowVariantName(variant),preset,i,frame,fnv(image));
  }
 }
}
double us(Clock::time_point a,Clock::time_point b){return std::chrono::duration<double,std::micro>(b-a).count();}
double median(std::vector<double> v){std::sort(v.begin(),v.end());return v[v.size()/2];}
const char* modelName(int model){return model<0?"frozen-predecessor":vl::oilFlowVariantName(static_cast<Variant>(model));}
void benchmark(){
 Image image(Pixels);constexpr unsigned iterations=41,warmFrames=2;
 struct Sample{int model;unsigned preset,rep,order,tick;double generation,raster,total;uint32_t hash;};
 std::vector<Sample> samples;
#if defined(__unix__)
 struct utsname machine{};
 require(uname(&machine)==0,"host machine metadata unavailable");
 const char* arch=machine.machine;const char* os=machine.sysname;const char* release=machine.release;
#else
 const char* arch="unspecified";const char* os="non-unix";const char* release="unspecified";
#endif
 std::printf("{\"kind\":\"host-oil-environment\",\"compiler\":\"%s\",\"flags\":\"%s\",\"architecture\":\"%s\",\"os\":\"%s\",\"os_release\":\"%s\",\"pointer_bits\":%zu,\"clock\":\"steady_clock\",\"model_order\":\"rotated-per-repetition\",\"physical\":false}\n",__VERSION__,VCR_BENCH_FLAGS,arch,os,release,sizeof(void*)*8U);
 for(unsigned preset=0;preset<3;++preset)for(unsigned rep=0;rep<iterations;++rep){
  const unsigned tick=100+rep*3;
  for(unsigned order=0;order<5;++order){
   const int model=int((order+rep+preset)%5)-1;
   for(unsigned warm=0;warm<warmFrames;++warm){
    if(model<0)vl::oil_predecessor::renderOilFlow(image.data(),0,0,320,240,tick-warmFrames+warm,preset);
    else render(image,tick-warmFrames+warm,preset,static_cast<Variant>(model));
   }
   const auto a=Clock::now();
   if(model<0)vl::oil_predecessor::prepareOilFlow(tick,preset);
   else vl::prepareOilFlowVariant(tick,preset,static_cast<Variant>(model));
   const auto b=Clock::now();
   if(model<0)vl::oil_predecessor::renderOilFlow(image.data(),0,0,320,240,tick,preset);
   else vl::renderOilFlowPrepared(image.data(),0,0,320,240);
   const auto c=Clock::now();
   samples.push_back({model,preset,rep,order,tick,us(a,b),us(b,c),us(a,c),fnv(image)});
  }
 }
 for(const auto& s:samples)
  std::printf("{\"kind\":\"host-oil-sample\",\"variant\":\"%s\",\"preset\":%u,\"rep\":%u,\"order\":%u,\"frame\":%u,\"generation_us\":%.3f,\"raster_us\":%.3f,\"whole_us\":%.3f,\"fnv32\":\"%08x\"}\n",modelName(s.model),s.preset,s.rep,s.order,s.tick,s.generation,s.raster,s.total,s.hash);
 for(unsigned preset=0;preset<3;++preset)for(int model=-1;model<4;++model){
  std::vector<double> generation,raster,total;
  for(const auto& s:samples)if(s.preset==preset&&s.model==model){generation.push_back(s.generation);raster.push_back(s.raster);total.push_back(s.total);}
  std::printf("{\"kind\":\"host-oil-timing\",\"variant\":\"%s\",\"preset\":%u,\"pixels\":76800,\"iterations\":%u,\"warm_frames_per_model_switch\":%u,\"generation_median_us\":%.3f,\"raster_median_us\":%.3f,\"whole_median_us\":%.3f,\"grid_bytes\":%u,\"physical\":false}\n",modelName(model),preset,iterations,warmFrames,median(generation),median(raster),median(total),model==2?5084U:19764U);
 }
}
} // namespace
int main(int argc,char** argv){
 try{
  if(argc==2&&std::string(argv[1])=="--benchmark")benchmark();
  else if(argc==3&&std::string(argv[1])=="--preview")previews(argv[2]);
  else throw std::runtime_error("usage: vcr_oil_study --benchmark | --preview output-prefix");
  return 0;
 }catch(const std::exception& e){std::fprintf(stderr,"FAIL,vcr-oil-study,%s\n",e.what());return 1;}
}
