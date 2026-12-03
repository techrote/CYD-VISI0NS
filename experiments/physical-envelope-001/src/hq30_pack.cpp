// HQ30 pack: 24 high-fidelity effects aimed at ~30 fps on the classic ESP32 CYD.
// See HQ-EFFECTS-001.md for design notes, budgets and the qualification plan.
#include "hq30_pack.h"

#include "hq_kit.h"

namespace vl {
namespace {
using namespace hq;

// Per-frame column cache shared by effects that need a per-x term. Keyed by
// (scene, tick) and filled for the whole width on a miss, so any tile split
// reads identical values.
struct ColumnCache {
    uint32_t tick = 0xffffffffU;
    unsigned scene = 0xffffffffU;
    int16_t a[kWidth];
    int16_t b[kWidth];
};
ColumnCache g_cols;

template <typename Fill>
const ColumnCache& columns(unsigned scene, uint32_t tick, Fill fill) {
    if (g_cols.tick != tick || g_cols.scene != scene) {
        for (int x = 0; x < kWidth; ++x) fill(x, &g_cols.a[x], &g_cols.b[x]);
        g_cols.tick = tick;
        g_cols.scene = scene;
    }
    return g_cols;
}

inline int absI(int v) { return v < 0 ? -v : v; }
inline int falloff(int d) { return d > 1023 ? 0 : kFalloff[d]; }

#define HQ_ROWS                                                   \
    for (int row = 0; row < h; ++row) {                           \
        const int y = y0 + row;                                   \
        const uint32_t* D = kDither[y & 3];                       \
        uint16_t* out = dst + row * w;
#define HQ_END_ROWS }

// 0 silk-plasma: three travelling sine sheets with a row-warped first sheet.
void silkPlasma(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kPrism];
    HQ_ROWS
        const int rowTerm = sinQ12(y * 5 - t * 3);
        const int warp = sinQ12(y * 3 + t * 2) >> 8;  // +-16 px
        uint32_t pa = static_cast<uint32_t>((x0 + warp) * 4 + t * 5);
        uint32_t pb = static_cast<uint32_t>((x0 + y) * 3 + t * 4);
        for (int col = 0; col < w; ++col) {
            const int v = rowTerm + sinQ12(pa) + sinQ12(pb);
            out[col] = pal(P, static_cast<unsigned>((v >> 6) + t * 2), D, x0 + col);
            pa += 4; pb += 3;
        }
    HQ_END_ROWS
}

// 1 polar-tunnel: angle/depth texture with a smooth lattice and distance fog.
void polarTunnel(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kNeon];
    HQ_ROWS
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int u = p.angle * 8 + static_cast<int>(t) * 3;
            const int v = p.depth * 40 + static_cast<int>(t) * 9;
            const int tex = ((sinQ12(u) >> 1) + sinQ12(v) + 6144) / 48;   // 0..256
            const int fog = p.r_q4 > 2040 ? 255 : p.r_q4 >> 3;
            out[x - x0] = pal(P, static_cast<unsigned>((tex * fog) >> 8), D, x);
        });
    HQ_END_ROWS
}

// 2 zone-plate-duo: two drifting Fresnel zone plates (squared-distance phase).
void zonePlateDuo(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kOpal];
    const int ax = 160 + (sinQ12(t * 3) * 90 >> 12), ay = 120 + (cosQ12(t * 2) * 60 >> 12);
    const int bx = 160 + (cosQ12(t * 2 + 300) * 100 >> 12), by = 120 + (sinQ12(t * 3 + 500) * 70 >> 12);
    HQ_ROWS
        const int dya = (y - ay) * (y - ay), dyb = (y - by) * (y - by);
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int da = (x - ax) * (x - ax) + dya;
            const int db = (x - bx) * (x - bx) + dyb;
            const int v = sinQ12(static_cast<uint32_t>(da >> 4)) + sinQ12(static_cast<uint32_t>(db >> 4));
            out[col] = pal(P, static_cast<unsigned>((v >> 6) + 128 + t), D, x);
        }
    HQ_END_ROWS
}

