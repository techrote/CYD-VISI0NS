#if defined(VISIONS_ASYNC_DISPLAY_EXPERIMENT) || defined(VISIONS_ASYNC_DISPLAY_HOST_MODEL)
#include "async_display_kernel/app.h"
#include <algorithm>

namespace async_display_kernel {
namespace {
struct RGB { uint8_t r,g,b; };
struct Scheme { const char* name; RGB anchors[6]; };
constexpr Scheme schemes[kPaletteCount] = {
 {"Ion", {{3,7,19},{29,15,83},{131,30,137},{246,74,90},{255,179,88},{222,255,225}}},
 {"Ember", {{2,1,10},{44,6,35},{129,18,36},{232,61,21},{255,159,36},{255,247,189}}},
 {"Tidal", {{1,8,19},{5,32,66},{6,89,116},{13,160,169},{76,219,205},{229,255,230}}},
 {"Orchid", {{9,3,23},{46,19,81},{100,39,137},{182,79,180},{246,152,192},{255,237,221}}},
 {"Mineral", {{5,12,21},{16,49,64},{42,100,100},{126,151,123},{213,197,141},{255,246,213}}},
 {"Solar", {{8,8,24},{47,33,123},{29,126,186},{73,204,155},{240,221,65},{255,249,217}}},
 {"Noir", {{0,1,4},{16,21,28},{48,59,69},{99,116,127},{164,185,190},{247,255,249}}},
 {"Verdant", {{1,8,12},{5,44,38},{17,91,56},{86,148,54},{187,201,82},{251,252,203}}}
};
}
const char* paletteName(unsigned i) { return schemes[i%kPaletteCount].name; }
void makePalette(unsigned index,Palette& p) {
  const auto& s=schemes[index%kPaletteCount];
  for(unsigned i=0;i<256;++i) {
    const unsigned segment=std::min(i/51u,4u), f=i-segment*51u;
    const auto a=s.anchors[segment],b=s.anchors[segment+1];
    p.colors[i]=rgb565((a.r*(51-f)+b.r*f+25)/51,(a.g*(51-f)+b.g*f+25)/51,(a.b*(51-f)+b.b*f+25)/51);
  }
}
} // namespace async_display_kernel

#endif
