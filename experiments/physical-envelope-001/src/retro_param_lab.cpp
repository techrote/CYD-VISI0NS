// Isolated, serial-controlled full-resolution field for parameter sweeps.
#include "retro_param_lab.h"

#include "hq_kit.h"

namespace vl {
namespace {
using namespace hq;

inline int absValue(int value) { return value < 0 ? -value : value; }
inline int clamp(int value, int lo, int hi) { return value < lo ? lo : (value > hi ? hi : value); }

#if defined(VLAB_RETRO_PFX_PHASE_CACHE)
constexpr int kPhaseCacheWidth = 320;
constexpr int kPhaseCacheHeight = 240;
constexpr int kPhaseCacheLayers = 8;
constexpr int kPhaseCacheHarmonics = 4;
constexpr uint32_t kPhaseCacheMask = 1023U;

// These coordinate-only terms are unchanged across frames and parameter
// changes except spatial scale. Keeping them in internal BSS trades 13.1 KiB
// for removing four integer multiplies from every evaluated wave term/pixel.
uint16_t g_x_layer_phase[kPhaseCacheLayers][kPhaseCacheWidth];
uint16_t g_x_negative_harmonic[kPhaseCacheHarmonics][kPhaseCacheWidth];
uint16_t g_y_harmonic_phase[kPhaseCacheHarmonics][kPhaseCacheHeight];
uint16_t g_y_layer_phase[kPhaseCacheLayers][kPhaseCacheHeight];
int g_cached_scale_q8 = -1;

inline uint16_t phaseIndex(uint32_t value) {
    return static_cast<uint16_t>(value & kPhaseCacheMask);
}

void preparePhaseIndexCache(int scale_q8) {
    if (g_cached_scale_q8 == scale_q8) return;

    for (int x = 0; x < kPhaseCacheWidth; ++x) {
        const int u = ((x - 160) * scale_q8) >> 5;
        for (int layer = 0; layer < kPhaseCacheLayers; ++layer) {
            g_x_layer_phase[layer][x] = phaseIndex(static_cast<uint32_t>(u * (1 + layer * 2)));
        }
        for (int harmonic = 0; harmonic < kPhaseCacheHarmonics; ++harmonic) {
            g_x_negative_harmonic[harmonic][x] = phaseIndex(static_cast<uint32_t>(-u * (harmonic + 1)));
        }
    }

    for (int y = 0; y < kPhaseCacheHeight; ++y) {
        const int v = ((y - 120) * scale_q8) >> 5;
        for (int harmonic = 0; harmonic < kPhaseCacheHarmonics; ++harmonic) {
            g_y_harmonic_phase[harmonic][y] = phaseIndex(static_cast<uint32_t>(v * (harmonic + 1)));
        }
        for (int layer = 0; layer < kPhaseCacheLayers; ++layer) {
            g_y_layer_phase[layer][y] = phaseIndex(static_cast<uint32_t>(v * (2 + layer * 2)));
        }
    }

    // Publish the key only after both coordinate tables are fully populated.
    g_cached_scale_q8 = scale_q8;
}
#endif

}  // namespace

RetroParamLabParams retroParamLabDefaults() {
    return RetroParamLabParams{0, 2, 0, 256, 3, 1, 2};
}

uint32_t retroParamLabTupleHash(const RetroParamLabParams& input) {
    const RetroParamLabParams p{
        input.phase,
        static_cast<uint8_t>(clamp(input.speed, 0, 8)),
        input.hue,
        static_cast<uint16_t>(clamp(input.scale_q8, 64, 1024)),
        static_cast<uint8_t>(clamp(input.layers, 1, 8)),
        static_cast<uint8_t>(clamp(input.blend, 0, 3)),
        static_cast<uint8_t>(clamp(input.detail, 1, 4)),
    };
    uint32_t hash = 2166136261U;
    const uint16_t fields[] = {p.phase, p.speed, p.hue, p.scale_q8,
                               p.layers, p.blend, p.detail};
    for (uint16_t field : fields) {
        hash = (hash ^ static_cast<uint8_t>(field)) * 16777619U;
        hash = (hash ^ static_cast<uint8_t>(field >> 8)) * 16777619U;
    }
    return hash;
}

void renderRetroParamLab(uint16_t* dst, int x0, int y0, int w, int h,
                         uint32_t tick, const RetroParamLabParams& input) {
    if (!dst || w <= 0 || h <= 0) return;

    const uint16_t phase_q16 = input.phase;
    const unsigned speed = static_cast<unsigned>(clamp(input.speed, 0, 8));
    const unsigned hue = input.hue;
    const int scale_q8 = clamp(input.scale_q8, 64, 1024);
    const int layers = clamp(input.layers, 1, 8);
    const int blend = clamp(input.blend, 0, 3);
    const int detail = clamp(input.detail, 1, 4);
    const int terms = layers * detail;
    const int reciprocal_q12 = 4096 / terms;
    const uint32_t phase = static_cast<uint32_t>(phase_q16 >> 6) + tick * speed;
    const uint32_t phase3 = phase * 3U;
    const uint32_t* palette = kPalette[kPrism];

    // Coordinates are computed in native screen space. A different tile split
    // therefore yields the exact same RGB565 pixels as a full-frame render.
    for (int row = 0; row < h; ++row) {
        const int y = y0 + row;
        const uint32_t* dither = kDither[y & 3];
        uint16_t* out = dst + row * w;
        const int v = ((y - 120) * scale_q8) >> 5;
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int u = ((x - 160) * scale_q8) >> 5;
            int accumulated = 0;
            for (int layer = 0; layer < layers; ++layer) {
                const int fx = 1 + layer * 2;
                const int fy = 2 + layer * 2;
                for (int harmonic = 0; harmonic < detail; ++harmonic) {
                    const int harmonic_scale = harmonic + 1;
                    // sinQ12 indexes a 1024-entry table. Add phase and signed
                    // coordinates in uint32_t so long-running ticks cannot
                    // overflow int32_t before the modulo-1024 lookup.
                    const uint32_t offset_a = static_cast<uint32_t>(layer * 127 + harmonic * 71);
                    const uint32_t offset_b = static_cast<uint32_t>(layer * 191 + harmonic * 113);
                    const uint32_t coordinate_a = static_cast<uint32_t>(
                        u * fx + v * harmonic_scale);
                    const uint32_t coordinate_b = static_cast<uint32_t>(
                        v * fy - u * harmonic_scale);
                    const int a = sinQ12(coordinate_a + phase + offset_a);
                    const int b = sinQ12(coordinate_b + phase3 + offset_b);
                    switch (blend) {
                        case 0: accumulated += (a + b) >> 1; break;
                        case 1: accumulated += (a * b) >> 12; break;
                        case 2: accumulated += (absValue(a - b) >> 1) - 2048; break;
                        default: accumulated += a >= 0 ? b : -b; break;
                    }
                }
            }

            const int mean = (accumulated * reciprocal_q12) >> 12;
            const int index = (128 + (mean >> 5) + static_cast<int>(hue)) & 255;
            out[col] = pal(palette, static_cast<unsigned>(index), dither, x);
        }
    }
}

