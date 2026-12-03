// Exact FLASH/SRAM table and full-lineup equivalence, independent of timing.
#include "../src/richer_lut.h"
#include "../src/hq_kit.h"
#include "../src/richer_effects.h"
#include "../src/retro_showcase_dispatch.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <vector>

namespace {
constexpr int W=320,H=240;
bool same(vl::hq::PolarSample a,vl::hq::PolarSample b) {
    return a.r_q4==b.r_q4 && a.angle==b.angle && a.depth==b.depth;
}
bool fail(const char* reason) {std::fprintf(stderr,"LUT_FAIL,%s\n",reason);return false;}
}

int main(int argc,char** argv) {
    if(vl::richerPolarLutEnabled())return !fail("boot selection must be FLASH");
    if(vl::selectRicherPolarLut(true))return !fail("uninitialized SRAM selection accepted");
    if(vl::richerPolarLutEnabled())return !fail("failed selection changed pointer");
    const auto* flash=vl::richerPolarTable();
    if(flash!=vl::hq::kPolar)return !fail("boot pointer differs from immutable source");
    if(vl::richerPolarLutMemoryBytes()!=0)return !fail("uninitialized table reported allocated memory");
#if defined(VLAB_RICHER_LUT_FORCE_ALLOC_FAILURE)
    if(vl::initializeRicherPolarLut())return !fail("forced allocation failure succeeded");
    if(vl::initializeRicherPolarLut())return !fail("failed initialization retried or published a table");
    if(vl::richerPolarLutMemoryBytes()!=0)return !fail("failed allocation reported memory use");
    if(vl::selectRicherPolarLut(true))return !fail("failed allocation permitted SRAM selection");
    if(vl::richerPolarTable()!=flash||vl::richerPolarLutEnabled())return !fail("failed allocation changed FLASH fallback");
    if(!vl::selectRicherPolarLut(false))return !fail("FLASH fallback selection failed");
    std::printf("LUT_ALLOC_FAILURE_RESULT,PASS,allocated_bytes=0,flash_fallback=1,no_retry=1\n");
    return 0;
#endif
    if(!vl::initializeRicherPolarLut())return !fail("initialization failed");
    if(vl::richerPolarLutEnabled())return !fail("initialization changed selected mode");
    if(vl::richerPolarLutMemoryBytes()!=76800)return !fail("wrong allocated byte count");
    std::vector<vl::hq::PolarSample> samples(W*H);
    for(int y=0;y<H;++y)for(int x=0;x<W;++x)samples[y*W+x]=vl::hq::polarAt(x,y);
    if(!vl::selectRicherPolarLut(true)||!vl::richerPolarLutEnabled())return !fail("SRAM select failed");
    const auto* internal=vl::richerPolarTable();
    if(internal==flash || std::memcmp(internal,flash,76800))return !fail("copy bytes differ");
    if(!vl::initializeRicherPolarLut() || internal!=vl::richerPolarTable())return !fail("repeat init changed pointer");
    size_t pointChecks=0,rowChecks=0;
    for(int y=0;y<H;++y) {
        for(int x=0;x<W;++x) {
            if(!same(samples[y*W+x],vl::hq::polarAt(x,y)))return !fail("polarAt differs");
            ++pointChecks;
        }
        bool rowValid=true;
        vl::hq::polarRow(0,W,y,[&](int x,vl::hq::PolarSample value){
            if(!same(value,samples[y*W+x]))rowValid=false;
            ++rowChecks;
        });
        if(!rowValid)return !fail("polarRow differs");
    }
    std::vector<uint16_t> reference(W*H),actual(W*H),tiled(W*H);
    size_t frames=0,tiles=0,preserved=0;
    vl::richerParams()=vl::richerDefaults();
    for(unsigned scene=0;scene<vl::kRetroShowcaseCount;++scene) {
        for(uint32_t tick:{17U,120U}) {
            vl::selectRicherPolarLut(false);
            vl::renderRetroShowcase(reference.data(),0,0,W,H,tick,scene);
            vl::selectRicherPolarLut(true);
            vl::renderRetroShowcase(actual.data(),0,0,W,H,tick,scene);
            if(actual!=reference) {std::fprintf(stderr,"LUT_FRAME_FAIL,id=%u,tick=%u\n",scene,tick);return 1;}
            ++frames;
            for(int rows:{4,8,16}) {
                for(int y=0;y<H;y+=rows)
                    vl::renderRetroShowcase(tiled.data()+y*W,0,y,W,rows,tick,scene);
                if(tiled!=reference)return !fail("SRAM tiled frame differs from FLASH full frame");
                ++tiles;
            }
            if(argc>1 && tick==17) {
                char filename[128];
                std::snprintf(filename,sizeof(filename),"id%03u-%s-frame17.rgb565le",scene,vl::retroShowcaseInfo(scene)->name);
                std::ifstream input(std::filesystem::path(argv[1])/filename,std::ios::binary);
                if(!input)return !fail("baseline raw reference missing");
                const std::vector<unsigned char> raw{std::istreambuf_iterator<char>(input),{}};
                if(raw.size()!=W*H*2)return !fail("baseline raw reference length differs");
                for(size_t i=0;i<actual.size();++i)
                    if((static_cast<unsigned>(raw[2*i])|(static_cast<unsigned>(raw[2*i+1])<<8))!=actual[i])
                        return !fail("SRAM frame differs from candidate001 host reference");
                ++preserved;
            }
        }
    }
    vl::selectRicherPolarLut(false);
    if(vl::richerPolarLutEnabled()||vl::richerPolarTable()!=flash)return !fail("FLASH restore failed");
    std::printf("LUT_RESULT,PASS,allocated_bytes=%zu,point_checks=%zu,row_checks=%zu,frame_checks=%zu,tile_checks=%zu,candidate001_reference_frames=%zu\n",
                vl::richerPolarLutMemoryBytes(),pointChecks,rowChecks,frames,tiles,preserved);
}
