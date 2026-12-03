#include "../src/richer_fields.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
#include <string>
#include <vector>

static uint32_t hash(const std::vector<uint16_t>& pixels) {
    uint32_t h=2166136261U;
    for(uint16_t p:pixels) {h=(h^static_cast<uint8_t>(p))*16777619U;h=(h^static_cast<uint8_t>(p>>8))*16777619U;}
    return h;
}
static bool tiled(unsigned scene,uint32_t tick,const vl::RicherParams& params) {
    constexpr int width=320,height=240;
    std::vector<uint16_t> full(width*height),tile(width*16),split(width*height);
    vl::renderRicherFields(full.data(),0,0,width,height,tick,scene,params);
    for(int rows: {4,8,16}) {
        for(int y=0;y<height;y+=rows) {
            vl::renderRicherFields(tile.data(),0,y,width,rows,tick,scene,params);
            std::copy_n(tile.data(),width*rows,split.data()+y*width);
        }
        if(full!=split)return false;
    }
    // Non-strip, offset rect catches local-coordinate bugs and canary overruns.
    std::vector<uint16_t> offset(37*9+2,0xa55a);
    vl::renderRicherFields(offset.data()+1,19,73,37,9,tick,scene,params);
    if(offset.front()!=0xa55a||offset.back()!=0xa55a)return false;
    for(int y=0;y<9;++y)for(int x=0;x<37;++x)
        if(offset[1+y*37+x]!=full[(73+y)*320+19+x])return false;
    return true;
}
static void ppm(const std::string& path,const std::vector<uint16_t>& pixels) {
    std::ofstream out(path,std::ios::binary);out<<"P6\n320 240\n255\n";
    for(uint16_t p:pixels) { const char rgb[3]={static_cast<char>(((p>>11)&31)*255/31),
        static_cast<char>(((p>>5)&63)*255/63),static_cast<char>((p&31)*255/31)};out.write(rgb,3); }
}
int main(int argc,char** argv) {
    const std::string output=argc>1?argv[1]:".";
    std::vector<uint16_t> pixels(320*240),later(320*240);
    std::set<uint32_t> unique;
    for(unsigned scene=0;scene<18;++scene) {
        auto p=vl::richerDefaults();
        const uint32_t ticks[]={0,17,120,0xffffffffU};
        for(uint32_t tick:ticks)if(!tiled(scene,tick,p)) {std::printf("FAIL tile %u %u\n",scene,tick);return 1;}
        vl::renderRicherFields(pixels.data(),0,0,320,240,17,scene,p);
        vl::renderRicherFields(later.data(),0,0,320,240,120,scene,p);
        const uint32_t h=hash(pixels),future=hash(later);
        if(h==future){std::printf("FAIL static %u\n",scene);return 1;}
        if(!unique.insert(h).second){std::printf("FAIL duplicate %u\n",scene);return 1;}
        const std::set<uint16_t> colors(pixels.begin(),pixels.end());
        if(colors.size()<50){std::printf("FAIL low colors %u %zu\n",scene,colors.size());return 1;}
        ppm(output+"/field-"+std::to_string(scene)+".ppm",pixels);
        ppm(output+"/field-"+std::to_string(scene)+"-later.ppm",later);
        // Parameter extremes + a changed hue/speed/phase validate cache keys.
        for(int scale: {64,256,1024}) {
            p={65535,static_cast<uint16_t>(scale),8,255,255,1};
            if(!tiled(scene,0xffffffffU,p)){std::printf("FAIL extremes %u\n",scene);return 1;}
        }
        auto fixed=vl::richerDefaults();fixed.speed=0;
        vl::renderRicherFields(pixels.data(),0,0,320,240,0,scene,fixed);
        vl::renderRicherFields(later.data(),0,0,320,240,1234,scene,fixed);
        if(pixels!=later){std::printf("FAIL speed0 %u\n",scene);return 1;}
        std::printf("FIELDS,id=%u,name=%s,hash=%08x,later=%08x,colors=%zu,tiles=PASS,extremes=PASS\n",
                    scene,vl::richerFieldsName(scene),h,future,colors.size());
    }
    auto p=vl::richerDefaults();uint16_t canary=0x1234;
    vl::renderRicherFields(&canary,-1,0,1,1,0,0,p);
    vl::renderRicherFields(&canary,0,0,1,1,0,18,p);
    vl::renderRicherFields(&canary,319,239,2,2,0,0,p);
    if(canary!=0x1234)return 1;
    std::puts("RICHER_FIELDS_CHECK=PASS,scenes=18,tiles=4/8/16+offset,tick_wrap=PASS,speed0=PASS");
}
