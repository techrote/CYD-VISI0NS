#include "../src/richer_surfaces.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

namespace {
constexpr int W=320,H=240;
uint32_t hashFrame(const std::vector<uint16_t>& data) {
    uint32_t h=2166136261U;
    for (uint16_t p:data) { h=(h^static_cast<uint8_t>(p))*16777619U; h=(h^static_cast<uint8_t>(p>>8))*16777619U; }
    return h;
}
void ppm(const std::filesystem::path& path,const std::vector<uint16_t>& frame) {
    FILE* out=std::fopen(path.string().c_str(),"wb");
    if (!out) std::exit(3);
    std::fprintf(out,"P6\n320 240\n255\n");
    for (uint16_t p:frame) {
        const uint8_t rgb[3]={static_cast<uint8_t>(((p>>11)&31)*255/31),static_cast<uint8_t>(((p>>5)&63)*255/63),static_cast<uint8_t>((p&31)*255/31)};
        std::fwrite(rgb,1,3,out);
    }
    std::fclose(out);
}
}
int main(int argc,char** argv) {
    const std::filesystem::path output=argc>1?argv[1]:"";
    if (!output.empty()) std::filesystem::create_directories(output);
    std::vector<uint16_t> full(W*H),tiled(W*H),other(W*H),scratch(W*H+2,0xA55A);
    const std::array<vl::RicherParams,5> cases={vl::richerDefaults(),vl::RicherParams{65535,64,8,255,255,0},vl::RicherParams{1,1024,1,127,0,1},vl::RicherParams{8192,512,4,192,64,0},vl::RicherParams{0,256,0,0,128,0}};
    const uint32_t ticks[]={0,17,63,511,1023,0xffffffffU};
    size_t comparisons=0;
    std::set<uint32_t> scenes;
    for (unsigned id=0;id<18;++id) {
        for (const auto& p:cases) for (uint32_t tick:ticks) {
            vl::renderRicherSurfaces(full.data(),0,0,W,H,tick,id,p);
            for (int rows:{4,8,16}) {
                for (int y=0;y<H;y+=rows) vl::renderRicherSurfaces(tiled.data()+y*W,0,y,W,rows,tick,id,p);
                if (full!=tiled) {std::fprintf(stderr,"TILE FAIL,id=%u,tick=%u,rows=%d\n",id,tick,rows);return 1;}
                ++comparisons;
            }
            vl::renderRicherSurfaces(scratch.data()+1,37,29,37,9,tick,id,p);
            for (int y=0;y<9;++y) for (int x=0;x<37;++x)
                if (scratch[1+y*37+x]!=full[(29+y)*W+37+x]) {std::fprintf(stderr,"OFFSET FAIL\n");return 1;}
            if (scratch[0]!=0xA55A || scratch[1+37*9]!=0xA55A) {std::fprintf(stderr,"GUARD FAIL\n");return 1;}
            std::fill(scratch.begin(),scratch.end(),0xA55A);
            // Re-render with a different tuple then revisit same tick, checking cache invalidation.
            auto alternate=p;alternate.hue^=127;alternate.amount^=255;
            vl::renderRicherSurfaces(other.data(),0,0,W,H,tick,id,alternate);
            vl::renderRicherSurfaces(tiled.data(),0,0,W,H,tick,id,p);
            if (full!=tiled) {std::fprintf(stderr,"CACHE FAIL\n");return 1;}
        }
        auto p=vl::richerDefaults();
        vl::renderRicherSurfaces(full.data(),0,0,W,H,17,id,p);
        const uint32_t a=hashFrame(full);
        scenes.insert(a);
        vl::renderRicherSurfaces(other.data(),0,0,W,H,63,id,p);
        const uint32_t b=hashFrame(other);
        if (a==b) {std::fprintf(stderr,"MOTION FAIL,id=%u\n",id);return 1;}
        p.quality=1;
        vl::renderRicherSurfaces(tiled.data(),0,0,W,H,17,id,p);
        if (full!=tiled) {std::fprintf(stderr,"QUALITY ALIAS FAIL\n");return 1;}
        const std::set<uint16_t> colors(full.begin(),full.end());
        std::printf("SURFACE,id=%u,name=%s,hash17=%08x,hash63=%08x,colors=%zu\n",id,vl::richerSurfacesName(id),a,b,colors.size());
        if (!output.empty()) {
            char filename[96];std::snprintf(filename,sizeof(filename),"%02u-%s.ppm",id,vl::richerSurfacesName(id));
            ppm(output/filename,full);
        }
    }
    if (scenes.size()!=18) {std::fprintf(stderr,"DISTINCT SCENE FAIL\n");return 1;}
    // All invalid tiles/scene IDs must leave the output untouched.
    const auto initial=scratch;
    vl::renderRicherSurfaces(scratch.data(),-1,0,8,8,0,0,vl::richerDefaults());
    vl::renderRicherSurfaces(scratch.data(),319,239,2,2,0,0,vl::richerDefaults());
    vl::renderRicherSurfaces(scratch.data(),0,0,8,8,0,18,vl::richerDefaults());
    vl::renderRicherSurfaces(nullptr,0,0,8,8,0,0,vl::richerDefaults());
    if (scratch!=initial) return 1;
    std::printf("SURFACE_RESULT,PASS,scenes=18,tile_comparisons=%zu,params=5,ticks=6,offset=37x9,quality1=exact-alias\n",comparisons);
}
