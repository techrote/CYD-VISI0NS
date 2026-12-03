// Compare candidate-002's frozen field object against the half-rate phase fix.
// Build the frozen source separately with -DrenderRicherFields=renderRicherFieldsOld
// -DricherFieldsName=richerFieldsNameOld; pass its object when linking this tool.
#include "../src/richer_fields.h"
#include "../src/hq_kit.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

namespace vl {
void renderRicherFieldsOld(uint16_t*,int,int,int,int,uint32_t,unsigned,const RicherParams&);
}
namespace {
constexpr size_t N=320U*240U;
using Image=std::vector<uint16_t>;
using Render=void(*)(uint16_t*,int,int,int,int,uint32_t,unsigned,const vl::RicherParams&);
uint32_t fnv(const Image& p) {
    uint32_t hash=2166136261U;
    for(uint16_t x:p){hash=(hash^static_cast<uint8_t>(x))*16777619U;hash=(hash^static_cast<uint8_t>(x>>8))*16777619U;}
    return hash;
}
Image frame(Render render,unsigned id,uint32_t tick,const vl::RicherParams& p) {
    Image pixels(N);render(pixels.data(),0,0,320,240,tick,id,p);return pixels;
}
struct Difference { double rgb_mae; unsigned changed,max_channel; };
Difference difference(const Image& a,const Image& b) {
    uint64_t total=0;unsigned changed=0,max_channel=0;
    for(size_t i=0;i<N;++i) {
        changed+=a[i]!=b[i];
        const unsigned av[3]={((a[i]>>11)&31U)*255/31,((a[i]>>5)&63U)*255/63,(a[i]&31U)*255/31};
        const unsigned bv[3]={((b[i]>>11)&31U)*255/31,((b[i]>>5)&63U)*255/63,(b[i]&31U)*255/31};
        for(int k=0;k<3;++k){const unsigned d=av[k]>bv[k]?av[k]-bv[k]:bv[k]-av[k];total+=d;max_channel=std::max(max_channel,d);}
    }
    return {static_cast<double>(total)/(N*3),changed,max_channel};
}
// Separate expression for the problematic half-rate component. It does not use
// the renderer's cached axes or draw template, so masking errors remain visible.
Image apertureOracle(uint32_t tick,const vl::RicherParams& p,unsigned mask) {
    Image out(N);const unsigned time=((p.phase>>6)+tick*static_cast<unsigned>(p.speed))&mask;
    const int scale=vl::hq::clampInt(p.scale_q8,64,1024);
    for(int y=0;y<240;++y)for(int x=0;x<320;++x) {
        const auto polar=vl::hq::polarAt(x,y);
        const int radius=(polar.r_q4*scale)>>10;
        const int first=vl::hq::sinQ12(static_cast<uint32_t>(polar.angle*3+radius)-time)>>5;
        const int second=vl::hq::sinQ12(static_cast<uint32_t>(polar.angle*3-(radius>>1))+(time>>1))>>5;
        const int z=128+(first>>1)+(second>>1);
        out[static_cast<size_t>(y)*320+x]=vl::hq::pal(vl::hq::kPalette[vl::hq::kSynthwave],
            static_cast<unsigned>(z+p.hue),vl::hq::kDither[y&3],x);
    }
    return out;
}
bool tiling(unsigned id,uint32_t tick,const vl::RicherParams& p) {
    const auto full=frame(vl::renderRicherFields,id,tick,p);Image tile(320*16),split(N);
    for(int rows:{4,8,16}) {
        for(int y=0;y<240;y+=rows){vl::renderRicherFields(tile.data(),0,y,320,rows,tick,id,p);std::copy_n(tile.data(),320*rows,split.data()+y*320);}
        if(full!=split)return false;
    }
    Image rect(37*9+2,0x5aa5);vl::renderRicherFields(rect.data()+1,19,73,37,9,tick,id,p);
    if(rect.front()!=0x5aa5||rect.back()!=0x5aa5)return false;
    for(int y=0;y<9;++y)for(int x=0;x<37;++x)if(rect[1+y*37+x]!=full[(73+y)*320+19+x])return false;
    return true;
}
bool rawReference(const std::string& host,unsigned id,const Image& image) {
    char name[160];std::snprintf(name,sizeof(name),"/id%03u-%s-frame17.rgb565le",id,vl::richerFieldsName(id));
    std::ifstream in(host+name,std::ios::binary);if(!in)return false;
    std::vector<unsigned char> raw(N*2);in.read(reinterpret_cast<char*>(raw.data()),raw.size());
    if(static_cast<size_t>(in.gcount())!=raw.size()||in.peek()!=std::char_traits<char>::eof())return false;
    for(size_t i=0;i<N;++i)if(static_cast<uint16_t>(raw[2*i]|raw[2*i+1]<<8)!=image[i])return false;
    return true;
}
bool transition(const char* label,uint32_t from,uint32_t to,vl::RicherParams p) {
    const auto old_a=frame(vl::renderRicherFieldsOld,9,from,p),old_b=frame(vl::renderRicherFieldsOld,9,to,p);
    const auto new_a=frame(vl::renderRicherFields,9,from,p),new_b=frame(vl::renderRicherFields,9,to,p);
    if(old_a!=apertureOracle(from,p,1023)||old_b!=apertureOracle(to,p,1023)||
       new_a!=apertureOracle(from,p,2047)||new_b!=apertureOracle(to,p,2047))return false;
    const auto od=difference(old_a,old_b),nd=difference(new_a,new_b);
    std::printf("MOTION,label=%s,from=%u,to=%u,phase=%u,speed=%u,old_rgb_mae=%.6f,fixed_rgb_mae=%.6f,old_changed=%u,fixed_changed=%u,old_max=%u,fixed_max=%u\n",
        label,from,to,p.phase,p.speed,od.rgb_mae,nd.rgb_mae,od.changed,nd.changed,od.max_channel,nd.max_channel);
    return nd.rgb_mae < 2.0;
}
}
int main(int argc,char** argv) {
    if(argc!=2){std::fprintf(stderr,"usage: richer_motion_check HOST_LINEUP_DIR\n");return 2;}
    auto p=vl::richerDefaults();unsigned references=0,old_new=0,tiles=0,unchanged_boundary=0;
    for(unsigned id=0;id<18;++id) {
        for(uint32_t tick:{17U,120U}) {
            const auto actual=frame(vl::renderRicherFields,id,tick,p);
            if(actual!=frame(vl::renderRicherFieldsOld,id,tick,p)){std::printf("FAIL,reference,id=%u,tick=%u\n",id,tick);return 1;}
            ++old_new;
            if(tick==17){if(!rawReference(argv[1],id,actual))return 1;++references;}
        }
        for(uint32_t tick:{511U,512U,513U,1023U,1024U,0xffffffffU}) {
            if(!tiling(id,tick,p))return 1;
            ++tiles;
            if(id!=9){if(frame(vl::renderRicherFields,id,tick,p)!=frame(vl::renderRicherFieldsOld,id,tick,p))return 1;++unchanged_boundary;}
        }
        auto stationary=p;stationary.speed=0;
        if(frame(vl::renderRicherFields,id,0,stationary)!=frame(vl::renderRicherFields,id,0xffffffffU,stationary))return 1;
        auto boundary=p;boundary.phase=65535;boundary.speed=8;boundary.scale_q8=1024;boundary.amount=255;boundary.hue=255;
        if(!tiling(id,0xffffffffU,boundary))return 1;
        ++tiles;
        std::printf("REFERENCE,id=%u,tick17=%08x,tick120=%08x,archived17=PASS,old17_120=PASS\n",id,
            fnv(frame(vl::renderRicherFields,id,17,p)),fnv(frame(vl::renderRicherFields,id,120,p)));
    }
    if(!transition("ordinary-before",510,511,p)||!transition("old-half-wave-wrap",511,512,p)||
       !transition("ordinary-after",512,513,p)||!transition("new-two-turn-wrap",1023,1024,p)||
       !transition("tick-rollover",0xffffffffU,0,p))return 1;
    auto phase_boundary=p;phase_boundary.phase=65408; // phase index 1022 + speed2 crosses at tick1
    if(!transition("phase-offset-wrap",0,1,phase_boundary))return 1;
    p.phase=64;p.speed=1;
    if(!transition("odd-half-step",1022,1023,p)||!transition("two-turn-offset-wrap",2046,2047,p))return 1;
    std::printf("MOTION_CHECK=PASS,archived_tick17=%u,old_new17_120=%u,tiling_boundary=%u,non_aperture_boundary_unchanged=%u,speed0=18\n",
        references,old_new,tiles,unchanged_boundary);
}