// 3 starburst-sunset: rotating rays over a vertical dusk gradient.
void starburstSunset(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kSunset];
    HQ_ROWS
        const int sky = 40 + (y * 150 / 240);
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            // Twelve rays that curl slightly with radius.
            const int rays = sinQ12(p.angle * 12 + (p.r_q4 >> 5) - t * 4);                // +-4096
            const int glow = kFalloff[p.r_q4 >> 2] >> 4;                                  // 0..255
            const int idx = sky + ((rays + 4096) * glow >> 14) + (glow >> 2);
            out[x - x0] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x);
        });
    HQ_END_ROWS
}

// 4 kaleido-bloom: eight mirrored sectors of rings and petals.
void kaleidoBloom(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kCandy];
    HQ_ROWS
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int a = p.angle + static_cast<int>(t);
            const int m = (a & 128) ? 127 - (a & 127) : (a & 127);
            const int r = p.r_q4 >> 2;
            const int v = sinQ12(m * 9 + r * 3 - t * 6) + sinQ12(r * 5 + m * 2 + t * 4);
            out[x - x0] = pal(P, static_cast<unsigned>((v >> 6) + 128), D, x);
        });
    HQ_END_ROWS
}

// 5 spiral-arms: two-armed galaxy with a hot core and outer fade.
void spiralArms(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kNebula];
    HQ_ROWS
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int arm = sinQ12(p.angle * 2 + (p.r_q4 >> 2) * 3 - t * 5);   // spiral phase
            const int fall = kFalloff[p.r_q4 >> 4] >> 4;                       // 0..255
            const int idx = (fall >> 2) + ((((arm + 4096) >> 5) * fall) >> 8) + (fall >> 3);
            out[x - x0] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x);
        });
    HQ_END_ROWS
}

// 6 synthwave-grid: striped sun over a perspective neon floor.
void synthwaveGrid(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kSynthwave];
    constexpr int kHorizon = 140;
    HQ_ROWS
        if (y < kHorizon) {
            const int dy = y - 92;
            const bool stripe = y > 92 && ((y - 92) % 9) < ((y - 92) / 9);
            const int sky = 20 + y / 2;
            for (int col = 0; col < w; ++col) {
                const int x = x0 + col;
                const int dx = x - 160;
                const int d2 = dx * dx + dy * dy;
                int idx = sky;
                if (d2 < 52 * 52 && !stripe) idx = 255 - (d2 >> 6) - (y - 40) / 2;
                else if (d2 < 80 * 80) idx += (80 * 80 - d2) >> 7;
                out[col] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x);
            }
        } else {
            const int dz = y - kHorizon + 1;                     // 1..100
            const int z = 4096 / dz;                             // depth
            const int rowLine = ((z + static_cast<int>(t) * 6) & 63);
            const int rowGlow = rowLine < 6 ? 255 - rowLine * 40 : 0;
            const int fade = 255 - clampInt(z >> 4, 0, 230);
            for (int col = 0; col < w; ++col) {
                const int x = x0 + col;
                const int wx = ((x - 160) * z) >> 6;
                const int f = wx & 63;
                const int d = f < 32 ? f : 64 - f;
                const int colGlow = d < 4 ? 255 - d * 60 : 0;
                const int glow = colGlow > rowGlow ? colGlow : rowGlow;
                const int idx = 10 + ((glow * fade) >> 8) * 7 / 8;
                out[col] = pal(P, static_cast<unsigned>(idx), D, x);
            }
        }
    HQ_END_ROWS
}