#if defined(VLAB_RETRO_PFX_SPECIALIZED_BLEND)
template <int Blend>
static void renderRetroParamLabBlendSpecializedImpl(
    uint16_t* dst, int x0, int y0, int w, int h, uint32_t tick,
    const RetroParamLabParams& input) {
    if (!dst || w <= 0 || h <= 0) return;

    const uint16_t phase_q16 = input.phase;
    const unsigned speed = static_cast<unsigned>(clamp(input.speed, 0, 8));
    const unsigned hue = input.hue;
    const int scale_q8 = clamp(input.scale_q8, 64, 1024);
    const int layers = clamp(input.layers, 1, 8);
    const int detail = clamp(input.detail, 1, 4);
    const int reciprocal_q12 = 4096 / (layers * detail);
    const uint32_t phase = static_cast<uint32_t>(phase_q16 >> 6) + tick * speed;
    const uint32_t phase3 = phase * 3U;
    const uint32_t* palette = kPalette[kPrism];

    for (int row = 0; row < h; ++row) {
        const int y = y0 + row;
        const uint32_t* dither = kDither[y & 3];
        uint16_t* out = dst + row * w;
        const int v = ((y - 120) * scale_q8) >> 5;
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int u = ((x - 160) * scale_q8) >> 5;
            int accumulated = 0;
            for (int layer = 0; layer < layers; ++layer) {
                const int fx = 1 + layer * 2;
                const int fy = 2 + layer * 2;
                for (int harmonic = 0; harmonic < detail; ++harmonic) {
                    const int harmonic_scale = harmonic + 1;
                    const uint32_t offset_a = static_cast<uint32_t>(layer * 127 + harmonic * 71);
                    const uint32_t offset_b = static_cast<uint32_t>(layer * 191 + harmonic * 113);
                    const uint32_t coordinate_a = static_cast<uint32_t>(
                        u * fx + v * harmonic_scale);
                    const uint32_t coordinate_b = static_cast<uint32_t>(
                        v * fy - u * harmonic_scale);
                    const int a = sinQ12(coordinate_a + phase + offset_a);
                    const int b = sinQ12(coordinate_b + phase3 + offset_b);
                    if constexpr (Blend == 0) {
                        accumulated += (a + b) >> 1;
                    } else if constexpr (Blend == 1) {
                        accumulated += (a * b) >> 12;
                    } else if constexpr (Blend == 2) {
                        accumulated += (absValue(a - b) >> 1) - 2048;
                    } else {
                        accumulated += a >= 0 ? b : -b;
                    }
                }
            }

            const int mean = (accumulated * reciprocal_q12) >> 12;
            const int index = (128 + (mean >> 5) + static_cast<int>(hue)) & 255;
            out[col] = pal(palette, static_cast<unsigned>(index), dither, x);
        }
    }
}

