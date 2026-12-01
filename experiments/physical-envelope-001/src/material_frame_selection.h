#ifndef CYD_VISI0NS_MATERIAL_FRAME_SELECTION_H
#define CYD_VISI0NS_MATERIAL_FRAME_SELECTION_H

#include "material_dispatch.h"

namespace vl {

// No selection preserves the original all-24 command. Parse into a temporary
// mask so an invalid trailing argument cannot run a partial benchmark.
inline bool parseMaterialFrameSelection(const char* text, uint32_t* selected) {
    if (!text || !selected) return false;
    uint32_t mask = 0;
    while (*text) {
        while (*text == ' ' || *text == '\t') ++text;
        if (!*text) break;
        char name[32];
        unsigned length = 0;
        while (*text && *text != ' ' && *text != '\t') {
            if (length + 1 >= sizeof(name)) return false;
            name[length++] = *text++;
        }
        name[length] = '\0';
        const int effect = parseMaterialFx(name);
        if (effect < 0 || (mask & (1U << static_cast<unsigned>(effect)))) return false;
        mask |= 1U << static_cast<unsigned>(effect);
    }
    *selected = mask ? mask : ((1U << kMaterialFxCount) - 1U);
    return true;
}

}  // namespace vl

#endif
