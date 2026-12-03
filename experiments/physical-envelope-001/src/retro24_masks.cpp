#include "retro24_masks.h"

#include <stdint.h>

namespace {

constexpr uint16_t rgb565(unsigned r, unsigned g, unsigned b) {
    return static_cast<uint16_t>(((r & 0xf8U) << 8) | ((g & 0xfcU) << 3) | (b >> 3));
}

// Sixteen-color, 5:6:5 palettes. Each scene uses only a compact indexed ramp;
// the color vocabulary carries most of the visual complexity.
static const uint16_t kPalettes[8][16] = {
    {rgb565(1,5,18),rgb565(4,18,47),rgb565(0,52,94),rgb565(0,112,156),rgb565(0,191,199),rgb565(39,240,193),rgb565(140,255,176),rgb565(255,241,129),rgb565(255,177,77),rgb565(255,97,102),rgb565(213,48,151),rgb565(135,47,182),rgb565(73,63,201),rgb565(43,101,220),rgb565(128,185,255),rgb565(238,245,255)},
    {rgb565(1,2,14),rgb565(13,8,37),rgb565(40,12,75),rgb565(83,14,125),rgb565(148,13,159),rgb565(225,32,151),rgb565(255,78,125),rgb565(255,142,104),rgb565(255,207,127),rgb565(255,249,186),rgb565(176,255,213),rgb565(88,232,221),rgb565(37,168,216),rgb565(38,99,183),rgb565(76,55,146),rgb565(193,188,245)},
    {rgb565(0,5,16),rgb565(0,23,47),rgb565(0,63,91),rgb565(0,123,126),rgb565(19,185,145),rgb565(87,226,150),rgb565(175,241,149),rgb565(245,231,142),rgb565(248,184,111),rgb565(229,123,92),rgb565(183,75,98),rgb565(124,44,120),rgb565(78,41,137),rgb565(58,71,155),rgb565(80,128,170),rgb565(189,217,225)},
    {rgb565(0,0,0),rgb565(2,8,31),rgb565(4,27,70),rgb565(0,63,128),rgb565(0,122,173),rgb565(0,190,203),rgb565(38,240,191),rgb565(166,255,142),rgb565(255,243,105),rgb565(255,174,51),rgb565(245,101,30),rgb565(224,37,57),rgb565(185,22,119),rgb565(126,34,171),rgb565(75,69,196),rgb565(222,234,255)},
    {rgb565(2,2,15),rgb565(5,18,47),rgb565(7,44,89),rgb565(8,76,118),rgb565(5,114,139),rgb565(3,152,154),rgb565(25,184,158),rgb565(85,209,146),rgb565(169,221,127),rgb565(240,211,112),rgb565(253,174,103),rgb565(237,125,114),rgb565(200,82,138),rgb565(144,58,151),rgb565(91,56,133),rgb565(197,199,229)},
    {rgb565(0,4,19),rgb565(0,21,54),rgb565(0,55,100),rgb565(0,103,139),rgb565(13,158,171),rgb565(58,201,195),rgb565(126,231,199),rgb565(191,248,200),rgb565(244,246,179),rgb565(255,217,139),rgb565(255,170,108),rgb565(249,117,101),rgb565(220,71,124),rgb565(170,50,147),rgb565(112,54,155),rgb565(57,74,145)},
    {rgb565(0,1,12),rgb565(0,13,37),rgb565(0,35,76),rgb565(4,68,120),rgb565(12,111,161),rgb565(23,160,190),rgb565(47,205,196),rgb565(95,235,179),rgb565(160,247,148),rgb565(217,239,115),rgb565(255,213,87),rgb565(255,163,71),rgb565(240,104,77),rgb565(200,54,101),rgb565(139,29,124),rgb565(74,33,115)},
    {rgb565(1,3,19),rgb565(1,16,41),rgb565(0,38,76),rgb565(0,79,121),rgb565(0,137,166),rgb565(20,197,187),rgb565(89,235,191),rgb565(170,252,190),rgb565(245,241,166),rgb565(255,205,128),rgb565(252,150,95),rgb565(228,90,106),rgb565(183,48,131),rgb565(127,36,151),rgb565(73,44,145),rgb565(228,237,255)}
};

inline uint8_t tri(uint8_t phase) {
    const uint32_t up = static_cast<uint32_t>(phase & 0x7fU) << 1;
    const uint32_t down = 255U - up;
    const uint32_t mask = 0U - static_cast<uint32_t>(phase >> 7);
    return static_cast<uint8_t>((up & ~mask) | (down & mask));
}

// Coordinate deltas at all call sites are bounded to [-255,255]. The unsigned
// fold avoids signed overflow and implementation-defined right shifts.
inline uint8_t absInt(int value) {
    const uint32_t bits = static_cast<uint32_t>(value);
    const uint32_t sign = bits >> 31;
    const uint32_t mask = 0U - sign;
    return static_cast<uint8_t>((bits ^ mask) + sign);
}

template <unsigned S>
void renderImpl(uint16_t* dst, int x, int y, int w, int h, uint32_t tick) {
    const uint16_t* palette = kPalettes[S];
    for (int row = 0; row < h; ++row) {
        const int py = y + row;
        uint16_t* out = dst + row * w;
        if constexpr (S == 0) {
            uint8_t a = static_cast<uint8_t>(x * 3 + py * 5 + tick * 2U);
            uint8_t b = static_cast<uint8_t>(x * 5 - py * 2 + tick * 3U + 71U);
            for (int col = 0; col < w; ++col) {
                const uint8_t va = tri(a), vb = tri(b);
                const uint8_t idx = static_cast<uint8_t>(((va >> 4) + (vb >> 4)) & 15U);
                out[col] = palette[idx];
                a = static_cast<uint8_t>(a + 3U); b = static_cast<uint8_t>(b + 5U);
            }
        } else if constexpr (S == 1) {
            // Two unrelated diagonal carriers beat against a four-state bitplane.
            uint8_t a = static_cast<uint8_t>(x + py * 2 + tick * 2U);
            uint8_t b = static_cast<uint8_t>(x * 3 - py + tick * 3U + 39U);
            // This carrier advances one unit per pixel after x=0 is seeded.
            // Include the x displacement after the coarse row/time phase so
            // arbitrary tiles match the corresponding full-frame pixels.
            uint8_t lattice = static_cast<uint8_t>(((py + (tick >> 2)) >> 3) +
                                                   static_cast<unsigned>(x));
            for (int col = 0; col < w; ++col) {
                const uint8_t u = tri(a) >> 4, v = tri(b) >> 4;
                const uint8_t idx = static_cast<uint8_t>((u + (v << 1) + (lattice & 3U)) & 15U);
                out[col] = palette[idx];
                a = static_cast<uint8_t>(a + 1U); b = static_cast<uint8_t>(b + 3U); ++lattice;
            }
        } else if constexpr (S == 2) {
            const int ay = absInt(py - 120);
            uint8_t ripple = static_cast<uint8_t>(x * 3 + py * 5 + tick * 2U);
            uint8_t diagonal = static_cast<uint8_t>(x - py * 2 + tick * 3U);
            for (int col = 0; col < w; ++col) {
                const int ax = absInt(x + col - 160);
                const uint8_t diamond = static_cast<uint8_t>((ax + ay) * 3 + tick * 2U);
                const uint8_t ring = tri(diamond);
                const uint8_t wave = tri(static_cast<uint8_t>(ripple + (diagonal >> 2)));
                const uint8_t idx = static_cast<uint8_t>(((ring >> 4) + (wave >> 5) * 3U) & 15U);
                out[col] = palette[idx];
                ripple = static_cast<uint8_t>(ripple + 3U); diagonal = static_cast<uint8_t>(diagonal + 1U);
            }
        } else if constexpr (S == 3) {
            // RGB222-style quantization: six channel states compose to 64 colors.
            uint8_t rphase = static_cast<uint8_t>(x * 3 + py * 5 + tick * 2U);
            uint8_t gphase = static_cast<uint8_t>(x * 5 - py * 7 + tick * 3U + 93U);
            uint8_t bphase = static_cast<uint8_t>(x * 7 + py * 3 - tick + 171U);
            for (int col = 0; col < w; ++col) {
                const uint8_t r2 = (rphase >> 4) & 3U;
                const uint8_t g2 = (gphase >> 4) & 3U;
                const uint8_t b2 = (bphase >> 4) & 3U;
                const uint16_t r5 = static_cast<uint16_t>(r2 * 10U + (r2 >> 1));
                const uint16_t g6 = static_cast<uint16_t>(g2 * 21U);
                const uint16_t b5 = static_cast<uint16_t>(b2 * 10U + (b2 >> 1));
                out[col] = static_cast<uint16_t>((r5 << 11) | (g6 << 5) | b5);
                rphase = static_cast<uint8_t>(rphase + 3U);
                gphase = static_cast<uint8_t>(gphase + 5U);
                bphase = static_cast<uint8_t>(bphase + 7U);
            }
        } else if constexpr (S == 4) {
            // Binary ARGB1555-like transparency resolves two fields into 16 colors.
            uint8_t a = static_cast<uint8_t>(x * 2 + py * 3 + tick * 2U);
            uint8_t b = static_cast<uint8_t>(x * 5 - py * 2 + tick * 3U + 121U);
            uint8_t plane = static_cast<uint8_t>(x + (py >> 2) + (tick >> 3));
            for (int col = 0; col < w; ++col) {
                const uint8_t va = tri(a), vb = tri(b);
                const uint8_t mask = static_cast<uint8_t>(((plane >> 1) ^ (plane >> 3)) & 1U);
                const uint8_t base = static_cast<uint8_t>((va + (vb >> 1)) >> 4);
                const uint8_t xor_mask = static_cast<uint8_t>(0U - mask) & 9U;
                const uint8_t idx = static_cast<uint8_t>((base ^ xor_mask) & 15U);
                out[col] = palette[idx];
                a = static_cast<uint8_t>(a + 2U); b = static_cast<uint8_t>(b + 5U); ++plane;
            }
        } else if constexpr (S == 5) {
            // Broad auroral curtains with a fine carrier folded into a 4-bit ramp.
            uint8_t broad = static_cast<uint8_t>(py * 2 + tick * 2U);
            uint8_t fine = static_cast<uint8_t>(x * 5 + py * 3 + tick * 3U);
            uint8_t cross = static_cast<uint8_t>(x * 2 - py * 3 + tick + 43U);
            for (int col = 0; col < w; ++col) {
                const uint8_t envelope = tri(static_cast<uint8_t>(broad + (tri(cross) >> 3)));
                const uint8_t carrier = tri(fine);
                const uint8_t idx = static_cast<uint8_t>(((envelope >> 5) * 5U + (carrier >> 6)) & 15U);
                out[col] = palette[idx];
                fine = static_cast<uint8_t>(fine + 5U); cross = static_cast<uint8_t>(cross + 2U);
            }
        } else if constexpr (S == 6) {
            // Nested diamond rays: max/min norm replaces square roots and division.
            const uint8_t ay = absInt(py - 120);
            uint8_t carrier = static_cast<uint8_t>(x * 3 + py * 5 + tick * 2U);
            for (int col = 0; col < w; ++col) {
                const uint8_t ax = absInt(x + col - 160);
                const uint16_t delta = static_cast<uint16_t>(
                    static_cast<uint16_t>(ax) - static_cast<uint16_t>(ay));
                const uint8_t take_x = static_cast<uint8_t>(1U - (delta >> 15));
                const uint8_t select_x = static_cast<uint8_t>(0U - take_x);
                const uint8_t keep_y = static_cast<uint8_t>(~select_x);
                const uint8_t hi = static_cast<uint8_t>((ax & select_x) | (ay & keep_y));
                const uint8_t lo = static_cast<uint8_t>((ay & select_x) | (ax & keep_y));
                const uint8_t ray = static_cast<uint8_t>((hi * 3 + lo * 2) + (tick << 1));
                const uint8_t band = tri(ray);
                const uint8_t texture = tri(carrier);
                const uint8_t idx = static_cast<uint8_t>(((band >> 4) ^ (texture >> 5)) & 15U);
                out[col] = palette[idx];
                carrier = static_cast<uint8_t>(carrier + 3U);
            }
        } else {
            // Three bitplanes make a shifting tiled mask over a low-frequency color field.
            uint8_t field = static_cast<uint8_t>(x * 2 + py * 3 + tick * 2U);
            uint8_t carrier = static_cast<uint8_t>(x * 5 - py * 3 + tick * 3U + 87U);
            uint8_t mask = static_cast<uint8_t>(x + (py >> 2) + (tick >> 4));
            for (int col = 0; col < w; ++col) {
                const uint8_t lo = tri(field) >> 5;
                const uint8_t hi = tri(carrier) >> 5;
                const uint8_t planes = static_cast<uint8_t>((mask ^ (mask >> 2) ^ (mask >> 4)) & 3U);
                const uint8_t idx = static_cast<uint8_t>((lo + (hi << 1) + planes * 3U) & 15U);
                out[col] = palette[idx];
                field = static_cast<uint8_t>(field + 2U); carrier = static_cast<uint8_t>(carrier + 5U); ++mask;
            }
        }
    }
}

}  // namespace

