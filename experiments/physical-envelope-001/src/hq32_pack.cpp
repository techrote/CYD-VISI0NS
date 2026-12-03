// HQ32 pack: 24 high-fidelity effects aimed at ~32 fps on the classic ESP32 CYD
// with the zero-copy transport. See HQ-EFFECTS-002.md for budgets and the plan.
#include "hq32_pack.h"

#include "hq_kit.h"

namespace vl {
namespace {
using namespace hq;

inline int absI(int v) { return v < 0 ? -v : v; }
inline int minI(int a, int b) { return a < b ? a : b; }
inline int maxI(int a, int b) { return a > b ? a : b; }
inline int falloff(int d) { return d > 1023 ? 0 : kFalloff[d]; }

#define HQ_ROWS                                                   \
    for (int row = 0; row < h; ++row) {                           \
        const int y = y0 + row;                                   \
        const uint32_t* D = kDither[y & 3];                       \
        uint16_t* out = dst + row * w;
#define HQ_END_ROWS }

// Per-frame column cache with six int16 lanes, keyed by (scene, tick) and filled
// for the full width on a miss so every tile split reads the same values.
struct ColumnCache {
    uint32_t tick = 0xffffffffU;
    unsigned scene = 0xffffffffU;
    int16_t lane[6][kWidth];
};
ColumnCache g_cols;

template <typename Fill>
const ColumnCache& columns(unsigned scene, uint32_t tick, Fill fill) {
    if (g_cols.tick != tick || g_cols.scene != scene) {
        for (int x = 0; x < kWidth; ++x) {
            int v[6] = {0, 0, 0, 0, 0, 0};
            fill(x, v);
            for (int i = 0; i < 6; ++i) g_cols.lane[i][x] = static_cast<int16_t>(v[i]);
        }
        g_cols.tick = tick;
        g_cols.scene = scene;
    }
    return g_cols;
}

// Average of two spaced colours. After >> 1 the fields sit at R 20..27,
// G 9..16, B 0..6; the mask drops bits shifted out of the field below.
inline uint32_t mix50(uint32_t a, uint32_t b) {
    return ((a >> 1) & 0x0FF1FE7FU) + ((b >> 1) & 0x0FF1FE7FU);
}

// 0 sunflower-spiral: counter-rotating 13/21 phyllotaxis spirals.
void sunflowerSpiral(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kGold];
    HQ_ROWS
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int r = p.r_q4 >> 2;
            const int v = sinQ12(p.angle * 13 + r * 3 - t * 4) + sinQ12(r * 3 - p.angle * 21 + t * 3);
            const int fade = kFalloff[p.r_q4 >> 4] >> 5;                     // 0..127
            out[x - x0] = pal(P, static_cast<unsigned>(clampInt(((v + 8192) >> 7) + fade, 0, 255)), D, x);
        });
    HQ_END_ROWS
}

// 1 twin-plane: smooth checker floor and ceiling receding to a glowing horizon.
void twinPlane(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kIce];
    HQ_ROWS
        const int dy = absI(2 * y - 239);                               // 1..239 (half px)
        const int z = 16384 / dy;                                       // depth
        const int rowWave = sinQ12((z >> 1) + t * 12);
        const int fog = minI(255, dy * 2);
        const int horizon = dy < 24 ? (24 - dy) * 8 : 0;
        int u = (x0 - 160) * z + static_cast<int>(t) * 64;
        for (int col = 0; col < w; ++col) {
            const int checker = (sinQ12(static_cast<uint32_t>(u >> 3)) * rowWave) >> 12;
            const int idx = 40 + ((((checker >> 5) + 128) * fog) >> 9) + horizon;
            out[col] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x0 + col);
            u += z;
        }
    HQ_END_ROWS
}

