// Isolated, serial-controlled full-resolution field for parameter sweeps.
#include "retro_param_lab.h"

#include "hq_kit.h"

namespace vl {
namespace {
using namespace hq;

inline int absValue(int value) { return value < 0 ? -value : value; }
inline int clamp(int value, int lo, int hi) { return value < lo ? lo : (value > hi ? hi : value); }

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
                    const int a = sinQ12(static_cast<uint32_t>(
                        u * fx + v * harmonic_scale + static_cast<int>(phase) +
                        layer * 127 + harmonic * 71));
                    const int b = sinQ12(static_cast<uint32_t>(
                        v * fy - u * harmonic_scale + static_cast<int>(phase * 3U) +
                        layer * 191 + harmonic * 113));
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

}  // namespace vl
