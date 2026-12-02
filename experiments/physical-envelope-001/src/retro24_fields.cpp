#include "retro24_fields.h"

namespace vl {
namespace {
constexpr int kWidth = 320;
constexpr int kHeight = 240;

// Quarter-wave sine table, Q7. One table lookup per sampled field; no libm.
constexpr uint8_t kSinQuarter[64] = {
    0, 3, 6, 9, 13, 16, 19, 22, 25, 28, 31, 34, 37, 40, 43, 46,
    49, 52, 55, 58, 61, 64, 66, 69, 72, 74, 77, 79, 82, 84, 86, 89,
    91, 93, 95, 97, 99, 101, 103, 105, 107, 108, 110, 112, 113, 114, 116, 117,
    118, 119, 120, 121, 122, 123, 124, 124, 125, 126, 126, 126, 127, 127, 127, 127
};

// Sixteen-color RGB565 palettes evoke the saturated, low-bandwidth DOS/demo look.
constexpr uint16_t kPalettes[8][16] = {
    {0x0001,0x0866,0x08aa,0x288f,0x4074,0x80b5,0xc0d6,0xe171,0xfa2b,0xfbe9,0xfdc6,0x9690,0x2f59,0x1d19,0x0ad9,0x016d},
    {0x0000,0x1005,0x200a,0x480f,0x7014,0xb053,0xf071,0xf9ca,0xfb23,0xfd23,0xff23,0x8f06,0x1ee9,0x0d51,0x03b9,0x01cc},
    {0x0043,0x08e7,0x098b,0x0b10,0x0cb5,0x1dd6,0x2f17,0x86d1,0xe6ab,0xf567,0xfc44,0xdac4,0xb964,0x60e3,0x0862,0x0843},
    {0x0022,0x1868,0x28ae,0x2294,0x145a,0x25bb,0x371d,0x947a,0xf1b7,0xfbaf,0xfd87,0xfeae,0xffb6,0x83ec,0x0022,0x0022},
    {0x0001,0x0085,0x00e9,0x024e,0x03b2,0x0d15,0x1678,0x3732,0x57ed,0xa78a,0xf728,0xf506,0xf304,0x91a6,0x3067,0x1824},
    {0x0800,0x2000,0x3800,0x6000,0x8820,0xb080,0xd8c0,0xe9a0,0xfa60,0xfba0,0xfce1,0xfe04,0xff28,0xff91,0xfff9,0x840c},
    {0x0002,0x0087,0x00eb,0x0a11,0x1357,0x2cda,0x4e7d,0x973e,0xdfff,0xb67f,0x8cde,0x7b5b,0x61d7,0x3910,0x1048,0x0825},
    {0x0001,0x1028,0x284e,0x11d5,0x033b,0x051a,0x06d8,0x272f,0x3f66,0x9f65,0xf763,0xfd23,0xfae2,0xe1c9,0xd0b0,0x6869}
};

inline uint8_t bytePhase(uint32_t value) {
    return static_cast<uint8_t>(value);
}

inline int16_t sinQ7(uint8_t phase) {
    const uint8_t quadrant = static_cast<uint8_t>(phase >> 6);
    uint8_t index = static_cast<uint8_t>(phase & 63U);
    if (quadrant & 1U) index = static_cast<uint8_t>(63U - index);
    const int16_t value = kSinQuarter[index];
    return (quadrant & 2U) ? static_cast<int16_t>(-value) : value;
}

inline uint8_t absInt(int value) {
    return static_cast<uint8_t>(value < 0 ? -value : value);
}

inline uint8_t max8(uint8_t a, uint8_t b) { return a > b ? a : b; }
inline uint8_t min8(uint8_t a, uint8_t b) { return a < b ? a : b; }

inline uint8_t fieldIndex(int value) {
    return static_cast<uint8_t>((value + 512) >> 6) & 15U;
}

// Four-state triangle wave formed from phase bits. This is intentionally cheap:
// the original sine-mask fields exceeded the display's 24 fps service budget.
inline uint8_t tri4(uint8_t phase) {
    const uint8_t up = static_cast<uint8_t>((phase >> 5) & 3U);
    const uint8_t down = static_cast<uint8_t>(3U - up);
    const uint8_t mask = static_cast<uint8_t>(0U - (phase >> 7));
    return static_cast<uint8_t>((up & static_cast<uint8_t>(~mask)) | (down & mask));
}

bool validTile(const uint16_t* dst, int x, int y, int w, int h) {
    return dst && x >= 0 && y >= 0 && w > 0 && h > 0 &&
           x <= kWidth - w && y <= kHeight - h;
}

// 0: Violet Plasma — four smooth low-frequency waves form nested color clouds.
// Cost: two sine-table reads per pixel, two row-hoisted reads per row, one palette read.
void plasma(uint16_t* dst, int x, int y, int w, int h, uint8_t t, uint8_t slow) {
    const uint16_t* pal = kPalettes[0];
    for (int row = 0; row < h; ++row) {
        const int yy = y + row;
        const int16_t rowA = sinQ7(bytePhase(yy * 3 + t * 2U + slow));
        const int16_t rowB = sinQ7(bytePhase(yy * 5 - t * 3U));
        uint8_t px = bytePhase(x * 2 + t * 3U);
        uint8_t diag = bytePhase(x + yy * 2 - t * 2U);
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col) {
            const int16_t value = static_cast<int16_t>(
                rowA + rowB + sinQ7(px) + sinQ7(diag));
            out[col] = pal[fieldIndex(value)];
            px = static_cast<uint8_t>(px + 2U);
            diag = static_cast<uint8_t>(diag + 1U);
        }
    }
}

// 1: Prism Moire — four inexpensive binary carrier planes make broad beat bands.
// Cost: four phase increments, shifts and bit tests per pixel; no lookup or multiply in-loop.
void prismMoire(uint16_t* dst, int x, int y, int w, int h, uint8_t t, uint8_t slow) {
    const uint16_t* pal = kPalettes[1];
    for (int row = 0; row < h; ++row) {
        const int yy = y + row;
        uint8_t a = bytePhase(x + yy + t + slow);
        uint8_t b = bytePhase(x + yy * 2 - t * 2U);
        uint8_t c = bytePhase(x * 2 - yy + t * 3U);
        uint8_t d = bytePhase(x * 2 + (yy >> 1) - t * 4U);
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col) {
            const uint8_t planes = static_cast<uint8_t>(
                (((a >> 4) & 1U)      ) |
                (((b >> 4) & 1U) << 1U) |
                (((c >> 4) & 1U) << 2U) |
                (((d >> 4) & 1U) << 3U));
            out[col] = pal[planes];
            a = static_cast<uint8_t>(a + 1U);
            b = static_cast<uint8_t>(b + 1U);
            c = static_cast<uint8_t>(c + 2U);
            d = static_cast<uint8_t>(d + 2U);
        }
    }
}

