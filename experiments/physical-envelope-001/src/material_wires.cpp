#include "material_wires.h"

namespace vl {
namespace {

const int8_t kSine64[64] = {
    0, 12, 25, 37, 49, 60, 71, 81, 90, 98, 106, 112, 117, 122, 125, 127,
    127, 127, 125, 122, 117, 112, 106, 98, 90, 81, 71, 60, 49, 37, 25, 12,
    0, -12, -25, -37, -49, -60, -71, -81, -90, -98, -106, -112, -117, -122,
    -125, -127, -127, -127, -125, -122, -117, -112, -106, -98, -90, -81,
    -71, -60, -49, -37, -25, -12};

// Six screen-anchored, soft-laid cable paths. Keeping the geometry in a tiny
// column cache avoids six trigonometric evaluations for every output pixel.
int16_t g_center[6][kWireFxWidth];
uint32_t g_preparedTick = 0xffffffffu;
bool g_isPrepared = false;

const uint16_t kJacket[6] = {
    0x05D8,  // arctic cyan
    0xD8D2,  // magenta
    0xFD24,  // amber
    0x36B5,  // sea green
    0xA31B,  // violet
    0xFBA0   // warm copper
};

const uint8_t kRadius[6] = {9, 10, 8, 10, 9, 8};

inline int clampi(int value, int low, int high) {
    return value < low ? low : (value > high ? high : value);
}

inline int absI(int value) { return value < 0 ? -value : value; }

inline int sine(int index) { return kSine64[static_cast<unsigned>(index) & 63u]; }

inline uint16_t rgb565(int r, int g, int b) {
    return static_cast<uint16_t>(((clampi(r, 0, 255) >> 3) << 11) |
                                 ((clampi(g, 0, 255) >> 2) << 5) |
                                 (clampi(b, 0, 255) >> 3));
}

inline int expandR(uint16_t c) { return ((c >> 11) & 31) * 255 / 31; }
inline int expandG(uint16_t c) { return ((c >> 5) & 63) * 255 / 63; }
inline int expandB(uint16_t c) { return (c & 31) * 255 / 31; }

inline uint16_t scale565(uint16_t color, int amount, int denominator) {
    return rgb565(expandR(color) * amount / denominator,
                  expandG(color) * amount / denominator,
                  expandB(color) * amount / denominator);
}

inline uint16_t add565(uint16_t a, int r, int g, int b) {
    return rgb565(expandR(a) + r, expandG(a) + g, expandB(a) + b);
}

inline uint16_t blend565(uint16_t a, uint16_t b, int weight, int denominator) {
    return rgb565((expandR(a) * (denominator - weight) + expandR(b) * weight) /
                      denominator,
                  (expandG(a) * (denominator - weight) + expandG(b) * weight) /
                      denominator,
                  (expandB(a) * (denominator - weight) + expandB(b) * weight) /
                      denominator);
}

uint16_t cablePixel(int x, int y, uint32_t tick) {
    // Deep navy laboratory backing with restrained PCB traces and isolated
    // solder specks. It leaves broad negative space around the moving bundle.
    const int diagonal = ((x + (y >> 1)) & 31);
    uint16_t color = rgb565(2 + (diagonal == 0 ? 2 : 0),
                            5 + (diagonal == 0 ? 5 : 0),
                            11 + (diagonal == 0 ? 9 : 0));
    const uint32_t grain = static_cast<uint32_t>(x) * 0x45d9f3bu ^
                           static_cast<uint32_t>(y) * 0x119de1f3u ^ 0x6a09e667u;
    if (((grain ^ (grain >> 16)) & 0x3ffu) == 0u) {
        color = rgb565(8, 29, 39);
    }

    int bestDistance = 1000;
    int bestWire = -1;
    int bestDy = 0;
    for (int wire = 0; wire != 6; ++wire) {
        const int dy = y - g_center[wire][x];
        const int ady = absI(dy);
        const int radius = kRadius[wire];
        const int distance = ady - radius;
        if (distance < bestDistance) {
            bestDistance = distance;
            bestWire = wire;
            bestDy = dy;
        }
    }

    if (bestWire < 0 || bestDistance > 5) return color;

    const int radius = kRadius[bestWire];
    const int ady = absI(bestDy);
    const uint16_t jacket = kJacket[bestWire];
    if (bestDistance >= 0) {
        // A broad, dim bloom separates every strand from the background.
        const int glow = (6 - bestDistance) * 2;
        return add565(color, 0, glow / 2, glow);
    }

    const int radial = clampi((radius - ady) * 100 / radius, 0, 100);
    const int facing = clampi(50 - bestDy * 4, 18, 92);
    const int rib = 84 + (sine((x * 3 + bestWire * 9) / 5) + 127) * 16 / 254;
    const int light = 42 + radial * 34 / 100 + facing / 5 + rib / 9;
    uint16_t body = scale565(jacket, light, 100);

    // Swept specular ribbon and two finer parallel jacket filaments give each
    // cable a round, braided surface rather than a flat stripe.
    const int highlightDy = bestDy + (sine((x / 9 + bestWire * 13) & 63) / 42);
    if (absI(highlightDy + radius / 3) <= 1) {
        body = add565(body, 30, 43, 49);
    }
    if (absI(bestDy - radius / 2) <= 1) {
        body = scale565(body, 72, 100);
    }
    if (absI(bestDy) <= 1) {
        body = add565(body, 14, 21, 25);
    }

    // The connector collars repeat at both ends of the run and catch a narrow
    // silver edge. They follow each deformed centreline rather than a grid.
    const int leftCollar = absI(x - 21);
    const int rightCollar = absI(x - 299);
    const int collarDistance = leftCollar < rightCollar ? leftCollar : rightCollar;
    if (collarDistance <= 4) {
        body = blend565(body, rgb565(74, 99, 117),
                        collarDistance == 0 ? 74 : 44, 100);
        if (collarDistance == 1 || collarDistance == 3) {
            body = add565(body, 24, 29, 33);
        }
    }

    // Bright data packets travel in the cable core; phase depends on both
    // cable and location, so the bundle feels powered without a global scan.
    const int packet = (x * 3 + static_cast<int>((tick & 0x3ffu) * 2u) +
                        bestWire * 37) & 255;
    const int packetDistance = packet < 16 ? packet : 256 - packet;
    const int packetGain = clampi(15 - packetDistance, 0, 15);
    if (absI(bestDy) <= 2 && packetGain > 0) {
        body = add565(body, packetGain * 7 / 3, packetGain * 9 / 3,
                      packetGain * 10 / 3);
    }

    return body;
}

}  // namespace

void prepareWireFx(uint32_t tick) {
    if (g_isPrepared && g_preparedTick == tick) return;
    const int drift = static_cast<int>((tick >> 1) & 63u);
    for (int wire = 0; wire != 6; ++wire) {
        const int base = 36 + wire * 32;
        for (int x = 0; x != kWireFxWidth; ++x) {
            const int slow = sine((x / 7 + drift + wire * 11) & 63);
            const int braid = sine((x / 3 + (drift * 2) + wire * 17) & 63);
            const int small = sine((x / 13 - drift + wire * 7) & 63);
            g_center[wire][x] = static_cast<int16_t>(
                base + slow * 8 / 127 + braid * 3 / 127 + small * 2 / 127);
        }
    }
    g_preparedTick = tick;
    g_isPrepared = true;
}

void renderWireFx(uint16_t* dst, int x0, int y0, int width, int rows,
                  uint32_t tick) {
    if (!dst || width <= 0 || rows <= 0 || x0 < 0 || y0 < 0 ||
        x0 + width > kWireFxWidth || y0 + rows > kWireFxHeight) {
        return;
    }
    prepareWireFx(tick);
    for (int row = 0; row != rows; ++row) {
        uint16_t* out = dst + row * width;
        const int y = y0 + row;
        for (int col = 0; col != width; ++col) {
            const int x = x0 + col;
            out[col] = cablePixel(x, y, tick);
        }
    }
}

size_t wireFxStateBytes() {
    return sizeof(g_center) + sizeof(g_preparedTick) + sizeof(g_isPrepared);
}

}  // namespace vl
