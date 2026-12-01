#include "../src/oil_flow.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>
namespace {
constexpr size_t N=320U*240U;
void require(bool b,const char* message){if(!b)throw std::runtime_error(message);}
uint32_t fnv(const std::vector<uint16_t>& p){uint32_t h=2166136261U;for(uint16_t v:p){h=(h^(v&255U))*16777619U;h=(h^(v>>8))*16777619U;}return h;}
void write(const std::string& path,const std::vector<uint16_t>& p){std::ofstream o(path,std::ios::binary);for(uint16_t v:p){const char b[2]={static_cast<char>(v&255U),static_cast<char>(v>>8)};o.write(b,2);}require(o.good(),"raw output failed");}
}
int main(int argc,char** argv){
 try{
  std::vector<uint16_t> full(N),tile(N),replay(N);
  for(unsigned p=0;p<3;++p)for(uint32_t frame:{0U,1U,17U,255U,1536U,0xffffffffU}){
   vl::renderOilFlow(full.data(),0,0,320,240,frame,p);
   for(int rows:{4,8,16}){for(int y=0;y<240;y+=rows)vl::renderOilFlow(tile.data()+static_cast<size_t>(y)*320,0,y,320,rows,frame,p);require(full==tile,"tile equality failed");}
   std::vector<uint16_t> crop(31U*13U+2U,0xdead);vl::renderOilFlow(crop.data()+1,19,27,31,13,frame,p);
   require(crop.front()==0xdead&&crop.back()==0xdead,"crop guard changed");
   for(int y=0;y<13;++y)for(int x=0;x<31;++x)require(crop[1U+static_cast<size_t>(y)*31+x]==full[static_cast<size_t>(y+27)*320+x+19],"crop equality failed");
   vl::renderOilFlow(replay.data(),0,0,320,240,frame^987U,(p+1)%3);
   vl::renderOilFlow(replay.data(),0,0,320,240,frame,p);require(full==replay,"replay failed");
   std::printf("FLOW_NATIVE_HASH,preset=%u,frame=%u,fnv32=%08x\n",p,frame,fnv(full));
  }
  std::vector<uint16_t> guard(5,0x1234);vl::renderOilFlow(guard.data(),-1,0,1,1,17,0);vl::renderOilFlow(guard.data(),319,0,2,1,17,0);vl::renderOilFlow(guard.data(),0,239,1,2,17,0);vl::renderOilFlow(guard.data(),0,0,1,1,17,3);vl::renderOilFlow(nullptr,0,0,1,1,17,0);
  require(std::all_of(guard.begin(),guard.end(),[](uint16_t x){return x==0x1234;}),"invalid rectangle/preset wrote output");
  std::printf("PASS,oil-flow-state,bytes=%zu,allocation=model-transition-only,layout=dynamic_fields_v1,pointer_bytes=%zu,size_t_bytes=%zu,active_grid_bytes=%zu,reserved_grid_bytes=%zu\n",vl::oilFlowStateBytes(),sizeof(void*),sizeof(size_t),vl::oilFlowActiveGridBytes(),vl::oilFlowReservedGridBytes());
  if(argc==3&&std::string(argv[1])=="--preview")for(unsigned p=0;p<3;++p){
   vl::renderOilFlow(full.data(),0,0,320,240,17,p);char still[80];std::snprintf(still,sizeof(still),"-p%u-frame17.rgb565le",p);write(std::string(argv[2])+still,full);
   for(unsigned i=0;i<72;++i){vl::renderOilFlow(full.data(),0,0,320,240,i*16U,p);char file[80];std::snprintf(file,sizeof(file),"-p%u-f%03u.rgb565le",p,i);write(std::string(argv[2])+file,full);}
  }
  else require(argc==1,"usage: oil_flow_check [--preview prefix]");
  std::puts("PASS,all-oil-flow-checks");return 0;
 }catch(const std::exception& e){std::fprintf(stderr,"FAIL,oil-flow,%s\n",e.what());return 1;}
}