// 2: Orbit Moire — paired four-state diamond rings beat against a diagonal carrier.
// Phase-bit triangles preserve the interference structure without per-pixel libm/table waves.
void orbitMoire(uint16_t* dst, int x, int y, int w, int h, uint8_t t, uint8_t slow) {
    const uint16_t* pal = kPalettes[2];
    for (int row = 0; row < h; ++row) {
        const int yy = y + row;
        const uint8_t dyA = absInt(yy - 120);
        const uint8_t dyB = absInt(yy - 72);
        uint8_t diagonal = bytePhase(x * 2 + yy * 3 + t * 2U);
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col) {
            const int xx = x + col;
            const uint8_t dxA = absInt(xx - 160);
            const uint8_t dxB = absInt(xx - 236);
            const uint8_t rA = static_cast<uint8_t>(
                max8(dxA, dyA) + (min8(dxA, dyA) >> 1));
            const uint8_t rB = static_cast<uint8_t>(
                max8(dxB, dyB) + (min8(dxB, dyB) >> 1));
            const uint8_t ringA = tri4(bytePhase(rA * 3U + t * 2U + slow));
            const uint8_t ringB = tri4(bytePhase(rB * 2U - t * 3U));
            const uint8_t carrier = tri4(diagonal);
            const uint8_t index = static_cast<uint8_t>(
                (ringA + (ringB << 1U) + (carrier << 2U)) & 15U);
            out[col] = pal[index];
            diagonal = static_cast<uint8_t>(diagonal + 2U);
        }
    }
}