// Exact 1x1 micro-kernel. With one plane and one harmonic, the nested loops,
// layer multipliers, harmonic offsets and Q12 averaging all reduce to these
// two phase-table reads and one blend. Keep the general renderer as the
// reference and use this path only when the validated tuple is exactly 1x1.
template <int Blend>
static void renderRetroParamLabSingleTermImpl(
    uint16_t* dst, int x0, int y0, int w, int h, uint32_t tick,
    const RetroParamLabParams& input) {
    if (!dst || w <= 0 || h <= 0) return;

    const unsigned speed = static_cast<unsigned>(clamp(input.speed, 0, 8));
    const unsigned hue = input.hue;
    const int scale_q8 = clamp(input.scale_q8, 64, 1024);
    const uint32_t phase = static_cast<uint32_t>(input.phase >> 6) + tick * speed;
    const uint32_t phase3 = phase * 3U;
    const uint32_t* palette = kPalette[kPrism];

    for (int row = 0; row < h; ++row) {
        const int y = y0 + row;
        const uint32_t* dither = kDither[y & 3];
        uint16_t* out = dst + row * w;
        const int v = ((y - 120) * scale_q8) >> 5;
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int u = ((x - 160) * scale_q8) >> 5;
            const int a = sinQ12(static_cast<uint32_t>(u + v) + phase);
            const int b = sinQ12(static_cast<uint32_t>(v * 2 - u) + phase3);
            int accumulated;
            if constexpr (Blend == 0) {
                accumulated = (a + b) >> 1;
            } else if constexpr (Blend == 1) {
                accumulated = (a * b) >> 12;
            } else if constexpr (Blend == 2) {
                accumulated = (absValue(a - b) >> 1) - 2048;
            } else {
                accumulated = a >= 0 ? b : -b;
            }

            // For one term, reciprocal_q12 is exactly 4096, so the existing
            // mean expression ((accumulated * 4096) >> 12) is accumulated.
            const int index = (128 + (accumulated >> 5) + static_cast<int>(hue)) & 255;
            out[col] = pal(palette, static_cast<unsigned>(index), dither, x);
        }
    }
}

