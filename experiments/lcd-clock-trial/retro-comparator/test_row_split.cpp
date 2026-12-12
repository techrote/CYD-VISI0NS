#include "retro_showcase_dispatch.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <thread>
#define REQUIRE(cond) do {if(!(cond))std::abort();}while(0)

int main() {
    constexpr int w=320,h=240;
    std::array<uint16_t,w*h> original{},serial{},split{};
    REQUIRE(vl::parseRetroShowcase("aurora-sweep")==17);
    REQUIRE(vl::parseRetroShowcase("retro32-shattered-halo")==133);
    REQUIRE(vl::parseRetroShowcase("retro32-redshift")==135);
    for(unsigned scene=0;scene<vl::kRetroShowcaseCount;++scene)
        for(uint32_t tick:{0u,17u,127u,1023u}) {
            for(int y=0;y<h;y+=4)
                vl::renderRetroShowcase(original.data()+w*y,0,y,w,4,tick,scene);
            std::thread worker([&]{
                for(int y=8;y<h;y+=16)
                    vl::renderRetroShowcase(split.data()+w*y,0,y,w,8,tick,scene);
            });
            for(int y=0;y<h;y+=16) {
                vl::renderRetroShowcase(split.data()+w*y,0,y,w,8,tick,scene);
                vl::renderRetroShowcase(serial.data()+w*y,0,y,w,16,tick,scene);
            }
            worker.join();
            if(original!=serial || original!=split) {
                std::fprintf(stderr,"Exact row-split failure: scene=%u tick=%u\n",scene,tick);
                return 1;
            }
        }
    std::printf("Preserved archived direct RGB565: %u scenes x 4 ticks x 76,800 pixels, exact at serial 4/16 and concurrent 8+8 rows\n",vl::kRetroShowcaseCount);
}
