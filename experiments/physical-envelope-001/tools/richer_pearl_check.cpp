// Pearl optimization compared with the immutable candidate-002 renderer.
#include "../src/richer_surfaces.h"
#include "../src/richer_effects.h"
#include "../src/richer_lut.h"
#include "../src/retro_showcase_dispatch.h"
#include <array>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <vector>

namespace vl {
void renderRicherSurfacesOracle(uint16_t*,int,int,int,int,uint32_t,unsigned,const RicherParams&);
}
namespace {
constexpr int W=320,H=240;
int fail(const char* reason) {std::fprintf(stderr,"PEARL_FAIL,%s\n",reason);return 1;}
}
int main(int argc,char** argv) {
    if(argc!=2)return fail("pass retained lineup-host reference directory");
    if(!vl::initializeRicherPolarLut())return fail("polar copy allocation failed");
    const std::array<vl::RicherParams,5> params={vl::richerDefaults(),
        vl::RicherParams{65535,64,8,255,255,0},vl::RicherParams{1,1024,1,127,0,1},
        vl::RicherParams{8192,512,4,192,64,0},vl::RicherParams{0,256,0,0,128,0}};
    const uint32_t ticks[]={0,17,120,511,1023,0x7fffffffU,0x80000000U,0xffffffffU};
    std::vector<uint16_t> actual(W*H),original(W*H),tiled(W*H),offset(37*9+2,0xa55a);
    size_t frameChecks=0,tileChecks=0,baselineChecks=0;
    for(bool sram:{false,true}) {
        if(!vl::selectRicherPolarLut(sram))return fail("table selection failed");
        for(const auto& p:params)for(uint32_t tick:ticks) {
            // Other-scene calls first deliberately invalidate the full cache.
            vl::renderRicherSurfaces(actual.data(),0,0,W,H,tick,0,p);
            vl::renderRicherSurfacesOracle(original.data(),0,0,W,H,tick,14,p);
            vl::renderRicherSurfaces(actual.data(),0,0,W,H,tick,14,p);
            if(actual!=original)return fail("optimized Pearl differs from candidate002 oracle");
            ++frameChecks;
            for(int rows:{4,8,16}) {
                for(int y=0;y<H;y+=rows)
                    vl::renderRicherSurfaces(tiled.data()+y*W,0,y,W,rows,tick,14,p);
                if(tiled!=original)return fail("optimized tile split differs");
                ++tileChecks;
            }
            vl::renderRicherSurfaces(offset.data()+1,37,29,37,9,tick,14,p);
            for(int y=0;y<9;++y)for(int x=0;x<37;++x)
                if(offset[1+y*37+x]!=original[(y+29)*W+x+37])return fail("offset tile differs");
            if(offset.front()!=0xa55a||offset.back()!=0xa55a)return fail("tile guard changed");
            // A same-tick live parameter edit must rebuild the angular cache.
            auto alternate=p;alternate.amount^=255;alternate.hue^=127;alternate.phase^=0x4000;
            vl::renderRicherSurfaces(tiled.data(),0,0,W,H,tick,14,alternate);
            vl::renderRicherSurfaces(actual.data(),0,0,W,H,tick,14,p);
            if(actual!=original)return fail("same-tick parameter revisit differs");
        }
        vl::richerParams()=vl::richerDefaults();
        for(unsigned scene=0;scene<vl::kRetroShowcaseCount;++scene) {
            vl::renderRetroShowcase(actual.data(),0,0,W,H,17,scene);
            char name[128];std::snprintf(name,sizeof(name),"id%03u-%s-frame17.rgb565le",scene,vl::retroShowcaseInfo(scene)->name);
            std::ifstream file(std::filesystem::path(argv[1])/name,std::ios::binary);
            if(!file)return fail("baseline reference missing");
            const std::vector<unsigned char> raw{std::istreambuf_iterator<char>(file),{}};
            if(raw.size()!=W*H*2)return fail("baseline reference has wrong size");
            for(size_t i=0;i<actual.size();++i)
                if((static_cast<unsigned>(raw[i*2])|(static_cast<unsigned>(raw[i*2+1])<<8))!=actual[i])
                    return fail("108-scene retained reference differs");
            ++baselineChecks;
        }
    }
    std::printf("PEARL_RESULT,PASS,oracle_frames=%zu,tile_checks=%zu,retained_reference_frames=%zu,modes=FLASH+SRAM,angle_bytes=3072\n",frameChecks,tileChecks,baselineChecks);
}