// 2 lens-ripple-grid: a glowing grid seen through an expanding radial ripple.
// The ripple displaces the grid phase along the radial direction's sign.
void lensRippleGrid(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kNeon];
    HQ_ROWS
        const int sy = y < 120 ? -1 : 1;
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int fade = maxI(0, 255 - (p.r_q4 >> 4));
            const int s = (sinQ12((p.r_q4 >> 1) - t * 10) * fade) >> 16;     // +-16 px
            const int gx = (x + (x < 160 ? -s : s) + 8) & 15;
            const int gy = (y + sy * s + 8) & 15;
            const int d = 8 - maxI(absI(gx - 8), absI(gy - 8));
            const int glow = d < 3 ? 200 - d * 60 : 0;
            out[x - x0] = pal(P, static_cast<unsigned>(clampInt(20 + glow + s * 2, 0, 255)), D, x);
        });
    HQ_END_ROWS
}

// 3 neon-hexagons: three 60-degree triangle-wave gratings form a hex lattice.
void neonHexagons(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kNeon];
    constexpr int kPeriod = 8192;                                       // Q8 * 32 px
    HQ_ROWS
        int d0 = x0 * 256 + static_cast<int>(t) * 90;
        int d1 = x0 * -128 + y * 222 + static_cast<int>(t) * 40;
        int d2 = x0 * -128 - y * 222 - static_cast<int>(t) * 50;
        for (int col = 0; col < w; ++col) {
            const int a = absI((d0 & (kPeriod - 1)) - kPeriod / 2);
            const int b = absI((d1 & (kPeriod - 1)) - kPeriod / 2);
            const int c = absI((d2 & (kPeriod - 1)) - kPeriod / 2);
            const int f = a + b + c;                                     // ~6144..12288
            const int edge = f > 9600 ? (f - 9600) >> 4 : 0;
            const int fill = 30 + ((12288 - f) >> 7);
            out[col] = pal(P, static_cast<unsigned>(clampInt(fill + edge, 0, 255)), D, x0 + col);
            d0 += 256; d1 -= 128; d2 -= 128;
        }
    HQ_END_ROWS
}

// 4 tartan-weave: twill-woven plaid; warp and weft colours from two palettes.
void tartanWeave(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* A = kPalette[kCandy];
    const uint32_t* B = kPalette[kOcean];
    const ColumnCache& c = columns(4U, t, [t](int x, int* v) {
        v[0] = (sinQ12(x * 9 + t) + sinQ12(x * 23) + 8192) >> 6;
    });
    HQ_ROWS
        const int weft = (sinQ12(y * 9 - t) + sinQ12(y * 23 + 300) + 8192) >> 6;
        const uint32_t weftColour = A[weft & 255];
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const uint32_t warp = B[c.lane[0][x] & 255];
            const bool over = ((x + y) >> 1) & 1;                       // 2/2 twill
            const uint32_t top = over ? warp : weftColour;
            const uint32_t blended = mix50(top, mix50(top, over ? weftColour : warp));   // 75/25
            out[col] = packSpaced(blended + D[x & 3]);
        }
    HQ_END_ROWS
}

// 5 bubble-rise: hashed bubbles rising through light shafts, stamped per row.
void bubbleRise(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kDeepsea];
    int16_t level[kWidth];
    HQ_ROWS
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            level[col] = static_cast<int16_t>(40 + (y >> 3) + ((sinQ12(x * 4 - y * 2 + t) + 4096) >> 9));
        }
        for (int cell = 0; cell < 10; ++cell) {
            for (int k = 0; k < 2; ++k) {
                const uint32_t hs = hash32(static_cast<uint32_t>(cell * 2 + k) * 2654435761U);
                const int radius = 4 + static_cast<int>(hs & 7U);
                const int speed = 1 + static_cast<int>((hs >> 3) & 1U);
                const int cx = cell * 32 + 8 + static_cast<int>((hs >> 4) & 15U) +
                               (sinQ12(t * 3 + (hs >> 8)) >> 10);
                const int cy = 264 - static_cast<int>((static_cast<uint32_t>(hs >> 12) + t * static_cast<uint32_t>(speed)) % 288U);
                const int dy = y - cy;
                if (dy < -radius - 1 || dy > radius + 1) continue;
                const int r2 = radius * radius;
                for (int x = maxI(x0, cx - radius - 1); x <= minI(x0 + w - 1, cx + radius + 1); ++x) {
                    const int dx = x - cx;
                    const int d2 = dx * dx + dy * dy;
                    const int band = absI(d2 - r2);
                    int add = band < 2 * radius ? 120 - band * 60 / radius : 0;
                    if (d2 < r2) add += 25;
                    const int hx = dx + radius / 2, hy = dy + radius / 2;
                    if (hx * hx + hy * hy < 3) add += 90;               // highlight
                    level[x - x0] = static_cast<int16_t>(level[x - x0] + add);
                }
            }
        }
        for (int col = 0; col < w; ++col)
            out[col] = pal(P, static_cast<unsigned>(clampInt(level[col], 0, 255)), D, x0 + col);
    HQ_END_ROWS
}