// 3: Four-Plane Garden — four phase-bit masks pack into a 16-color interference field.
// The binary carrier planes retain the nested geometry while removing sine-table work.
void fourPlaneGarden(uint16_t* dst, int x, int y, int w, int h, uint8_t t, uint8_t slow) {
    const uint16_t* pal = kPalettes[3];
    for (int row = 0; row < h; ++row) {
        const int yy = y + row;
        uint8_t p0 = bytePhase(x * 3 + yy * 2 + t * 2U);
        uint8_t p1 = bytePhase(x * 2 - yy * 3 - t);
        uint8_t p2 = bytePhase(x * 5 + yy + t * 3U);
        uint8_t p3 = bytePhase(x + yy * 5 - t * 2U + slow);
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col) {
            const uint8_t planes = static_cast<uint8_t>(
                ((p0 >> 7) ^ 1U) |
                (((p1 >> 7) ^ 1U) << 1U) |
                (((p2 >> 7) ^ 1U) << 2U) |
                (((p3 >> 7) ^ 1U) << 3U));
            out[col] = pal[planes];
            p0 = static_cast<uint8_t>(p0 + 3U);
            p1 = static_cast<uint8_t>(p1 + 2U);
            p2 = static_cast<uint8_t>(p2 + 5U);
            p3 = static_cast<uint8_t>(p3 + 1U);
        }
    }
}

// 4: Cobalt Vectorwell — approximate polar rings twist around a bright off-axis core.
// Cost: one approximate radius, three sine-table reads and one palette read per pixel.
void cobaltVectorwell(uint16_t* dst, int x, int y, int w, int h, uint8_t t, uint8_t slow) {
    const uint16_t* pal = kPalettes[4];
    for (int row = 0; row < h; ++row) {
        const int yy = y + row;
        const uint8_t dy = absInt(yy - 122);
        uint8_t diagonal = bytePhase(x - yy + t * 2U + slow);
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col) {
            const uint8_t dx = absInt((x + col) - 158);
            const uint8_t radius = static_cast<uint8_t>(
                max8(dx, dy) + (min8(dx, dy) >> 1));
            const uint8_t ripple = bytePhase(radius * 4U - t * 3U);
            const uint8_t arm = bytePhase(radius * 2U + diagonal);
            const int16_t value = static_cast<int16_t>(
                sinQ7(ripple) + sinQ7(arm) + sinQ7(diagonal));
            out[col] = pal[fieldIndex(value)];
            diagonal = static_cast<uint8_t>(diagonal + 1U);
        }
    }
}

// 5: Amber Tide — row-hoisted travelling bands with a finer diagonal glimmer.
// Cost: two sine-table reads per row and two per pixel; phases advance by addition.
void amberTide(uint16_t* dst, int x, int y, int w, int h, uint8_t t, uint8_t slow) {
    const uint16_t* pal = kPalettes[5];
    for (int row = 0; row < h; ++row) {
        const int yy = y + row;
        const int16_t rowWave = sinQ7(bytePhase(yy * 2 + t * 3U));
        const int16_t rowFold = sinQ7(bytePhase(yy * 5 - t + slow));
        uint8_t horizontal = bytePhase(x * 2 - t * 2U);
        uint8_t diagonal = bytePhase(x * 3 + yy * 2 + t);
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col) {
            const int16_t value = static_cast<int16_t>(
                rowWave + rowFold + sinQ7(horizontal) + sinQ7(diagonal));
            out[col] = pal[fieldIndex(value)];
            horizontal = static_cast<uint8_t>(horizontal + 2U);
            diagonal = static_cast<uint8_t>(diagonal + 3U);
        }
    }
}