// 7 copper-cascade: five overlapping copper bars with a horizontal sheen.
void copperCascade(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kCopper];
    HQ_ROWS
        int bars = 0;
        for (int b = 0; b < 5; ++b) {
            const int center = 120 + (sinQ12(t * (3 + b) + b * 205) * 100 >> 12);
            const int dd = absI(y - center);
            if (dd < 24) bars += (24 - dd) * (24 - dd) / 3;
        }
        const int base = clampInt(bars, 0, 230);
        uint32_t phase = static_cast<uint32_t>(x0 * 6 + y * 2 + t * 7);
        for (int col = 0; col < w; ++col) {
            const int sheen = sinQ12(phase) >> 9;                  // +-8
            out[col] = pal(P, static_cast<unsigned>(clampInt(base + sheen + 12, 0, 255)), D, x0 + col);
            phase += 6;
        }
    HQ_END_ROWS
}

// Rotation/zoom basis for the rotozoomers (Q8 texture units per pixel).
struct Roto { int cu, su, ou, ov; };
Roto rotoBasis(uint32_t t, int zoomBase) {
    const int c = cosQ12(t * 2), s = sinQ12(t * 2);
    const int zoom = zoomBase + (sinQ12(t * 3) >> 5);   // Q8 scale
    Roto r;
    r.cu = c * zoom >> 12;
    r.su = s * zoom >> 12;
    r.ou = static_cast<int>(t) * 40;
    r.ov = static_cast<int>(t) * 23;
    return r;
}

// 8 roto-checker: rotating, zooming smooth checkerboard (product of sines).
void rotoChecker(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kIce];
    const Roto r = rotoBasis(t, 300);
    HQ_ROWS
        const int dy = y - 120;
        int u = (x0 - 160) * r.cu - dy * r.su + r.ou;
        int v = (x0 - 160) * r.su + dy * r.cu + r.ov;
        for (int col = 0; col < w; ++col) {
            const int prod = (sinQ12(static_cast<uint32_t>(u >> 6)) * sinQ12(static_cast<uint32_t>(v >> 6))) >> 12;
            out[col] = pal(P, static_cast<unsigned>((prod >> 5) + 128), D, x0 + col);
            u += r.cu; v += r.su;
        }
    HQ_END_ROWS
}

// 9 roto-plasma: rotating, zooming three-wave plasma.
void rotoPlasma(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kAurora];
    const Roto r = rotoBasis(t + 77, 420);
    HQ_ROWS
        const int dy = y - 120;
        int u = (x0 - 160) * r.cu - dy * r.su + r.ou;
        int v = (x0 - 160) * r.su + dy * r.cu + r.ov;
        for (int col = 0; col < w; ++col) {
            const int su = sinQ12(static_cast<uint32_t>(u >> 7));
            const int sv = sinQ12(static_cast<uint32_t>(v >> 7));
            const int s2 = sinQ12(static_cast<uint32_t>((u + v) >> 8) + t * 3);
            out[col] = pal(P, static_cast<unsigned>(((su + sv + s2) >> 6) + t), D, x0 + col);
            u += r.cu; v += r.su;
        }
    HQ_END_ROWS
}

// 10 dot-matrix-wave: anti-aliased dots whose radii ride a travelling wave.
void dotMatrixWave(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kMint];
    constexpr int kCell = 10;
    HQ_ROWS
        const int cy = y / kCell;
        const int ly = y - cy * kCell - 5;
        const int ly2 = ly * ly * 256;
        int cx = x0 / kCell;
        int lx = x0 - cx * kCell - 5;
        int radius2 = 0;
        int lastCell = -1;
        for (int col = 0; col < w; ++col) {
            if (cx != lastCell) {
                const int wave = sinQ12(cx * 23 + cy * 31 - t * 9) + sinQ12(cx * 11 - cy * 17 + t * 5);
                const int rq = 40 + ((wave + 8192) * 44 >> 14);   // radius in 1/16 px, 40..84
                radius2 = rq * rq;
                lastCell = cx;
            }
            const int d2 = lx * lx * 256 + ly2;                    // (1/16 px)^2
            const int level = clampInt((radius2 - d2) >> 6, 0, 200);   // soft edge
            const int idx = 20 + level + ((cx + cy) & 1) * 20;
            out[col] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x0 + col);
            if (++lx == kCell - 5) { lx = -5; ++cx; }
        }
    HQ_END_ROWS
}

