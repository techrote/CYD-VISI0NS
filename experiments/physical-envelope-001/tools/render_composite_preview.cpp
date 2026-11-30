#include "../src/composite_kernels.h"
#include <cstdio>
#include <vector>

int main() {
    std::vector<uint16_t> pixels(320*240);
    for(size_t scene=0;scene<vl::kCompositeSceneCount;++scene) {
        vl::renderCompositeFast(pixels.data(),0,0,320,240,static_cast<vl::CompositeScene>(scene),17,false);
        char filename[128]; std::snprintf(filename,sizeof(filename),"evidence/composite-preview-%zu.ppm",scene);
        FILE *out=std::fopen(filename,"wb"); if(!out) return 1;
        std::fprintf(out,"P6\n320 240\n255\n");
        for(uint16_t pixel:pixels) {
            const unsigned char rgb[]={static_cast<unsigned char>(((pixel>>11)&31)*255/31),
                static_cast<unsigned char>(((pixel>>5)&63)*255/63),static_cast<unsigned char>((pixel&31)*255/31)};
            std::fwrite(rgb,1,3,out);
        }
        std::fclose(out);
    }
}