// 6 neon-ring-tunnel: flying neon rings with rotating gaps, fogged to the core.
void neonRingTunnel(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kSynthwave];
    HQ_ROWS
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int ring = (p.depth * 10 + static_cast<int>(t) * 7) & 63;
            const int rot = (static_cast<int>(t) * 4 * (((p.depth * 10 + static_cast<int>(t) * 7) >> 6) & 1 ? 1 : -1));
            const bool gap = ((p.angle + rot) & 255) > 208;
            const int glow = (ring < 10 && !gap) ? 255 - ring * 22 : 0;
            const int fog = p.r_q4 > 1530 ? 255 : 40 + (p.r_q4 >> 3);
            out[x - x0] = pal(P, static_cast<unsigned>(clampInt(8 + ((glow * fog) >> 8), 0, 255)), D, x);
        });
    HQ_END_ROWS
}

// 7 star-pulse: five-pointed star contours pulsing outward.
void starPulse(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kSunset];
    HQ_ROWS
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int r = p.r_q4;
            const int m = cosQ12(p.angle * 5 + t * 2);
            const int d = r + ((r * m) >> 14);                           // r * (1 + cos/4)
            const int v = sinQ12((d >> 1) - t * 12);
            const int fade = maxI(0, 127 - (r >> 5));
            out[x - x0] = pal(P, static_cast<unsigned>(clampInt(60 + (v >> 5) + fade, 0, 255)), D, x);
        });
    HQ_END_ROWS
}

// 8 rainbow-wobble: a full spectrum sheared by two row waves.
void rainbowWobble(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kPrism];
    HQ_ROWS
        const int off = (sinQ12(y * 6 + t * 5) >> 7) + (sinQ12(y * 2 - t * 3) >> 8);
        uint32_t ph = static_cast<uint32_t>(x0 * 3 + y + t * 2);
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int idx = (x + off) + static_cast<int>(t) * 3 + (sinQ12(ph) >> 9);
            out[col] = pal(P, static_cast<unsigned>(idx), D, x);
            ph += 3;
        }
    HQ_END_ROWS
}

// 9 mandala: sixteen-fold mirrored petals and rings.
void mandala(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kOpal];
    HQ_ROWS
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            int m = (p.angle * 16) & 1023;
            if (m > 511) m = 1023 - m;
            const int r = p.r_q4 >> 2;
            const int v = sinQ12(m * 3 + r * 4 - t * 5) + sinQ12(r * 9 + t * 7) + (sinQ12(m * 7 - r * 2) >> 1);
            out[x - x0] = pal(P, static_cast<unsigned>((v >> 6) + 128 + (t >> 1)), D, x);
        });
    HQ_END_ROWS
}

// Sky field shared by lake-reflection's sky and its mirrored, rippled water.
inline int lakeSky(int x, int y, uint32_t t) {
    const int dx = x - 200, dy = y - 60;
    const int sun = falloff((dx * dx + dy * dy) >> 4) >> 5;
    return 30 + y + ((sinQ12(x * 3 + y * 5 + t * 2) + sinQ12(x * 2 - y * 7 - t)) >> 8) + sun;
}