// 11 parallax-stars: three hashed star layers drifting over a nebula wash.
// Stars are stamped into a row buffer (cost scales with stars, not pixels);
// each star is a pure function of its layer cell, so any tile split matches.
void parallaxStars(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kNebula];
    int16_t level[kWidth];
    HQ_ROWS
        const int wash = 18 + ((sinQ12(y * 3 + t) + 4096) >> 8);
        for (int col = 0; col < w; ++col) level[col] = static_cast<int16_t>(wash + ((x0 + col + y) >> 6));
        for (int l = 0; l < 3; ++l) {
            const int shift = 4 + l;
            const int offset = static_cast<int>(t) * (l + 1);
            const uint32_t mask = (1U << shift) - 1U;
            const int rowCell = y >> shift;
            // Cells whose star (+-2 px) can reach this tile, in both row cells
            // a star may come from when it sits near a cell edge.
            for (int rc = rowCell - 1; rc <= rowCell + 1; ++rc) {
                if (rc < 0) continue;
                const int first = (x0 + offset - 2) >> shift, last = (x0 + w - 1 + offset + 2) >> shift;
                for (int cell = first; cell <= last; ++cell) {
                    const uint32_t hsh = hash32(static_cast<uint32_t>(cell) * 7919U +
                                                static_cast<uint32_t>(rc) * 104729U +
                                                static_cast<uint32_t>(l) * 13U);
                    if (!((hsh >> 20) & 1U)) continue;
                    const int sy = rc * (1 << shift) + static_cast<int>((hsh >> 8) & mask);
                    const int dy = y - sy;
                    if (dy < -2 || dy > 2) continue;
                    const int bright = 90 + l * 50;
                    const int sx = cell * (1 << shift) + static_cast<int>(hsh & mask) - offset;
                    for (int dx = -2; dx <= 2; ++dx) {
                        const int x = sx + dx;
                        if (x < x0 || x >= x0 + w) continue;
                        const int d2 = dx * dx + dy * dy;
                        if (d2 <= 4) level[x - x0] = static_cast<int16_t>(level[x - x0] + (bright >> (d2 >> 1)));
                    }
                }
            }
        }
        for (int col = 0; col < w; ++col)
            out[col] = pal(P, static_cast<unsigned>(clampInt(level[col], 0, 255)), D, x0 + col);
    HQ_END_ROWS
}

// 12 caustic-light: folded sine sums give thin bright caustic filaments.
void causticLight(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kDeepsea];
    HQ_ROWS
        uint32_t pa = static_cast<uint32_t>(x0 * 11 + y * 7 + t * 4);
        uint32_t pb = static_cast<uint32_t>(x0 * 7 - y * 11 - t * 5);
        const int rowWave = sinQ12(y * 9 + t * 3);
        for (int col = 0; col < w; ++col) {
            const int a = sinQ12(pa), b = sinQ12(pb);
            const int f = 12288 - absI(a + rowWave) - absI(b - rowWave) - (absI(a + b) >> 1);
            out[col] = pal(P, static_cast<unsigned>(clampInt(((f - 4000) * 3) >> 6, 0, 255)), D, x0 + col);
            pa += 11; pb += 7;
        }
    HQ_END_ROWS
}

// 13 aurora-ribbons: per-column curtain heights with soft vertical bands.
void auroraRibbons(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kAurora];
    const ColumnCache& c = columns(13U, t, [t](int x, int16_t* a, int16_t* b) {
        *a = static_cast<int16_t>(90 + (sinQ12(x * 3 + t * 2) * 30 >> 12) + (sinQ12(x * 7 - t * 3) * 12 >> 12));
        *b = static_cast<int16_t>(150 + (sinQ12(x * 2 - t * 2 + 400) * 26 >> 12) + (sinQ12(x * 9 + t) * 8 >> 12));
    });
    HQ_ROWS
        const bool starRow = (hash32(static_cast<uint32_t>(y * 977)) & 7U) == 0U;
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int da = y - c.a[x], db = y - c.b[x];
            const int ia = da < 0 ? (da > -60 ? (60 + da) * 4 : 0) : (da < 14 ? (14 - da) * 17 : 0);
            const int ib = db < 0 ? (db > -40 ? (40 + db) * 4 : 0) : (db < 10 ? (10 - db) * 16 : 0);
            int idx = 8 + (ia >> 1) + (ib >> 1);
            if (starRow && ((x * 13 + y * 7) & 255) == 3) idx += 120;
            out[col] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x);
        }
    HQ_END_ROWS
}