void renderRetroParamLabSpecializedBlend(uint16_t* dst, int x0, int y0, int w, int h,
                                         uint32_t tick, const RetroParamLabParams& input) {
    const int blend = clamp(input.blend, 0, 3);
    if (clamp(input.layers, 1, 8) == 1 && clamp(input.detail, 1, 4) == 1) {
        switch (blend) {
            case 0: renderRetroParamLabSingleTermImpl<0>(dst, x0, y0, w, h, tick, input); break;
            case 1: renderRetroParamLabSingleTermImpl<1>(dst, x0, y0, w, h, tick, input); break;
            case 2: renderRetroParamLabSingleTermImpl<2>(dst, x0, y0, w, h, tick, input); break;
            default: renderRetroParamLabSingleTermImpl<3>(dst, x0, y0, w, h, tick, input); break;
        }
        return;
    }

    switch (blend) {
        case 0: renderRetroParamLabBlendSpecializedImpl<0>(dst, x0, y0, w, h, tick, input); break;
        case 1: renderRetroParamLabBlendSpecializedImpl<1>(dst, x0, y0, w, h, tick, input); break;
        case 2: renderRetroParamLabBlendSpecializedImpl<2>(dst, x0, y0, w, h, tick, input); break;
        default: renderRetroParamLabBlendSpecializedImpl<3>(dst, x0, y0, w, h, tick, input); break;
    }
}
#endif

// Fixed two-term workloads avoid runtime nesting and reciprocal arithmetic.
// Shape 0 is 2x1: (u+v,2v-u) plus (3u+v+127,4v-u+191).
// Shape 1 is 1x2: (u+v,2v-u) plus (u+2v+71,2v-2u+113).
template <int Blend>
static inline int blendRicherTerm(int a, int b) {
    if constexpr (Blend == 0) return (a + b) >> 1;
    if constexpr (Blend == 1) return (a * b) >> 12;
    if constexpr (Blend == 2) return (absValue(a - b) >> 1) - 2048;
    return a >= 0 ? b : -b;
}

template <int Blend, int Shape>
static void renderRicherTwoTerms(uint16_t* dst, int x0, int y0, int w, int h,
                                uint32_t tick, const RetroParamLabParams& input) {
    const unsigned speed = static_cast<unsigned>(clamp(input.speed, 0, 8));
    const int scale = clamp(input.scale_q8, 64, 1024);
    const uint32_t phase = static_cast<uint32_t>(input.phase >> 6) + tick * speed;
    const uint32_t phase3 = phase * 3U;
    const int hue = 128 + input.hue;
    const uint32_t* palette = kPalette[kPrism];
    for (int row = 0; row < h; ++row) {
        const int y = y0 + row;
        const int v = ((y - 120) * scale) >> 5;
        const uint32_t a0 = static_cast<uint32_t>(v) + phase;
        const uint32_t b0 = static_cast<uint32_t>(2 * v) + phase3;
        const uint32_t a1 = static_cast<uint32_t>(Shape == 0 ? v + 127 : 2 * v + 71) + phase;
        const uint32_t b1 = static_cast<uint32_t>(Shape == 0 ? 4 * v + 191 : 2 * v + 113) + phase3;
        const uint32_t* dither = kDither[y & 3];
        uint16_t* out = dst + row * w;
        int u_q5 = (x0 - 160) * scale;
        for (int col = 0; col < w; ++col, u_q5 += scale) {
            const int x = x0 + col;
            const int u = u_q5 >> 5;
            const int term0 = blendRicherTerm<Blend>(sinQ12(a0 + static_cast<uint32_t>(u)),
                                                   sinQ12(b0 - static_cast<uint32_t>(u)));
            const int term1 = blendRicherTerm<Blend>(
                sinQ12(a1 + static_cast<uint32_t>(Shape == 0 ? 3 * u : u)),
                sinQ12(b1 - static_cast<uint32_t>(Shape == 0 ? u : 2 * u)));
            // Two terms use reciprocal 2048. Arithmetic shift is identical
            // to the reference's ((sum*2048)>>12), including negative values.
            const unsigned index = static_cast<unsigned>(hue + ((term0 + term1) >> 6)) & 255U;
            out[col] = pal(palette, index, dither, x);
        }
    }
}

template <int Shape>
static void selectRicherBlend(uint16_t* dst, int x, int y, int w, int h,
                              uint32_t tick, const RetroParamLabParams& input) {
    switch (clamp(input.blend, 0, 3)) {
        case 0: renderRicherTwoTerms<0, Shape>(dst, x, y, w, h, tick, input); break;
        case 1: renderRicherTwoTerms<1, Shape>(dst, x, y, w, h, tick, input); break;
        case 2: renderRicherTwoTerms<2, Shape>(dst, x, y, w, h, tick, input); break;
        default: renderRicherTwoTerms<3, Shape>(dst, x, y, w, h, tick, input); break;
    }
}

