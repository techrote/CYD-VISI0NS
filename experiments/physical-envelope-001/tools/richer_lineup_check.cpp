// Independent native integration check for the richer + preserved HQ lineup.
#include "../src/retro_showcase_dispatch.h"
#include "../src/richer_effects.h"
#include "../src/richer_fields.h"
#include "../src/richer_surfaces.h"
#include "../src/hq30_pack.h"
#include "../src/hq16_pack.h"
#include "../src/hq32_pack.h"
#include "../src/richer_claude30_derivatives.h"
#include "../src/richer_claude16_derivatives.h"
#include "../src/richer_claude32_derivatives.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

namespace {
constexpr int W=320,H=240;
uint32_t fnv32(const std::vector<uint16_t>& image) {
    uint32_t hash=2166136261U;
    for(uint16_t p:image) {
        hash=(hash^static_cast<uint8_t>(p))*16777619U;
        hash=(hash^static_cast<uint8_t>(p>>8))*16777619U;
    }
    return hash;
}
void reference(std::vector<uint16_t>& out,unsigned id,uint32_t tick) {
    if(id<18)vl::renderRicherFields(out.data(),0,0,W,H,tick,id,vl::richerParams());
    else if(id<36)vl::renderRicherSurfaces(out.data(),0,0,W,H,tick,id-18,vl::richerParams());
    else if(id<60)vl::renderHq30Pack(out.data(),0,0,W,H,tick,id-36);
    else if(id<84)vl::renderHq16Pack(out.data(),0,0,W,H,tick,id-60);
    else if(id<108)vl::renderHq32Pack(out.data(),0,0,W,H,tick,id-84);
    else if(id<110)vl::renderRicherClaude30(out.data(),0,0,W,H,tick,id-108);
    else if(id<112)vl::renderRicherClaude16(out.data(),0,0,W,H,tick,id-110);
    else vl::renderRicherClaude32(out.data(),0,0,W,H,tick,id-112);
}
bool require(bool result,const char* label,unsigned id,uint32_t tick=0) {
    if(!result)std::fprintf(stderr,"FAIL,%s,id=%u,tick=%u\n",label,id,tick);
    return result;
}
bool save(const std::filesystem::path& path,const std::vector<uint16_t>& image) {
    FILE* file=std::fopen(path.string().c_str(),"wb");
    if(!file)return false;
    for(uint16_t p:image) {
        const uint8_t bytes[2]={static_cast<uint8_t>(p),static_cast<uint8_t>(p>>8)};
        if(std::fwrite(bytes,1,2,file)!=2){std::fclose(file);return false;}
    }
    return std::fclose(file)==0;
}
}

int main(int argc,char** argv) {
    if(argc!=2) {std::fprintf(stderr,"usage: richer_lineup_check OUTPUT_DIR\n");return 2;}
    const std::filesystem::path output=argv[1];
    std::filesystem::create_directories(output);
    const auto metadata=output/"frames.csv";
    FILE* csv=std::fopen(metadata.string().c_str(),"wb");
    if(!csv)return 2;
    std::fprintf(csv,"id,name,source_pack,local_id,target_fps,width,height,frame,fnv32,colors,rgb565le\n");
    std::vector<uint16_t> actual(W*H),expected(W*H),tiled(W*H),tick17(W*H);
    std::set<std::string> names;
    size_t dispatchChecks=0,tileChecks=0,motionChecks=0;
    vl::richerParams()=vl::richerDefaults();
    if(vl::kRetroShowcaseCount!=114)return 3;
    for(unsigned id=0;id<114;++id) {
        const auto* info=vl::retroShowcaseInfo(id);
        if(!require(info&&info->name&&*info->name,"metadata",id))return 1;
        if(!require(names.insert(info->name).second,"name-unique",id))return 1;
        if(!require(vl::parseRetroShowcase(info->name)==static_cast<int>(id),"name-roundtrip",id))return 1;
        const unsigned target=id<60?30:id<84?16:id<108?32:id<110?30:id<112?16:32;
        if(!require(info->target_fps==target,"target-preserved",id))return 1;
        if(id>=36&&id<108) {
            const unsigned local=(id-36)%24;
            const char* prefix=id<60?"hq30-":id<84?"hq16-":"hq32-";
            const char* original=id<60?vl::hq30PackName(local):id<84?vl::hq16PackName(local):vl::hq32PackName(local);
            const std::string name=std::string(prefix)+original;
            if(!require(name==info->name,"hq-name-preserved",id))return 1;
        }
        if(id>=108) {
            const char* name=id<110?vl::richerClaude30Name(id-108):
                             id<112?vl::richerClaude16Name(id-110):
                                     vl::richerClaude32Name(id-112);
            if(!require(std::strcmp(name,info->name)==0,"derivative-name-preserved",id))return 1;
        }
        for(uint32_t tick:{17U,120U}) {
            vl::renderRetroShowcase(actual.data(),0,0,W,H,tick,id);
            reference(expected,id,tick);
            if(!require(actual==expected,"dispatch-exact-reference",id,tick))return 1;
            ++dispatchChecks;
            for(int rows:{4,8,16}) {
                for(int y=0;y<H;y+=rows)
                    vl::renderRetroShowcase(tiled.data()+y*W,0,y,W,rows,tick,id);
                if(!require(actual==tiled,"native-row-split",id,tick))return 1;
                ++tileChecks;
            }
            if(tick==17)tick17=actual;
            else if(id<36||id>=108) {
                if(!require(actual!=tick17,"new-scene-animation",id,tick))return 1;
                ++motionChecks;
            }
        }
        char filename[128];
        std::snprintf(filename,sizeof(filename),"id%03u-%s-frame17.rgb565le",id,info->name);
        if(!save(output/filename,tick17))return 2;
        const char* source=id<18?"richer-fields":id<36?"richer-surfaces":id<60?"hq30":id<84?"hq16":id<108?"hq32":id<110?"claude-hq30-derivative":id<112?"claude-hq16-derivative":"claude-hq32-derivative";
        const unsigned local=id<18?id:id<36?id-18:id<108?(id-36)%24:id<110?id-108:id<112?id-110:id-112;
        const auto colors=std::set<uint16_t>(tick17.begin(),tick17.end()).size();
        std::fprintf(csv,"%u,%s,%s,%u,%u,320,240,17,%08x,%zu,%s\n",id,info->name,source,local,target,fnv32(tick17),colors,filename);
        std::printf("LINEUP,id=%u,name=%s,target=%u,frame17=%08x,colors=%zu\n",id,info->name,target,fnv32(tick17),colors);
    }
    if(!require(vl::retroShowcaseInfo(114)==nullptr,"invalid-info",114))return 1;
    if(!require(vl::parseRetroShowcase(nullptr)==-1&&vl::parseRetroShowcase("not-a-real-scene")==-1,"invalid-name",114))return 1;
    std::fclose(csv);
    std::printf("LINEUP_RESULT,PASS,scenes=114,dispatch_reference_checks=%zu,tile_checks=%zu,new_motion_checks=%zu,preserved_hq_frames=144\n",dispatchChecks,tileChecks,motionChecks);
}
