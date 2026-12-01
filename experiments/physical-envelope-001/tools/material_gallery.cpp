#include "../src/material_dispatch.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <vector>

namespace {

uint32_t fnvRgb565(const std::vector<uint16_t>& pixels) {
    uint32_t hash=2166136261u;
    for(size_t i=0;i<pixels.size();++i) {
        hash=(hash^static_cast<uint8_t>(pixels[i]))*16777619u;
        hash=(hash^static_cast<uint8_t>(pixels[i]>>8))*16777619u;
    }
    return hash;
}

bool writeFrame(const char* path,const std::vector<uint16_t>& pixels) {
    FILE* file=fopen(path,"wb");
    if(!file) { perror(path); return false; }
    bool okay=true;
    for(size_t i=0;i<pixels.size()&&okay;++i) {
        const uint8_t bytes[2]={static_cast<uint8_t>(pixels[i]),
                                static_cast<uint8_t>(pixels[i]>>8)};
        okay=fwrite(bytes,1,2,file)==2;
    }
    if(fclose(file)!=0) okay=false;
    return okay;
}

}  // namespace

int main(int argc,char** argv) {
    if(argc!=2) {
        fprintf(stderr,"usage: material_gallery <existing-output-directory>\n");
        return 2;
    }
    char manifestPath[1024];
    const int manifestLength=snprintf(manifestPath,sizeof(manifestPath),"%s/manifest.csv",argv[1]);
    if(manifestLength<0 || static_cast<size_t>(manifestLength)>=sizeof(manifestPath)) return 2;
    FILE* manifest=fopen(manifestPath,"wb");
    if(!manifest) { perror(manifestPath); return 2; }
    fprintf(manifest,"effect,tick,width,height,fnv32,rgb565le_bytes\n");

    std::vector<uint16_t> frame(320u*240u);
    bool okay=true;
    for(unsigned effect=0;effect<vl::kMaterialFxCount;++effect) {
        for(unsigned sample=0;sample<24;++sample) {
            const uint32_t tick=17u+sample*12u;
            vl::prepareMaterialFx(tick,effect);
            for(int y=0;y<240;y+=16) {
                vl::renderMaterialFx(frame.data()+static_cast<size_t>(y)*320,
                                    0,y,320,16,tick,effect);
            }
            char path[1024];
            const int length=snprintf(path,sizeof(path),"%s/%s-t%03u.rgb565le",
                                      argv[1],vl::materialFxName(effect),tick);
            if(length<0 || static_cast<size_t>(length)>=sizeof(path)) { okay=false; break; }
            if(!writeFrame(path,frame)) { okay=false; break; }
            fprintf(manifest,"%s,%u,320,240,%08x,%u\n",vl::materialFxName(effect),
                    tick,fnvRgb565(frame),static_cast<unsigned>(frame.size()*2));
            printf("GALLERY,%s,tick=%u,fnv32=%08x,cache_payload_bytes=%lu,path=%s\n",
                   vl::materialFxName(effect),tick,fnvRgb565(frame),
                   static_cast<unsigned long>(vl::materialFxStateBytes(effect)),path);
        }
        if(!okay) break;
    }
    if(fclose(manifest)!=0) okay=false;
    printf("MATERIAL_GALLERY_%s,effects=%u,frames_each=24,total_frames=%u,active_cache_payload_bytes=%lu,shared_workspace_bytes=%lu\n",
           okay?"PASS":"FAIL",static_cast<unsigned>(vl::kMaterialFxCount),
           static_cast<unsigned>(vl::kMaterialFxCount*24u),
           static_cast<unsigned long>(vl::materialFxTotalStateBytes()),
           static_cast<unsigned long>(vl::materialFxWorkspaceBytes()));
    return okay?0:1;
}