// 10 lake-reflection: dusk sky mirrored in rippling, darkened water.
void lakeReflection(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kTwilight];
    constexpr int kShore = 150;
    HQ_ROWS
        if (y < kShore) {
            for (int col = 0; col < w; ++col)
                out[col] = pal(P, static_cast<unsigned>(clampInt(lakeSky(x0 + col, y, t), 0, 255)), D, x0 + col);
        } else {
            const int depth = y - kShore;
            const int my = kShore - 1 - depth / 1;                       // mirrored row
            const int ripple = sinQ12(depth * 24 - t * 10) >> (9 - minI(depth >> 5, 2));
            for (int col = 0; col < w; ++col) {
                const int x = x0 + col;
                const int xx = x + ripple + (sinQ12(x * 5 + depth * 9 + t * 6) >> 10);
                const int idx = lakeSky(xx, maxI(my, 0), t) - 30 - (depth >> 2);
                out[col] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x);
            }
        }
    HQ_END_ROWS
}

// 11 checker-twister: a column of checks twisting with height.
void checkerTwister(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kCopper];
    HQ_ROWS
        const int a = (sinQ12(y * 2 + t * 3) >> 3) + static_cast<int>(t) * 4;   // twist angle
        const int c = cosQ12(a), s = sinQ12(a);
        const int bands = sinQ12(y * 12 - t * 6);
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int u = ((x - 160) * c) >> 12;                         // projected
            const int depth = ((x - 160) * s) >> 12;
            const int stripe = (sinQ12(u * 20) * bands) >> 12;
            const int shade = 160 - (absI(depth) >> 1);
            out[col] = pal(P, static_cast<unsigned>(clampInt(((stripe >> 5) + 128) * shade >> 8, 0, 255)), D, x);
        }
    HQ_END_ROWS
}

// 12 diamond-rings: two Manhattan-distance zone plates.
void diamondRings(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kSherbet];
    const int ax = 160 + (sinQ12(t * 3) * 80 >> 12), ay = 120 + (cosQ12(t * 2) * 50 >> 12);
    const int bx = 160 - (sinQ12(t * 2 + 200) * 90 >> 12), by = 120 - (cosQ12(t * 3) * 40 >> 12);
    HQ_ROWS
        const int ea = absI(y - ay), eb = absI(y - by);
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int da = absI(x - ax) + ea, db = absI(x - bx) + eb;
            const int v = sinQ12(static_cast<uint32_t>((da * da) >> 4) - t * 4) +
                          sinQ12(static_cast<uint32_t>((db * db) >> 4) + t * 3);
            out[col] = pal(P, static_cast<unsigned>((v >> 6) + 128), D, x);
        }
    HQ_END_ROWS
}

// 13 spark-grid: dim grid with sparks racing along lines.
void sparkGrid(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kNeon];
    HQ_ROWS
        const bool hLine = (y & 31) < 2;
        const int line = y >> 5;
        const int hPos = static_cast<int>((static_cast<uint32_t>(line) * 97U + t * (5U + line % 3U)) % 360U) - 20;
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            int idx = 12;
            if (hLine) {
                const int d = absI(x - hPos);
                idx = 60 + (d < 24 ? (24 - d) * 8 : 0);
            }
            if ((x & 31) < 2) {
                const int vline = x >> 5;
                const int vPos = static_cast<int>((static_cast<uint32_t>(vline) * 61U + t * (4U + vline % 4U)) % 280U) - 20;
                const int d = absI(y - vPos);
                idx = maxI(idx, 60 + (d < 20 ? (20 - d) * 9 : 0));
            }
            out[col] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x);
        }
    HQ_END_ROWS
}

