#pragma once

#include <cstdint>

namespace vl {

#if defined(VLAB_RETRO_CATALOG)
constexpr unsigned kRetroShowcaseCount = 140;
#else
constexpr unsigned kRetroShowcaseCount = 32;
#endif

struct RetroShowcaseInfo {
    const char *name;
    uint8_t target_fps;
};

const RetroShowcaseInfo *retroShowcaseInfo(unsigned scene);
int parseRetroShowcase(const char *name_or_id);
void renderRetroShowcase(uint16_t *dst, int x, int y, int w, int h,
                         uint32_t tick, unsigned scene);

}  // namespace vl
