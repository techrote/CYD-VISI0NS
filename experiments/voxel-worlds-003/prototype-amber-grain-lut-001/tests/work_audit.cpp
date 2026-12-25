#include "grain.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>
using namespace visions;
using namespace visions::grain;
namespace visions::grain {thread_local Work* currentWork=nullptr;}
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL work line%d\n",__LINE__);std::abort();}}while(0)
int main(){
  std::puts("mode,preset,spans,ordinary_pixels,rim_pixels,lut_spans,lut_build_entries,lut_reads,mask_spans,mask_rotations,mask_bit_reads,direct_predicates,rim_predicates,spans_ge16,spans_ge32,spans_ge64");
  for(unsigned mode=0;mode<5;++mode)for(unsigned preset=0;preset<3;++preset){
    CHECK(make(Mode(mode),true)==nullptr);Work work;
    for(uint32_t seed:{0u,0x11223344u}){std::unique_ptr<Scene> scene(make(Mode(mode)));std::vector<uint8_t> bytes(101376);Arena arena(bytes.data(),bytes.size());CHECK(scene->init(arena,seed,preset));
      currentWork=&work;for(unsigned group=0;group<192;++group){FrameContext f[4];const unsigned count=group%4+1;
        for(unsigned i=0;i<count;++i){f[i].frame=group*4+i;f[i].params={float((group/31)%3)*.5f,float((group/47)%3)*.5f};const int h[]={-1,32,144,80};f[i].horizon_row=int16_t(h[(group/61)%4]);}
        scene->updateBatch(f,count);}
      currentWork=nullptr;
    }
    auto above=[&](unsigned n){uint64_t sum=0;for(unsigned i=n;i<241;++i)sum+=work.ordinary_span_histogram[i];return sum;};
    CHECK(work.ordinary_pixels==work.lut_reads+work.mask_pixel_reads/2+work.direct_ordinary_predicates/2);
    std::printf("%s,%u,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu\n",modeName(Mode(mode)),preset,
      (unsigned long long)work.spans,(unsigned long long)work.ordinary_pixels,(unsigned long long)work.rim_pixels,(unsigned long long)work.lut_spans,(unsigned long long)work.lut_build_entries,(unsigned long long)work.lut_reads,
      (unsigned long long)work.mask_spans,(unsigned long long)work.mask_rotations,(unsigned long long)work.mask_pixel_reads,(unsigned long long)work.direct_ordinary_predicates,(unsigned long long)work.rim_predicates,(unsigned long long)above(16),(unsigned long long)above(32),(unsigned long long)above(64));
  }
}
