#pragma once

#include <cstdint>

namespace vl {

// Runtime-tunable parameters for the isolated serial PFX lab scene. Values are
// range-checked by the UART command parser and defensively clamped by render.
struct RetroParamLabParams {
    uint16_t phase;       // Q16 turn, 0..65535
    uint8_t speed;        // phase-table steps per displayed frame, 0..8
    uint8_t hue;          // palette rotation, 0..255
    uint16_t scale_q8;    // spatial frequency, 64..1024
    uint8_t layers;       // wave-plane count, 1..8
    uint8_t blend;        // 0 sum, 1 product, 2 difference, 3 gated
    uint8_t detail;       // harmonics per plane, 1..4
};

RetroParamLabParams retroParamLabDefaults();
uint32_t retroParamLabTupleHash(const RetroParamLabParams& params);
void renderRetroParamLab(uint16_t* dst, int x, int y, int w, int h,
                         uint32_t tick, const RetroParamLabParams& params);

// Exact runtime comparison candidate: fully unrolled two-term kernels for
// 2 layers x 1 harmonic and 1 layer x 2 harmonics. Other tuples retain the
// existing specialized (or reference) implementation. No persistent scratch.
void renderRetroParamLabRicherOptimized(uint16_t* dst, int x, int y, int w, int h,
                                       uint32_t tick, const RetroParamLabParams& params);

#if defined(VLAB_RETRO_PFX_SPECIALIZED_BLEND)
// Experimental path that selects the blend operator once per tile and emits
// a compile-time-specialized wave loop without a per-term runtime switch.
void renderRetroParamLabSpecializedBlend(uint16_t* dst, int x, int y, int w, int h,
                                         uint32_t tick, const RetroParamLabParams& params);
#endif

// Experimental exact phase-index cache. The cached path moves the scale and
// coordinate multiplications out of the per-pixel loop; it must remain pixel
// identical to renderRetroParamLab and is built only in the cache candidate.
void renderRetroParamLabCachedPhases(uint16_t* dst, int x, int y, int w, int h,
                                     uint32_t tick, const RetroParamLabParams& params);

}  // namespace vl