// 14 metaball-trio: three orbiting metaballs with a glowing iso-band.
void metaballTrio(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kMagma];
    int bx[3], by[3];
    for (int i = 0; i < 3; ++i) {
        bx[i] = 160 + (sinQ12(t * (4 + i) + i * 341) * 100 >> 12);
        by[i] = 120 + (cosQ12(t * (3 + i) + i * 211) * 70 >> 12);
    }
    HQ_ROWS
        const int dy0 = (y - by[0]) * (y - by[0]), dy1 = (y - by[1]) * (y - by[1]), dy2 = (y - by[2]) * (y - by[2]);
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int f = falloff(((x - bx[0]) * (x - bx[0]) + dy0) >> 5) +
                          falloff(((x - bx[1]) * (x - bx[1]) + dy1) >> 5) +
                          falloff(((x - bx[2]) * (x - bx[2]) + dy2) >> 5);
            out[col] = pal(P, static_cast<unsigned>(clampInt(f >> 5, 0, 255)), D, x);
        }
    HQ_END_ROWS
}

// 15 tri-grating: three rotated gratings interfere into a silk moire.
void triGrating(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kOpal];
    HQ_ROWS
        uint32_t pa = static_cast<uint32_t>(x0 * 6 + y * 2 + t * 7);
        uint32_t pb = static_cast<uint32_t>(x0 * -3 + y * 5 - t * 5);
        uint32_t pc = static_cast<uint32_t>(x0 * 2 + y * -6 + t * 3);
        for (int col = 0; col < w; ++col) {
            const int v = sinQ12(pa) + sinQ12(pb) + sinQ12(pc);
            out[col] = pal(P, static_cast<unsigned>((v >> 6) + 128 + (t >> 1)), D, x0 + col);
            pa += 6; pb -= 3; pc += 2;
        }
    HQ_END_ROWS
}

// 16 ripple-pool: radial ripples with distance fade over deep water.
void ripplePool(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kDeepsea];
    HQ_ROWS
        const int depth = 70 + (y >> 3);
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int ring = sinQ12((p.r_q4 >> 1) - t * 14);
            const int fade = kFalloff[p.r_q4 >> 2] >> 4;
            const int idx = depth + ((ring * (fade + 60)) >> 13) + (sinQ12(x * 3 + t * 2) >> 9);
            out[x - x0] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x);
        });
    HQ_END_ROWS
}

// 17 vortex-swirl: twisted spiral tunnel with depth fog.
void vortexSwirl(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kUltraviolet];
    HQ_ROWS
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int v = sinQ12(p.angle * 3 + p.depth * 6 - t * 10) + sinQ12(p.depth * 4 + t * 3);
            const int fog = p.r_q4 > 2040 ? 255 : p.r_q4 >> 3;
            const int idx = (((v + 8192) >> 6) * fog) >> 8;
            out[x - x0] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x);
        });
    HQ_END_ROWS
}