namespace vl {

const char* retro24MasksName(unsigned local_scene) {
    static const char* const names[8] = {
        "prism-plasma", "lattice-moire", "diamond-ripple", "rgb222-spectrum",
        "argb-mask-bloom", "aurora-curtains", "diamond-rayfield", "bitplane-mosaic"
    };
    return local_scene < 8U ? names[local_scene] : "unknown";
}

void renderRetro24Masks(uint16_t* dst, int x, int y, int w, int h,
                        uint32_t tick, unsigned local_scene) {
    if (!dst || x < 0 || y < 0 || w <= 0 || h <= 0 ||
        w > 320 || h > 240 || x > 320 - w || y > 240 - h ||
        local_scene >= 8U)
        return;
    switch (local_scene) {
    case 0: renderImpl<0>(dst, x, y, w, h, tick); break;
    case 1: renderImpl<1>(dst, x, y, w, h, tick); break;
    case 2: renderImpl<2>(dst, x, y, w, h, tick); break;
    case 3: renderImpl<3>(dst, x, y, w, h, tick); break;
    case 4: renderImpl<4>(dst, x, y, w, h, tick); break;
    case 5: renderImpl<5>(dst, x, y, w, h, tick); break;
    case 6: renderImpl<6>(dst, x, y, w, h, tick); break;
    case 7: renderImpl<7>(dst, x, y, w, h, tick); break;
    default: return;
    }
}

}  // namespace vl