// 14 desert-dunes: three parallax dune ridges under a hazy sun.
void desertDunes(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kGold];
    const ColumnCache& c = columns(14U, t, [t](int x, int* v) {
        v[0] = 120 + (sinQ12(x * 3 + t) * 14 >> 12) + (sinQ12(x * 7 + 300) * 6 >> 12);
        v[1] = 150 + (sinQ12(x * 4 - t * 2 + 500) * 18 >> 12) + (sinQ12(x * 11) * 5 >> 12);
        v[2] = 190 + (sinQ12(x * 5 + t * 3 + 120) * 22 >> 12) + (sinQ12(x * 13 + 40) * 6 >> 12);
    });
    HQ_ROWS
        const int sdy = y - 80;
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            int idx;
            if (y >= c.lane[2][x]) idx = 150 + ((y - c.lane[2][x]) >> 1) + ((x * 3 + y) & 7);
            else if (y >= c.lane[1][x]) idx = 110 + ((y - c.lane[1][x]) >> 1);
            else if (y >= c.lane[0][x]) idx = 70 + ((y - c.lane[0][x]) >> 1);
            else {
                const int sdx = x - 220;
                idx = 120 - (y >> 1) + (falloff((sdx * sdx + sdy * sdy) >> 4) >> 4);
            }
            out[col] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x);
        }
    HQ_END_ROWS
}

// 15 wave-layers: five translucent wave bands with foam crests.
void waveLayers(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kDeepsea];
    const ColumnCache& c = columns(15U, t, [t](int x, int* v) {
        for (int i = 0; i < 5; ++i)
            v[i] = 60 + i * 38 + (sinQ12(x * (3 + i) + t * (4 + i) + i * 170) * (10 + i * 2) >> 12);
    });
    HQ_ROWS
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            int idx = 20 + (y >> 4);
            for (int i = 0; i < 5; ++i) {
                const int d = y - c.lane[i][x];
                if (d >= 0) idx = 50 + i * 30 + minI(d >> 1, 20);
                if (d >= 0 && d < 3) idx = 240 - d * 10;                 // foam crest
            }
            out[col] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x);
        }
    HQ_END_ROWS
}

// 16 polar-checker: counter-spinning smooth checker in angle/depth space.
void polarChecker(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kIce];
    HQ_ROWS
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int v = (sinQ12(p.angle * 16 + t * 4) * sinQ12(p.depth * 20 - t * 9)) >> 12;
            const int fog = p.r_q4 > 2040 ? 255 : p.r_q4 >> 3;
            out[x - x0] = pal(P, static_cast<unsigned>((((v >> 5) + 128) * fog) >> 8), D, x);
        });
    HQ_END_ROWS
}

// 17 smoke-wisps: noise smoke drawn into filaments that curl upward.
void smokeWisps(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kSteel];
    const int tt = static_cast<int>(t);
    HQ_ROWS
        NoiseWalker n(y * 28 + tt * 12);
        const int bend = sinQ12(y * 4 + tt * 3) >> 6;
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int d = n.at(x * 28 + bend * 4);
            const int fil = sinQ12(d * 10 + x * 2 - tt * 6);
            out[col] = pal(P, static_cast<unsigned>(clampInt((d >> 1) + (fil >> 6) + 30, 0, 255)), D, x);
        }
    HQ_END_ROWS
}

// 18 digital-rain: falling procedural glyph columns with bright heads.
void digitalRain(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kEmerald];
    HQ_ROWS
        int lastCol = -1, head = 0, len = 0;
        uint32_t glyph = 0;
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int c = x >> 3;
            if (c != lastCol) {
                const uint32_t hs = hash32(static_cast<uint32_t>(c) * 2654435761U);
                const uint32_t speed = 2U + (hs & 3U);
                head = static_cast<int>(((hs >> 8) + t * speed) % 400U) - 80;
                len = 40 + static_cast<int>((hs >> 4) & 63U);
                glyph = hash32(static_cast<uint32_t>(c) * 977U + static_cast<uint32_t>(y >> 3) * 131U +
                               ((t >> 3) + static_cast<uint32_t>(y >> 3)) % 7U);
                lastCol = c;
            }
            const int dist = head - y;
            int idx = 6;
            if (dist >= 0 && dist < len) {
                const int gx = (x & 7) >> 1, gy = y & 7;
                const bool on = gy < 7 && gx < 3 && ((glyph >> (gy * 3 + gx)) & 1U);
                if (on) idx = dist < 3 ? 250 : 200 - dist * 160 / len;
            }
            out[col] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x);
        }
    HQ_END_ROWS
}