// 18 warp-flow: domain-warped plasma (row and cached column displacement).
void warpFlow(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kSherbet];
    const ColumnCache& c = columns(18U, t, [t](int x, int16_t* a, int16_t* b) {
        *a = static_cast<int16_t>(sinQ12(x * 4 + t * 3) >> 7);   // +-32 px warp of y
        *b = static_cast<int16_t>(sinQ12(x * 6 - t * 2) >> 6);
    });
    HQ_ROWS
        const int wx = sinQ12(y * 5 + t * 3) >> 7;               // +-32 px warp of x
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int xw = x + wx, yw = y + c.a[x];
            const int v = sinQ12(xw * 6 + t) + sinQ12(yw * 7 - t * 2) + sinQ12((xw + yw) * 3) + c.b[x];
            out[col] = pal(P, static_cast<unsigned>((v >> 6) + t), D, x);
        }
    HQ_END_ROWS
}

// 19 lissajous-glow: three glowing points tracing Lissajous figures.
void lissajousGlow(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kNeon];
    int px[3], py[3];
    for (int i = 0; i < 3; ++i) {
        px[i] = 160 + (sinQ12(t * (5 + 2 * i) + i * 170) * 130 >> 12);
        py[i] = 120 + (sinQ12(t * (4 + i) + i * 90 + 256) * 95 >> 12);
    }
    HQ_ROWS
        const int e0 = (y - py[0]) * (y - py[0]), e1 = (y - py[1]) * (y - py[1]), e2 = (y - py[2]) * (y - py[2]);
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int f = falloff(((x - px[0]) * (x - px[0]) + e0) >> 4) +
                          falloff(((x - px[1]) * (x - px[1]) + e1) >> 4) +
                          falloff(((x - px[2]) * (x - px[2]) + e2) >> 4);
            out[col] = pal(P, static_cast<unsigned>(clampInt(6 + (f >> 5), 0, 255)), D, x);
        }
    HQ_END_ROWS
}

// 20 beat-rings: difference of two zone plates gives slow-beating rings.
void beatRings(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kMint];
    const int ax = 120 + (sinQ12(t * 2) * 40 >> 12), bx = 200 - (sinQ12(t * 2) * 40 >> 12);
    const int ay = 120 + (cosQ12(t * 3) * 30 >> 12), by = 120 - (cosQ12(t * 3) * 30 >> 12);
    HQ_ROWS
        const int ea = (y - ay) * (y - ay), eb = (y - by) * (y - by);
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int da = ((x - ax) * (x - ax) + ea) >> 3;
            const int db = ((x - bx) * (x - bx) + eb) >> 3;
            const int v = sinQ12(static_cast<uint32_t>(da) - t * 5) - sinQ12(static_cast<uint32_t>(db) + t * 3);
            out[col] = pal(P, static_cast<unsigned>((v >> 6) + 128), D, x);
        }
    HQ_END_ROWS
}

// 21 noise-cosmos: drifting bilinear noise nebula with a slow sine shimmer.
void noiseCosmos(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kTwilight];
    HQ_ROWS
        const int v = y * 20 + static_cast<int>(t) * 9;
        int u = x0 * 20 + static_cast<int>(t) * 14;
        const int iv = (v >> 8) & 63, iv1 = (iv + 1) & 63, fv = v & 255;
        int cell = -1, top0 = 0, topD = 0, bot0 = 0, botD = 0;
        for (int col = 0; col < w; ++col) {
            const int iu = (u >> 8) & 63;
            if (iu != cell) {   // corners change once per noise cell
                const int iu1 = (iu + 1) & 63;
                top0 = kNoise64[iv * 64 + iu]; topD = kNoise64[iv * 64 + iu1] - top0;
                bot0 = kNoise64[iv1 * 64 + iu]; botD = kNoise64[iv1 * 64 + iu1] - bot0;
                cell = iu;
            }
            const int fu = u & 255;
            const int top = top0 * 256 + topD * fu;
            const int bottom = bot0 * 256 + botD * fu;
            const int n = (top * 256 + (bottom - top) * fv) >> 16;   // == noiseQ8(u, v)
            const int idx = n + (sinQ12(u >> 4) >> 8) - 30;
            out[col] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x0 + col);
            u += 20;
        }
    HQ_END_ROWS
}