// 6: Bitplane Current — a cellular-style XOR recurrence feeds coarse 4-bit color planes.
// Cost: shifts, XOR/AND, and palette lookup per pixel; no trig, multiply, or radial math.
void bitplaneCurrent(uint16_t* dst, int x, int y, int w, int h,
                     uint8_t t, uint8_t slow) {
    const uint16_t* pal = kPalettes[6];
    for (int row = 0; row < h; ++row) {
        const int yy = y + row;
        const uint8_t gy = bytePhase(static_cast<uint32_t>(yy + t + (slow >> 1)) >> 3);
        const uint8_t phaseOrigin = bytePhase(t * 2U + slow * 3U);
        const uint16_t cellPhase = static_cast<uint16_t>(phaseOrigin) +
                                   static_cast<uint16_t>(x);
        uint8_t gx = static_cast<uint8_t>(cellPhase >> 2);
        uint8_t cellRemainder = static_cast<uint8_t>(cellPhase & 3U);
        uint8_t carrierPhase = bytePhase(x + t * 3U + slow);
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col) {
            const uint8_t spread = static_cast<uint8_t>(gx ^ (gy * 13U) ^ (gx & (gy << 1U)));
            const uint8_t feedback = static_cast<uint8_t>(spread ^ (spread >> 2U) ^
                                                           (spread >> 5U) ^ (gx >> 1U));
            const uint8_t carrier = static_cast<uint8_t>((carrierPhase >> 3) & 15U);
            const uint8_t planes = static_cast<uint8_t>((feedback >> 3U) ^
                                                         ((feedback >> 1U) & 7U) ^ carrier);
            out[col] = pal[planes & 15U];
            carrierPhase = static_cast<uint8_t>(carrierPhase + 1U);
            if (cellRemainder == 3U) {
                cellRemainder = 0;
                gx = static_cast<uint8_t>(gx + 1U);
            } else {
                cellRemainder = static_cast<uint8_t>(cellRemainder + 1U);
            }
        }
    }
}

// 7: RGB Memory — drifting sine fields folded into a compact prismatic palette.
// Cost: two sine-table reads per row and two per pixel, plus a two-bit palette xor.
void rgbMemory(uint16_t* dst, int x, int y, int w, int h, uint8_t t, uint8_t slow) {
    const uint16_t* pal = kPalettes[7];
    for (int row = 0; row < h; ++row) {
        const int yy = y + row;
        const int16_t rowA = sinQ7(bytePhase(yy * 3 + t));
        const int16_t rowB = sinQ7(bytePhase(yy * 5 - t * 2U + slow));
        uint8_t xA = bytePhase(x * 2 + t * 3U);
        uint8_t xB = bytePhase(x * 3 - yy * 2 - t);
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col) {
            const int16_t value = static_cast<int16_t>(
                rowA + sinQ7(xA) + rowB + sinQ7(xB));
            const uint8_t index = static_cast<uint8_t>(
                fieldIndex(value) ^ ((xA >> 6) & 3U));
            out[col] = pal[index & 15U];
            xA = static_cast<uint8_t>(xA + 2U);
            xB = static_cast<uint8_t>(xB + 3U);
        }
    }
}

} // namespace

const char* retro24FieldsName(unsigned local_scene) {
    static const char* const names[8] = {
        "violet-plasma", "prism-moire", "orbit-moire", "four-plane-garden",
        "cobalt-vectorwell", "amber-tide", "bitplane-current", "rgb-memory"
    };
    return local_scene < 8U ? names[local_scene] : "unknown";
}

void renderRetro24Fields(uint16_t* dst, int x, int y, int w, int h,
                         uint32_t tick, unsigned local_scene) {
    if (!validTile(dst, x, y, w, h) || local_scene >= 8U) return;
    const uint8_t t = static_cast<uint8_t>(tick);
    const uint8_t slow = static_cast<uint8_t>(tick >> 8);
    switch (local_scene) {
    case 0: plasma(dst, x, y, w, h, t, slow); break;
    case 1: prismMoire(dst, x, y, w, h, t, slow); break;
    case 2: orbitMoire(dst, x, y, w, h, t, slow); break;
    case 3: fourPlaneGarden(dst, x, y, w, h, t, slow); break;
    case 4: cobaltVectorwell(dst, x, y, w, h, t, slow); break;
    case 5: amberTide(dst, x, y, w, h, t, slow); break;
    case 6: bitplaneCurrent(dst, x, y, w, h, t, slow); break;
    default: rgbMemory(dst, x, y, w, h, t, slow); break;
    }
}

} // namespace vl