void renderRetroParamLabRicherOptimized(uint16_t* dst, int x, int y, int w, int h,
                                       uint32_t tick, const RetroParamLabParams& input) {
    if (!dst || w <= 0 || h <= 0) return;
    const int layers = clamp(input.layers, 1, 8);
    const int detail = clamp(input.detail, 1, 4);
    if (layers == 2 && detail == 1) selectRicherBlend<0>(dst, x, y, w, h, tick, input);
    else if (layers == 1 && detail == 2) selectRicherBlend<1>(dst, x, y, w, h, tick, input);
    else {
#if defined(VLAB_RETRO_PFX_SPECIALIZED_BLEND)
        renderRetroParamLabSpecializedBlend(dst, x, y, w, h, tick, input);
#else
        renderRetroParamLab(dst, x, y, w, h, tick, input);
#endif
    }
}

#if defined(VLAB_RETRO_PFX_PHASE_CACHE)
void renderRetroParamLabCachedPhases(uint16_t* dst, int x0, int y0, int w, int h,
                                     uint32_t tick, const RetroParamLabParams& input) {
    if (!dst || w <= 0 || h <= 0) return;
    // Retain the reference renderer's general tile-coordinate behavior outside
    // the fixed native-screen region supported by the cache.
    if (x0 < 0 || y0 < 0 || w > kPhaseCacheWidth || h > kPhaseCacheHeight ||
        x0 > kPhaseCacheWidth - w || y0 > kPhaseCacheHeight - h) {
        renderRetroParamLab(dst, x0, y0, w, h, tick, input);
        return;
    }

    const uint16_t phase_q16 = input.phase;
    const unsigned speed = static_cast<unsigned>(clamp(input.speed, 0, 8));
    const unsigned hue = input.hue;
    const int scale_q8 = clamp(input.scale_q8, 64, 1024);
    const int layers = clamp(input.layers, 1, 8);
    const int blend = clamp(input.blend, 0, 3);
    const int detail = clamp(input.detail, 1, 4);
    const int terms = layers * detail;
    const int reciprocal_q12 = 4096 / terms;
    const uint32_t phase = static_cast<uint32_t>(phase_q16 >> 6) + tick * speed;
    const uint32_t phase3 = phase * 3U;
    const uint32_t* palette = kPalette[kPrism];

    preparePhaseIndexCache(scale_q8);

    uint16_t phase_a[kPhaseCacheLayers][kPhaseCacheHarmonics]{};
    uint16_t phase_b[kPhaseCacheLayers][kPhaseCacheHarmonics]{};
    for (int layer = 0; layer < layers; ++layer) {
        for (int harmonic = 0; harmonic < detail; ++harmonic) {
            phase_a[layer][harmonic] = phaseIndex(
                phase + static_cast<uint32_t>(layer * 127 + harmonic * 71));
            phase_b[layer][harmonic] = phaseIndex(
                phase3 + static_cast<uint32_t>(layer * 191 + harmonic * 113));
        }
    }

    for (int row = 0; row < h; ++row) {
        const int y = y0 + row;
        const uint32_t* dither = kDither[y & 3];
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            int accumulated = 0;
            for (int layer = 0; layer < layers; ++layer) {
                for (int harmonic = 0; harmonic < detail; ++harmonic) {
                    const int a = sinQ12(static_cast<uint32_t>(
                        g_x_layer_phase[layer][x] + g_y_harmonic_phase[harmonic][y] +
                        phase_a[layer][harmonic]));
                    const int b = sinQ12(static_cast<uint32_t>(
                        g_y_layer_phase[layer][y] + g_x_negative_harmonic[harmonic][x] +
                        phase_b[layer][harmonic]));
                    switch (blend) {
                        case 0: accumulated += (a + b) >> 1; break;
                        case 1: accumulated += (a * b) >> 12; break;
                        case 2: accumulated += (absValue(a - b) >> 1) - 2048; break;
                        default: accumulated += a >= 0 ? b : -b; break;
                    }
                }
            }

            const int mean = (accumulated * reciprocal_q12) >> 12;
            const int index = (128 + (mean >> 5) + static_cast<int>(hue)) & 255;
            out[col] = pal(palette, static_cast<unsigned>(index), dither, x);
        }
    }
}
#endif

}  // namespace vl