// 22 chevron-flow: mirrored chevrons with a second crossing current.
void chevronFlow(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kCopper];
    HQ_ROWS
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int ax = x < 160 ? 160 - x : x - 159;
            const int v = sinQ12(ax * 6 + y * 8 - t * 9) + sinQ12(ax * 2 - y * 3 + t * 4);
            out[col] = pal(P, static_cast<unsigned>((v >> 6) + 128), D, x);
        }
    HQ_END_ROWS
}

// 23 orbit-glints: concentric orbits with glints moving at radius-dependent speed.
void orbitGlints(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kGold];
    HQ_ROWS
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int r = p.r_q4 >> 2;                                   // 1/4 px
            const int band = sinQ12(r * 4);                              // orbits
            const int glint = sinQ12(p.angle * 3 - t * (12 - (r >> 7)) + r * 2);
            const int bright = band > 2048 ? ((band - 2048) >> 4) : 0;   // 0..128
            const int idx = 20 + bright + ((bright * (glint + 4096)) >> 14);
            out[x - x0] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x);
        });
    HQ_END_ROWS
}

#undef HQ_ROWS
#undef HQ_END_ROWS

const char* const kNames[kHq30PackCount] = {
    "silk-plasma", "polar-tunnel", "zone-plate-duo", "starburst-sunset",
    "kaleido-bloom", "spiral-arms", "synthwave-grid", "copper-cascade",
    "roto-checker", "roto-plasma", "dot-matrix-wave", "parallax-stars",
    "caustic-light", "aurora-ribbons", "metaball-trio", "tri-grating",
    "ripple-pool", "vortex-swirl", "warp-flow", "lissajous-glow",
    "beat-rings", "noise-cosmos", "chevron-flow", "orbit-glints"};

}  // namespace

const char* hq30PackName(unsigned local_scene) {
    return local_scene < kHq30PackCount ? kNames[local_scene] : "unknown";
}

void renderHq30Pack(uint16_t* dst, int x, int y, int w, int h, uint32_t tick, unsigned s) {
    if (!validTile(dst, x, y, w, h) || s >= kHq30PackCount) return;
    // Animation time is 20 bits (about 9.7 h at 30 fps) so every signed phase
    // product stays far inside int32; the pattern restarts after the wrap.
    tick &= 0xFFFFFU;
    switch (s) {
        case 0: silkPlasma(dst, x, y, w, h, tick); break;
        case 1: polarTunnel(dst, x, y, w, h, tick); break;
        case 2: zonePlateDuo(dst, x, y, w, h, tick); break;
        case 3: starburstSunset(dst, x, y, w, h, tick); break;
        case 4: kaleidoBloom(dst, x, y, w, h, tick); break;
        case 5: spiralArms(dst, x, y, w, h, tick); break;
        case 6: synthwaveGrid(dst, x, y, w, h, tick); break;
        case 7: copperCascade(dst, x, y, w, h, tick); break;
        case 8: rotoChecker(dst, x, y, w, h, tick); break;
        case 9: rotoPlasma(dst, x, y, w, h, tick); break;
        case 10: dotMatrixWave(dst, x, y, w, h, tick); break;
        case 11: parallaxStars(dst, x, y, w, h, tick); break;
        case 12: causticLight(dst, x, y, w, h, tick); break;
        case 13: auroraRibbons(dst, x, y, w, h, tick); break;
        case 14: metaballTrio(dst, x, y, w, h, tick); break;
        case 15: triGrating(dst, x, y, w, h, tick); break;
        case 16: ripplePool(dst, x, y, w, h, tick); break;
        case 17: vortexSwirl(dst, x, y, w, h, tick); break;
        case 18: warpFlow(dst, x, y, w, h, tick); break;
        case 19: lissajousGlow(dst, x, y, w, h, tick); break;
        case 20: beatRings(dst, x, y, w, h, tick); break;
        case 21: noiseCosmos(dst, x, y, w, h, tick); break;
        case 22: chevronFlow(dst, x, y, w, h, tick); break;
        default: orbitGlints(dst, x, y, w, h, tick); break;
    }
}

}  // namespace vl
