#include "retro_showcase_dispatch.h"

#include <ctype.h>
#include <cstring>

#include "retro24_fields.h"
#include "retro24_masks.h"
#include "retro30_pack.h"
#if defined(VLAB_RETRO_CATALOG)
#include <cstdio>
#include "retro18_pack.h"
#include "retro26_pack.h"
#include "retro32_pack.h"
#endif

namespace vl {
namespace {
const RetroShowcaseInfo kShowcases[32] = {
    {"violet-plasma", 24}, {"prism-moire", 24}, {"orbit-moire", 24},
    {"four-plane-garden", 24}, {"cobalt-vectorwell", 24}, {"amber-tide", 24},
    {"bitplane-current", 24}, {"rgb-memory", 24},
    {"prism-plasma", 24}, {"lattice-moire", 24}, {"diamond-ripple", 24},
    {"rgb222-spectrum", 24}, {"argb-mask-bloom", 24}, {"aurora-curtains", 24},
    {"diamond-rayfield", 24}, {"bitplane-mosaic", 24},
    {"violet-meridians", 30}, {"aurora-sweep", 30}, {"lemniscate", 30},
    {"vector-gate", 30}, {"copper-rasters", 30}, {"chevron-loom", 30},
    {"moire-shards", 30}, {"binary-silk", 30},
    {"pearl-current", 30}, {"sunset-comet", 30}, {"raster-cathedral", 30},
    {"tidal-mosaic", 30}, {"emerald-shear", 30}, {"binary-halo", 30},
    {"prism-ribbons", 30}, {"blue-shift", 30}
};

#if defined(VLAB_RETRO_CATALOG)
RetroShowcaseInfo kCatalogExtras[108]{};
char kCatalogExtraNames[108][48]{};
bool kCatalogExtrasReady = false;

void initializeCatalogExtras() {
    if (kCatalogExtrasReady) return;
    for (unsigned i = 0; i < 36U; ++i) {
        std::snprintf(kCatalogExtraNames[i], sizeof(kCatalogExtraNames[i]),
                      "retro18-%s", retro18PackName(i));
        std::snprintf(kCatalogExtraNames[36U + i], sizeof(kCatalogExtraNames[0]),
                      "retro26-%s", retro26PackName(i));
        std::snprintf(kCatalogExtraNames[72U + i], sizeof(kCatalogExtraNames[0]),
                      "retro32-%s", retro32PackName(i));
        kCatalogExtras[i] = {kCatalogExtraNames[i],
                             static_cast<uint8_t>(retro18PackTargetFps(i))};
        kCatalogExtras[36U + i] = {kCatalogExtraNames[36U + i], retro26PackTargetFps(i)};
        kCatalogExtras[72U + i] = {kCatalogExtraNames[72U + i], retro32PackTargetFps(i)};
    }
    kCatalogExtrasReady = true;
}
#endif

bool equalIgnoreCase(const char *left, const char *right) {
    if (!left || !right) return false;
    while (*left && *right) {
        if (tolower(static_cast<unsigned char>(*left)) !=
            tolower(static_cast<unsigned char>(*right))) return false;
        ++left;
        ++right;
    }
    return *left == *right;
}
}  // namespace

const RetroShowcaseInfo *retroShowcaseInfo(unsigned scene) {
    if (scene < 32U) return &kShowcases[scene];
#if defined(VLAB_RETRO_CATALOG)
    if (scene < kRetroShowcaseCount) {
        initializeCatalogExtras();
        return &kCatalogExtras[scene - 32U];
    }
#endif
    return nullptr;
}

int parseRetroShowcase(const char *name_or_id) {
    if (!name_or_id) return -1;
    for (unsigned scene = 0; scene < kRetroShowcaseCount; ++scene) {
        const RetroShowcaseInfo *info = retroShowcaseInfo(scene);
        if (info && equalIgnoreCase(name_or_id, info->name)) return static_cast<int>(scene);
    }
    return -1;
}

void renderRetroShowcase(uint16_t *dst, int x, int y, int w, int h,
                         uint32_t tick, unsigned scene) {
    if (!dst || scene >= kRetroShowcaseCount) return;
    if (scene < 8U) {
        renderRetro24Fields(dst, x, y, w, h, tick, scene);
    } else if (scene < 16U) {
        renderRetro24Masks(dst, x, y, w, h, tick, scene - 8U);
    } else if (scene < 32U) {
        renderRetro30Pack(dst, x, y, w, h, tick, scene - 16U);
#if defined(VLAB_RETRO_CATALOG)
    } else if (scene < 68U) {
        renderRetro18Pack(dst, x, y, w, h, tick, scene - 32U);
    } else if (scene < 104U) {
        renderRetro26Pack(dst, x, y, w, h, tick, scene - 68U);
    } else {
        renderRetro32Pack(dst, x, y, w, h, tick, scene - 104U);
#endif
    }
}

}  // namespace vl
