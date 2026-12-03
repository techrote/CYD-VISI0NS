#pragma once

#include <cstdint>

namespace vl {

#if defined(VLAB_RICHER_EFFECTS)
constexpr unsigned kRetroShowcaseCount = 114;
#elif defined(VLAB_RETRO_HQ)
// 140-scene catalog + 24 HQ30 (ids 140..163) + 24 HQ16 (ids 164..187)
// + 24 HQ32 (ids 188..211).
constexpr unsigned kRetroShowcaseCount = 212;
constexpr unsigned kRetroHq30First = 140;
constexpr unsigned kRetroHq16First = 164;
constexpr unsigned kRetroHq32First = 188;
#elif defined(VLAB_RETRO_CATALOG)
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
