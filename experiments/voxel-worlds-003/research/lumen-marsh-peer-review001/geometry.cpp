// Compile the ACTUAL frozen module, exposing its internal route solely in this
// review TU. No copied route/projection implementation and no source edits.
#include "../../prototype-lumen-marsh001/src/lumen_marsh.cpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <thread>
#include <vector>
using namespace visions;using namespace visions::population;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL geometry line%d: %s\n",__LINE__,#x);std::abort();}}while(0)
int main(){unsigned clearance=0,coverage=0,concurrent=0;
 for(unsigned preset=0;preset<3;++preset)for(bool oracle:{false,true}){
  LumenWork work{};std::unique_ptr<Scene> scene(makeLumenMarsh(oracle,&work));std::vector<uint8_t> bytes(101376+64,0xa5);Arena arena(bytes.data()+32,101376);CHECK(scene->init(arena,0x4c554d4e,preset));auto* height=bytes.data()+32;auto* image=height+24576;
  if(!oracle)for(uint32_t y=0;y<32768;++y){const int x=route(y);CHECK(x>=56*256&&x<=72*256&&x==route(y+32768));CHECK(height[(y>>8)*128+((unsigned(x)>>8)&127)]==12);++clearance;}
  const int horizons[]={-1,32,144};const float eyes[]={.5f,0,1};
  for(unsigned pose=0;pose<3;++pose){Parameters params{.5f,eyes[pose]};scene->setHorizonRow(int16_t(horizons[pose]),params);const auto before=scene->stateHash();std::vector<uint8_t> expected(image,image+76800);
   for(unsigned i=0;i<76800;++i)image[i]^=255;work={};scene->setHorizonRow(int16_t(horizons[pose]),params);CHECK(work.pixels==76800&&work.projections==1&&std::equal(expected.begin(),expected.end(),image)&&scene->stateHash()==before);++coverage;
   const Palette palette=lumenMarshPalette(preset);RenderContext rc{palette,params,int16_t(horizons[pose])};std::vector<uint16_t> serial(76800),parallel(76800+32,0xcafe);for(int y=0;y<240;++y)scene->renderSpan(0,y,320,serial.data()+y*320,rc);
   auto rows=[&](int parity){for(int y=parity;y<240;y+=2)scene->renderSpan(0,y,320,parallel.data()+16+y*320,rc);};std::thread worker([&]{rows(1);});rows(0);worker.join();CHECK(std::equal(serial.begin(),serial.end(),parallel.begin()+16));CHECK(scene->stateHash()==before);for(unsigned i=0;i<16;++i)CHECK(parallel[i]==0xcafe&&parallel[76816+i]==0xcafe);++concurrent;
  }
  for(unsigned i=0;i<32;++i)CHECK(bytes[i]==0xa5&&bytes[bytes.size()-1-i]==0xa5);
 }
 std::printf("PASS actual-module fractional-route-water-checks=%u pixel-coverage-reprojections=%u concurrent-pure-RGB565-renders=%u; allpresets/directfast/eye-horizonextremes\n",clearance,coverage,concurrent);
 std::printf("CAMERA convention parameter_horizontal_focal=%d doubled_pixel_offset=true effective_horizontal_focal=128 vertical_height_focal=%d vertical_physical_focal_for_quarterheight=256; doc precision note, not a safety failure\n",kHorizontalFocal,kFocal);
}