// 19 mirror-tiles: a plasma folded into mirrored 80x80 tiles.
void mirrorTiles(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kAurora];
    HQ_ROWS
        const int ym = (y % 160) < 80 ? y % 80 : 79 - (y % 80);
        const int rowTerm = sinQ12(ym * 7 + t * 4);
        // Incremental mirror fold: xm runs 0..79 then 79..0 every 160 px.
        int xm = (x0 % 160) < 80 ? x0 % 80 : 79 - (x0 % 80);
        int step = (x0 % 160) < 80 ? 1 : -1;
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int v = rowTerm + sinQ12(xm * 9 - t * 5) + sinQ12((xm + ym) * 6 + t * 3) +
                          (sinQ12(((xm * ym) >> 3) + t * 2) >> 1);
            out[col] = pal(P, static_cast<unsigned>((v >> 6) + 128 + t), D, x);
            if ((step > 0 && xm == 79) || (step < 0 && xm == 0)) step = -step;
            else xm += step;
        }
    HQ_END_ROWS
}

// 20 gravity-lens: a lattice of stars bent around a dark lens with an Einstein ring.
void gravityLens(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kNebula];
    HQ_ROWS
        const int dy = y - 120;
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int s = 256 - ((p.depth * p.depth) >> 3);              // r'/r in Q8
            if (s < -60) { out[x - x0] = pal(P, 2U, D, x); return; }     // event horizon
            const int ring = s > -60 && s < 40 ? (40 - absI(s - (-10)) * 2) : 0;
            const int xx = (((x - 160) * s) >> 8) + static_cast<int>(t), yy = ((dy * s) >> 8);
            const int stars = (sinQ12(xx * 40) * sinQ12(yy * 40)) >> 12;
            const int lum = stars > 3000 ? (stars - 3000) >> 3 : 0;
            out[x - x0] = pal(P, static_cast<unsigned>(clampInt(14 + lum + maxI(ring, 0) * 4, 0, 255)), D, x);
        });
    HQ_END_ROWS
}

// 21 radar-sweep: rotating sweep with a fading trail, range rings and blips.
void radarSweep(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kEmerald];
    const int sweep = static_cast<int>(t * 9U) & 1023;
    HQ_ROWS
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int r = p.r_q4 >> 4;
            if (r > 116) { out[x - x0] = pal(P, 4U, D, x); return; }
            const int lag = (sweep - p.angle) & 1023;
            int idx = 14 + (lag < 400 ? (400 - lag) >> 2 : 0);
            if ((r % 29) == 0 || x == 160 || y == 120) idx += 50;
            const uint32_t hs = hash32(static_cast<uint32_t>((p.angle >> 4) * 37 + (r >> 3)));
            if ((hs & 63U) == 0U && ((r & 7) - 3) * ((r & 7) - 3) + (((p.angle & 15) - 7) * ((p.angle & 15) - 7) >> 2) < 4)
                idx += lag < 300 ? 200 - (lag >> 1) : 20;
            out[x - x0] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x);
        });
    HQ_END_ROWS
}

// 22 silk-ribbons: three twisting ribbons with width from their twist.
void silkRibbons(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kTwilight];
    const ColumnCache& c = columns(22U, t, [t](int x, int* v) {
        for (int i = 0; i < 3; ++i) {
            v[i] = 60 + i * 60 + (sinQ12(x * (3 + i) + t * (5 - i) + i * 300) * 34 >> 12);
            v[3 + i] = cosQ12(x * (5 + i) - t * (4 + i) + i * 150) >> 4;      // twist -256..256
        }
    });
    HQ_ROWS
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            int idx = 12 + (y >> 4);
            for (int i = 0; i < 3; ++i) {
                const int twist = c.lane[3 + i][x];
                const int half = 2 + (absI(twist) * 12 >> 8);
                const int d = absI(y - c.lane[i][x]);
                if (d <= half) idx = 40 + i * 60 + (twist > 0 ? 60 : 20) - d * 4;
            }
            out[col] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x);
        }
    HQ_END_ROWS
}

