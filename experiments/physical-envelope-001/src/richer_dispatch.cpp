#include "retro_showcase_dispatch.h"
#include "richer_effects.h"
#include "richer_fields.h"
#include "richer_surfaces.h"
#include "hq30_pack.h"
#include "hq16_pack.h"
#include "hq32_pack.h"
#include "richer_claude30_derivatives.h"
#include "richer_claude16_derivatives.h"
#include "richer_claude32_derivatives.h"
#include <cstdio>
#include <cstring>

namespace vl {
RicherParams& richerParams() { static RicherParams p = richerDefaults(); return p; }
const RetroShowcaseInfo* retroShowcaseInfo(unsigned scene) {
    static RetroShowcaseInfo info[kRetroShowcaseCount]{};
    static char names[72][48]{};
    if (scene >= kRetroShowcaseCount) return nullptr;
    if (scene < 36) info[scene] = {scene < 18 ? richerFieldsName(scene) : richerSurfacesName(scene - 18), 30};
    else if (scene < 108) {
        const unsigned local=(scene-36)%24;
        const char* prefix=scene<60?"hq30-":scene<84?"hq16-":"hq32-";
        const char* name=scene<60?hq30PackName(local):scene<84?hq16PackName(local):hq32PackName(local);
        std::snprintf(names[scene-36],sizeof(names[0]),"%s%s",prefix,name);
        info[scene]={names[scene-36],static_cast<uint8_t>(scene<60?30:scene<84?16:32)};
    } else if(scene<110) info[scene]={richerClaude30Name(scene-108),30};
    else if(scene<112) info[scene]={richerClaude16Name(scene-110),16};
    else info[scene]={richerClaude32Name(scene-112),32};
    return &info[scene];
}
int parseRetroShowcase(const char* name) {
    if (!name) return -1;
    for (unsigned i = 0; i < kRetroShowcaseCount; ++i)
        if (!std::strcmp(name, retroShowcaseInfo(i)->name)) return i;
    return -1;
}
void renderRetroShowcase(uint16_t* dst,int x,int y,int w,int h,uint32_t tick,unsigned scene) {
    if (scene < 18) renderRicherFields(dst,x,y,w,h,tick,scene,richerParams());
    else if (scene < 36) renderRicherSurfaces(dst,x,y,w,h,tick,scene-18,richerParams());
    else if (scene < 60) renderHq30Pack(dst,x,y,w,h,tick,scene-36);
    else if (scene < 84) renderHq16Pack(dst,x,y,w,h,tick,scene-60);
    else if (scene < 108) renderHq32Pack(dst,x,y,w,h,tick,scene-84);
    else if (scene < 110) renderRicherClaude30(dst,x,y,w,h,tick,scene-108);
    else if (scene < 112) renderRicherClaude16(dst,x,y,w,h,tick,scene-110);
    else if (scene < 114) renderRicherClaude32(dst,x,y,w,h,tick,scene-112);
}
}