// 23 swirl-stripes: a barber-pole swirl tightening toward the centre.
void swirlStripes(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kSynthwave];
    HQ_ROWS
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int phase = p.angle * 6 + p.depth * 10 - t * 8;
            const int v = sinQ12(phase);
            const int sharp = clampInt((v >> 4) + 128, 0, 255);
            const int fog = p.r_q4 > 2040 ? 255 : 64 + (p.r_q4 >> 4);
            out[x - x0] = pal(P, static_cast<unsigned>((sharp * fog) >> 8), D, x);
        });
    HQ_END_ROWS
}

#undef HQ_ROWS
#undef HQ_END_ROWS

const char* const kNames[kHq32PackCount] = {
    "sunflower-spiral", "twin-plane", "lens-ripple-grid", "neon-hexagons",
    "tartan-weave", "bubble-rise", "neon-ring-tunnel", "star-pulse",
    "rainbow-wobble", "mandala", "lake-reflection", "checker-twister",
    "diamond-rings", "spark-grid", "desert-dunes", "wave-layers",
    "polar-checker", "smoke-wisps", "digital-rain", "mirror-tiles",
    "gravity-lens", "radar-sweep", "silk-ribbons", "swirl-stripes"};

}  // namespace

const char* hq32PackName(unsigned local_scene) {
    return local_scene < kHq32PackCount ? kNames[local_scene] : "unknown";
}

void renderHq32Pack(uint16_t* dst, int x, int y, int w, int h, uint32_t tick, unsigned s) {
    if (!validTile(dst, x, y, w, h) || s >= kHq32PackCount) return;
    // 20-bit animation time keeps every signed phase product inside int32.
    tick &= 0xFFFFFU;
    switch (s) {
        case 0: sunflowerSpiral(dst, x, y, w, h, tick); break;
        case 1: twinPlane(dst, x, y, w, h, tick); break;
        case 2: lensRippleGrid(dst, x, y, w, h, tick); break;
        case 3: neonHexagons(dst, x, y, w, h, tick); break;
        case 4: tartanWeave(dst, x, y, w, h, tick); break;
        case 5: bubbleRise(dst, x, y, w, h, tick); break;
        case 6: neonRingTunnel(dst, x, y, w, h, tick); break;
        case 7: starPulse(dst, x, y, w, h, tick); break;
        case 8: rainbowWobble(dst, x, y, w, h, tick); break;
        case 9: mandala(dst, x, y, w, h, tick); break;
        case 10: lakeReflection(dst, x, y, w, h, tick); break;
        case 11: checkerTwister(dst, x, y, w, h, tick); break;
        case 12: diamondRings(dst, x, y, w, h, tick); break;
        case 13: sparkGrid(dst, x, y, w, h, tick); break;
        case 14: desertDunes(dst, x, y, w, h, tick); break;
        case 15: waveLayers(dst, x, y, w, h, tick); break;
        case 16: polarChecker(dst, x, y, w, h, tick); break;
        case 17: smokeWisps(dst, x, y, w, h, tick); break;
        case 18: digitalRain(dst, x, y, w, h, tick); break;
        case 19: mirrorTiles(dst, x, y, w, h, tick); break;
        case 20: gravityLens(dst, x, y, w, h, tick); break;
        case 21: radarSweep(dst, x, y, w, h, tick); break;
        case 22: silkRibbons(dst, x, y, w, h, tick); break;
        default: swirlStripes(dst, x, y, w, h, tick); break;
    }
}

}  // namespace vl
