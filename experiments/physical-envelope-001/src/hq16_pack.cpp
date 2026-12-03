// HQ16 pack: 24 high-fidelity effects aimed at ~16 fps on the classic ESP32 CYD.
// See HQ-EFFECTS-001.md for design notes, budgets and the qualification plan.
#include "hq16_pack.h"

#include "hq_kit.h"

namespace vl {
namespace {
using namespace hq;

inline int absI(int v) { return v < 0 ? -v : v; }
inline int falloff(int d) { return d > 1023 ? 0 : kFalloff[d]; }
inline int minI(int a, int b) { return a < b ? a : b; }
inline int maxI(int a, int b) { return a > b ? a : b; }

#define HQ_ROWS                                                   \
    for (int row = 0; row < h; ++row) {                           \
        const int y = y0 + row;                                   \
        const uint32_t* D = kDither[y & 3];                       \
        uint16_t* out = dst + row * w;
#define HQ_END_ROWS }

// Per-frame column cache (three int16 lanes), keyed by (scene, tick) and filled
// for the full width on a miss so every tile split reads the same values.
struct ColumnCache {
    uint32_t tick = 0xffffffffU;
    unsigned scene = 0xffffffffU;
    int16_t a[kWidth];
    int16_t b[kWidth];
    int16_t c[kWidth];
};
ColumnCache g_cols;

template <typename Fill>
const ColumnCache& columns(unsigned scene, uint32_t tick, Fill fill) {
    if (g_cols.tick != tick || g_cols.scene != scene) {
        for (int x = 0; x < kWidth; ++x) fill(x, &g_cols.a[x], &g_cols.b[x], &g_cols.c[x]);
        g_cols.tick = tick;
        g_cols.scene = scene;
    }
    return g_cols;
}

// Sparse, stable star field (one hash per pixel; ~1 in 600 lit).
inline int starAt(int x, int y) {
    uint32_t hsh = static_cast<uint32_t>(x) * 0x9E3779B1U + static_cast<uint32_t>(y) * 0x85EBCA77U;
    hsh ^= hsh >> 15;
    hsh *= 0x2C1B3C6DU;
    hsh ^= hsh >> 12;
    return (hsh & 1023U) < 2U ? static_cast<int>(80 + ((hsh >> 10) & 127U)) : 0;
}

// Sphere geometry about (cx, cy) using the radius-100 quadrant table scaled to
// `radius`. Returns false outside the disc.
struct SphereHit {
    int dx, dy;      // pixel offset from centre
    int nz;          // normal z, 1..255
    int lon;         // signed longitude, -255..255 (0 facing the viewer)
    int lat;         // signed latitude, -255..255
};

// `scale` = (kSphereRadius << 16) / radius, computed once per frame.
inline bool sphereAt(int x, int y, int cx, int cy, int radius, int scale, SphereHit* hit) {
    const int dx = x - cx, dy = y - cy;
    const int ax = absI(2 * dx + 1) >> 1, ay = absI(2 * dy + 1) >> 1;
    if (ax >= radius || ay >= radius) return false;
    const int qx = (ax * scale) >> 16, qy = (ay * scale) >> 16;
    const SphereCell& c = kSphere[qy][qx];
    if (!c.nz) return false;
    hit->dx = dx;
    hit->dy = dy;
    hit->nz = c.nz;
    hit->lon = dx < 0 ? -c.lon : c.lon;
    hit->lat = dy < 0 ? -kSphereLatitude[qy] : kSphereLatitude[qy];
    return true;
}

// Lambert term (0..256) for a unit light (lx, ly, lz) in Q8 on a sphere hit;
// `invRadius` = 65536 / radius.
inline int lambert(const SphereHit& s, int invRadius, int lx, int ly, int lz) {
    const int d = (((lx * s.dx + ly * s.dy) * invRadius) >> 8) + lz * s.nz;   // Q16
    return clampInt(d >> 8, 0, 256);
}

// 0 planet-earth: rotating lit planet with continents, ice caps and atmosphere.
void planetEarth(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kEarth];
    constexpr int kR = 96;
    constexpr int kScale = (kSphereRadius << 16) / kR, kInv = 65536 / kR;
    const int rot = static_cast<int>(t) * 3;
    HQ_ROWS
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            SphereHit s;
            if (sphereAt(x, y, 160, 120, kR, kScale, &s)) {
                const int u = ((s.lon + rot) & 1023) * 16;
                const int v = (s.lat + 256) * 6;
                int height = (noiseQ8(u, v) * 3 + kNoise64[((v >> 6) & 63) * 64 + ((u >> 6) & 63)]) >> 2;
                if (absI(s.lat) > 215) height = 250;                   // ice caps
                const int light = lambert(s, kInv, -120, -90, 190);
                const int shade = 24 + (light * 232 >> 8);
                const int rim = (255 - s.nz) >> 2;
                const uint32_t c = P[clampInt(height, 0, 255)];
                out[col] = rgb((red(c) * shade >> 8) + (rim >> 2), (green(c) * shade >> 8) + (rim >> 1),
                               (blue(c) * shade >> 8) + rim, D, x);
            } else {
                const int dx = x - 160, dy = y - 120;
                const int d2 = dx * dx + dy * dy;
                const int halo = d2 < (kR + 14) * (kR + 14) ? ((kR + 14) * (kR + 14) - d2) >> 4 : 0;
                const int star = starAt(x, y);
                out[col] = rgb(star + halo / 6, star + halo / 3, star + halo / 2 + 6, D, x);
            }
        }
    HQ_END_ROWS
}

// 1 gas-giant: banded, turbulent giant with a drifting storm and soft terminator.
void gasGiant(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kCopper];
    constexpr int kR = 104;
    constexpr int kScale = (kSphereRadius << 16) / kR, kInv = 65536 / kR;
    const int rot = static_cast<int>(t) * 2;
    HQ_ROWS
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            SphereHit s;
            if (sphereAt(x, y, 160, 120, kR, kScale, &s)) {
                const int u = ((s.lon + rot) & 1023) * 16;
                const int turb = noiseQ8(u, (s.lat + 256) * 10) - 128;
                int band = 128 + (sinQ12(s.lat * 9 + (turb >> 1)) >> 5);
                const int sdx = ((s.lon + rot - 300) & 1023) - 512, sdy = s.lat - 60;   // storm
                const int sd = (sdx * sdx >> 2) + sdy * sdy;
                if (sd < 1600) band = 200 + ((1600 - sd) >> 5);
                const int light = lambert(s, kInv, -140, -40, 200);
                out[col] = shadeOut(P[clampInt(band, 0, 255)], 16 + (light * 240 >> 8), D, x);
            } else {
                const int star = starAt(x, y);
                out[col] = rgb(star, star, star + 4, D, x);
            }
        }
    HQ_END_ROWS
}

// 2 metaball-lava: five lava blobs with a bright rim on the iso-surface.
void metaballLava(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kMagma];
    int bx[5], by[5];
    for (int i = 0; i < 5; ++i) {
        bx[i] = 160 + (sinQ12(t * (3 + i) + i * 205) * (60 + i * 15) >> 12);
        by[i] = 120 + (cosQ12(t * (2 + i) + i * 133) * (40 + i * 10) >> 12);
    }
    HQ_ROWS
        int ey[5];
        for (int i = 0; i < 5; ++i) ey[i] = (y - by[i]) * (y - by[i]);
        const int bg = 10 + (y >> 4);
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            int f = 0;
            for (int i = 0; i < 5; ++i) f += falloff(((x - bx[i]) * (x - bx[i]) + ey[i]) >> 4);
            int idx;
            if (f < 3600) idx = bg + (f >> 6);
            else if (f < 4200) idx = 230 + ((f - 3600) >> 5);          // rim
            else idx = 150 + clampInt((f - 4200) >> 6, 0, 80);
            out[col] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x);
        }
    HQ_END_ROWS
}

// 3 brick-tunnel: textured brick tunnel with mortar, grain and a lit core.
void brickTunnel(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kCopper];
    HQ_ROWS
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int v = p.depth * 8 + static_cast<int>(t) * 12;
            const int u = p.angle + (((v >> 6) & 1) << 5) + static_cast<int>(t);
            const bool mortar = (v & 63) < 6 || (u & 63) < 4;
            const int grain = kNoise64[((v >> 2) & 63) * 64 + ((u >> 3) & 63)];
            const int base = mortar ? 30 : 120 + ((grain - 128) >> 1);
            const int fog = p.r_q4 > 2040 ? 255 : p.r_q4 >> 3;
            const int light = (fog * 3 + (kFalloff[minI(p.r_q4 >> 3, 1023)] >> 4)) >> 2;
            out[x - x0] = shadeOut(P[clampInt(base, 0, 255)], 24 + light, D, x);
        });
    HQ_END_ROWS
}

// 4 cloud-flight: three-octave fBm clouds drifting past a low sun.
void cloudFlight(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    HQ_ROWS
        const int tt = static_cast<int>(t);
        NoiseWalker n1(y * 24 + tt * 6), n2(y * 56 + tt * 9 + 4000), n3(y * 120 + tt * 15 + 9000);
        const int skyR = 40 + y / 3, skyG = 90 + y / 3, skyB = 200 - y / 6;
        const int sdy = y - 70;
        const int sdy2 = sdy * sdy;
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            // The finest octave only matters near cloud edges; elsewhere it is
            // replaced by its mean (128) so clear sky and solid cloud skip it.
            const int coarse = n1.at(x * 24 + tt * 30) * 4 + n2.at(x * 56 + tt * 45) * 3;
            const int fine = (coarse > 700 && coarse < 1140) ? n3.at(x * 120 + tt * 70) : 128;
            const int f = (coarse + fine) >> 3;
            const int cover = clampInt((f - 110) * 3, 0, 256);
            const int clear = 256 - cover;
            const int sdx = x - 240;
            const int sun = falloff((sdx * sdx + sdy2) >> 5) >> 4;
            const int lit = 200 + (sun >> 2) - (f >> 3);
            const int r = ((skyR + sun) * clear + lit * cover) >> 8;
            const int g = ((skyG + (sun * 3 >> 2)) * clear + lit * cover) >> 8;
            const int b = ((skyB + (sun >> 2)) * clear + (lit + 10) * cover) >> 8;
            out[col] = rgb(r, g, b, D, x);
        }
    HQ_END_ROWS
}

// 5 ink-marble: horizontally domain-warped noise folded into marble veins.
void inkMarble(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kTwilight];
    HQ_ROWS
        const int tt = static_cast<int>(t);
        NoiseWalker warp(y * 40 + tt * 5), body(y * 48 + tt * 4 + 3000);
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int q = warp.at(x * 40 + tt * 3) - 128;
            const int n = body.at(x * 48 + q * 64);
            const int vein = sinQ12(n * 12 + x * 2 + q * 3 + tt * 2);
            out[col] = pal(P, static_cast<unsigned>(clampInt(128 + (vein >> 5) + ((n - 128) >> 1), 0, 255)), D, x);
        }
    HQ_END_ROWS
}

// 6 julia-drift: fixed-point Julia set with a drifting constant (10 iterations).
void juliaDrift(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kNebula];
    const int cx = (cosQ12(t * 2) * 3 >> 2) - 1200;      // Q12, around (-0.29, 0.6)
    const int cy = (sinQ12(t * 3) >> 3) + 2450;
    HQ_ROWS
        const int zy0 = (y - 120) * 45;                                 // ~4096/92
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            int zx = (x - 160) * 45, zy = zy0;
            int i = 0, mag = 0;
            for (; i < 10; ++i) {
                const int xx = (zx * zx) >> 12, yy = (zy * zy) >> 12;
                mag = xx + yy;
                if (mag > 4 * 4096) break;
                const int xy = (zx * zy) >> 11;
                zx = xx - yy + cx;
                zy = xy + cy;
            }
            const int idx = i >= 10 ? 18 : clampInt(i * 24 + 40 - (mag >> 12), 20, 255);
            out[col] = pal(P, static_cast<unsigned>(idx), D, x);
        }
    HQ_END_ROWS
}

// Diagonal-stripe backdrop used by the glass orbs (and their refractions).
inline int stripes(int x, int y, int t) {
    return 100 + (sinQ12((x + y) * 8 + t * 4) >> 5) + ((y * 40) >> 8);
}

// 7 glass-orbs: three refracting glass spheres with fresnel rims and highlights.
void glassOrbs(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kIce];
    constexpr int kR = 46;
    constexpr int kScale = (kSphereRadius << 16) / kR;
    int ox[3], oy[3];
    for (int i = 0; i < 3; ++i) {
        ox[i] = 160 + (sinQ12(t * (3 + i) + i * 341) * 100 >> 12);
        oy[i] = 120 + (cosQ12(t * (2 + i) + i * 211) * 60 >> 12);
    }
    const int tt = static_cast<int>(t);
    HQ_ROWS
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            SphereHit s;
            int i = 0;
            for (; i < 3; ++i) if (sphereAt(x, y, ox[i], oy[i], kR, kScale, &s)) break;
            if (i == 3) {
                out[col] = pal(P, static_cast<unsigned>(clampInt(stripes(x, y, tt) - 40, 0, 255)), D, x);
                continue;
            }
            const int bend = (255 - s.nz) >> 2;                         // refraction offset
            const int bg = stripes(x - (s.dx * bend >> 5), y - (s.dy * bend >> 5), tt);
            const int fres = (255 - s.nz) >> 1;
            const int hx = s.dx + kR / 3, hy = s.dy + kR / 3;
            const int spec = falloff((hx * hx + hy * hy) << 2) >> 4;
            const int idx = clampInt(bg + fres / 2 + spec, 0, 255);
            out[col] = pal(P, static_cast<unsigned>(idx), D, x);
        }
    HQ_END_ROWS
}

// 8 kaleido-texture: twelve-fold kaleidoscope of a drifting two-wave texture.
void kaleidoTexture(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kPrism];
    const int tt = static_cast<int>(t);
    HQ_ROWS
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            int a = (p.angle * 12) % 1024;                 // 12 sectors -> 0..1023 each
            if (a > 511) a = 1023 - a;                      // mirror
            const int r = p.r_q4 >> 2;
            const int n = (sinQ12(a * 3 + r * 5 - tt * 6) + sinQ12(a * 7 - r * 2 + tt * 4) + 8192) >> 6;
            const int ring = sinQ12(r * 6 - tt * 8) >> 6;
            out[x - x0] = pal(P, static_cast<unsigned>(n + ring + tt), D, x);
        });
    HQ_END_ROWS
}

// 9 chromatic-zones: separate drifting zone plates per colour channel.
void chromaticZones(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    int cx[3], cy[3];
    for (int i = 0; i < 3; ++i) {
        cx[i] = 160 + (sinQ12(t * 2 + i * 341) * 60 >> 12);
        cy[i] = 120 + (cosQ12(t * 3 + i * 341) * 40 >> 12);
    }
    HQ_ROWS
        int e[3];
        for (int i = 0; i < 3; ++i) e[i] = (y - cy[i]) * (y - cy[i]);
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int r = sinQ12(static_cast<uint32_t>(((x - cx[0]) * (x - cx[0]) + e[0]) >> 3));
            const int g = sinQ12(static_cast<uint32_t>(((x - cx[1]) * (x - cx[1]) + e[1]) >> 3));
            const int b = sinQ12(static_cast<uint32_t>(((x - cx[2]) * (x - cx[2]) + e[2]) >> 3));
            out[col] = rgb((r + 4096) >> 5, (g + 4096) >> 5, (b + 4096) >> 5, D, x);
        }
    HQ_END_ROWS
}

// 10 warp-starfield: hyperspace streaks radiating from the centre.
void warpStarfield(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const int tt = static_cast<int>(t);
    HQ_ROWS
        int lastSector = -1;
        uint32_t hs = 0;
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int sector = p.angle >> 2;                         // 256 sectors
            if (sector != lastSector) {
                hs = hash32(static_cast<uint32_t>(sector) * 2654435761U);
                lastSector = sector;
            }
            const int speed = 6 + static_cast<int>(hs & 7U);
            const int travel = (p.r_q4 >> 3) - tt * speed - static_cast<int>((hs >> 8) & 255U);
            const int streak = travel & 127;
            const int centre = absI((p.angle & 3) * 2 - 3);           // 1 or 3: sector centre
            int lum = 0;
            if (streak < 24 && centre == 1) lum = (24 - streak) * 10 * minI(p.r_q4 >> 6, 40) / 40;
            const int core = kFalloff[minI(p.r_q4 >> 1, 1023)] >> 5;
            out[x - x0] = rgb(lum + core, lum + core, lum + core + 20 + (core >> 1), D, x);
        });
    HQ_END_ROWS
}

// 11 aurora-hq: layered curtains with ray striations above a mountain ridge.
void auroraHq(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kAurora];
    const ColumnCache& c = columns(11U, t, [t](int x, int16_t* a, int16_t* b, int16_t* m) {
        *a = static_cast<int16_t>(70 + (sinQ12(x * 3 + t * 2) * 26 >> 12) + (sinQ12(x * 8 - t * 3) * 9 >> 12));
        *b = static_cast<int16_t>(((noiseQ8(x * 64 + static_cast<int>(t) * 20, 777) - 100) * 2));   // ray strength
        *m = static_cast<int16_t>(190 - (noiseQ8(x * 24, 3000) >> 2) - (noiseQ8(x * 90, 5000) >> 4));
    });
    HQ_ROWS
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            if (y > c.c[x]) {   // mountains
                out[col] = rgb(4, 8, 14 + ((y - c.c[x]) >> 3), D, x);
                continue;
            }
            const int d = y - c.a[x];
            int curtain = d < 0 ? maxI(0, 255 + d * 3) : maxI(0, 255 - d * 6);
            curtain = curtain * clampInt(160 + c.b[x], 60, 255) >> 8;
            const int d2 = y - c.a[x] - 45;
            const int lower = d2 < 0 ? maxI(0, 200 + d2 * 4) : maxI(0, 200 - d2 * 7);
            const int glow = clampInt(curtain + (lower >> 1), 0, 255);
            const uint32_t col32 = P[(96 + (glow >> 2) + (y >> 3)) & 255];
            const int star = starAt(x, y);
            out[col] = rgb((red(col32) * glow >> 8) + star, (green(col32) * glow >> 8) + star,
                           (blue(col32) * glow >> 8) + star + 10, D, x);
        }
    HQ_END_ROWS
}

// 12 ocean-sunset: low sun, glowing sky and a glittering perspective sea.
void oceanSunset(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kSunset];
    constexpr int kHorizon = 132;
    const int tt = static_cast<int>(t);
    HQ_ROWS
        if (y < kHorizon) {
            const int dy = y - 112;
            for (int col = 0; col < w; ++col) {
                const int x = x0 + col;
                const int dx = x - 160;
                const int d2 = dx * dx + dy * dy;
                int idx = 30 + y;
                if (d2 < 26 * 26) idx = 250;
                else idx += falloff(d2 >> 5) >> 5;
                out[col] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x);
            }
        } else {
            const int dz = y - kHorizon + 1;
            const int z = 2048 / dz;
            const int path = 4 + (dz >> 1);                           // glitter half-width
            for (int col = 0; col < w; ++col) {
                const int x = x0 + col;
                const int wave = sinQ12(((x - 160) * z >> 4) + tt * 6) + sinQ12(z * 9 - tt * 8 + x);
                int idx = 40 + (dz >> 1) + (wave >> 8);
                if (absI(x - 160) < path && wave > 5600) idx = 215 + ((wave - 5600) >> 6);
                out[col] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x);
            }
        }
    HQ_END_ROWS
}

// 13 synthwave-hq: ridge silhouette, striped sun and a reflecting neon floor.
void synthwaveHq(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kSynthwave];
    constexpr int kHorizon = 140;
    const ColumnCache& c = columns(13U, t, [](int x, int16_t* a, int16_t* b, int16_t* m) {
        const int ridge = kHorizon - 10 - (noiseQ8(x * 30, 1200) >> 2) - (noiseQ8(x * 110, 2400) >> 4);
        *a = static_cast<int16_t>(ridge);
        *b = 0;
        *m = 0;
    });
    const int tt = static_cast<int>(t);
    HQ_ROWS
        if (y < kHorizon) {
            const int dy = y - 96;
            const bool stripe = y > 96 && ((y - 96) % 8) < ((y - 96) / 8);
            for (int col = 0; col < w; ++col) {
                const int x = x0 + col;
                const int dx = x - 160;
                const int d2 = dx * dx + dy * dy;
                int idx = 18 + y / 2;
                if (y > c.a[x]) idx = 6 + ((y - c.a[x]) >> 2);               // ridge
                else if (d2 < 56 * 56 && !stripe) idx = 252 - (d2 >> 6) - (y - 40) / 2;
                else if (d2 < 90 * 90) idx += (90 * 90 - d2) >> 7;
                if (idx < 60 && y < c.a[x]) idx += starAt(x, y) >> 2;
                out[col] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x);
            }
        } else {
            const int dz = y - kHorizon + 1;
            const int z = 4096 / dz;
            const int rowLine = (z + tt * 6) & 63;
            const int rowGlow = rowLine < 6 ? 255 - rowLine * 40 : 0;
            const int fade = 255 - clampInt(z >> 4, 0, 230);
            const int mirror = kHorizon - dz * 2;                     // reflected sun row
            for (int col = 0; col < w; ++col) {
                const int x = x0 + col;
                const int wx = ((x - 160) * z) >> 6;
                const int f = wx & 63;
                const int d = f < 32 ? f : 64 - f;
                const int colGlow = d < 4 ? 255 - d * 60 : 0;
                const int glow = maxI(colGlow, rowGlow);
                const int dx = x - 160, dy = mirror - 96;
                const int refl = (mirror > 40 && dx * dx + dy * dy < 56 * 56) ? 70 - dz / 2 : 0;
                const int idx = 10 + ((glow * fade) >> 8) * 7 / 8 + maxI(refl, 0);
                out[col] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x);
            }
        }
    HQ_END_ROWS
}

// Filament angle per (filament, radius) for the current frame.
struct FilamentCache {
    uint32_t tick = 0xffffffffU;
    int16_t theta[4][101];
};
FilamentCache g_filaments;

// 14 plasma-ball: glass globe with four wandering lightning filaments.
void plasmaBall(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kUltraviolet];
    const int tt = static_cast<int>(t);
    if (g_filaments.tick != t) {
        for (int k = 0; k < 4; ++k)
            for (int r = 0; r <= 100; ++r) {
                const int wander = (noiseQ8(r * 40 + tt * 30, k * 3000 + tt * 9) - 128) * 2;
                g_filaments.theta[k][r] = static_cast<int16_t>((k * 256 + tt * (3 + k) + wander) & 1023);
            }
        g_filaments.tick = t;
    }
    HQ_ROWS
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int r = p.r_q4 >> 4;                                 // px
            if (r > 100) {
                out[x - x0] = rgb(4, 2, 12, D, x);
                return;
            }
            int lum = kFalloff[minI(p.r_q4 >> 2, 1023)] >> 5;          // core glow
            for (int k = 0; k < 4; ++k) {
                int d = absI(p.angle - g_filaments.theta[k][r]);
                if (d > 512) d = 1024 - d;
                const int width = 6 + (r >> 4);
                if (d < width) lum += (width - d) * 230 / width;
            }
            if (r > 94) lum += (r - 94) * 18;                          // glass rim
            out[x - x0] = pal(P, static_cast<unsigned>(clampInt(16 + lum, 0, 255)), D, x);
        });
    HQ_END_ROWS
}

// 15 fire-noise: rising two-octave turbulence shaped into flames.
void fireNoise(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kFire];
    const int tt = static_cast<int>(t);
    HQ_ROWS
        NoiseWalker a(y * 40 + tt * 60), b(y * 96 + tt * 130 + 5000);
        const int heat = (y - 20) * 255 / 220;                          // hotter low
        const int sway = sinQ12(y * 6 + tt * 4) >> 9;
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int n = ((a.at((x + sway) * 40) * 2 + b.at((x - sway) * 96)) * 85) >> 8;
            const int edge = absI(x - 160) >> 1;
            const int v = (n * heat >> 8) + (heat >> 1) - edge - 40;
            out[col] = pal(P, static_cast<unsigned>(clampInt(v * 2, 0, 255)), D, x);
        }
    HQ_END_ROWS
}

// 16 caustics-rgb: caustic filaments with chromatic dispersion: red samples the
// field two pixels left, blue two pixels right (one field evaluation per pixel).
void causticsRgb(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    HQ_ROWS
        const int rowWave = sinQ12(y * 9 + t * 3);
        auto field = [&](int x) {
            const int a = sinQ12(x * 11 + y * 7 + t * 4);
            const int b = sinQ12(x * 7 - y * 11 - t * 5);
            return clampInt(((12288 - absI(a + rowWave) - absI(b - rowWave) - (absI(a + b) >> 1) - 4000) * 3) >> 6, 0, 255);
        };
        int win[5] = {field(x0 - 2), field(x0 - 1), field(x0), field(x0 + 1), 0};
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            win[4] = field(x + 2);
            out[col] = rgb(win[0] * 3 / 4, (win[2] * 7 >> 3) + 10, win[4] + 30, D, x);
            win[0] = win[1]; win[1] = win[2]; win[2] = win[3]; win[3] = win[4];
        }
    HQ_END_ROWS
}

// 17 interference-rgb: a shared grating plus one per colour channel.
void interferenceRgb(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    HQ_ROWS
        uint32_t shared = static_cast<uint32_t>(x0 * 5 + y * -13 + t * 3);
        uint32_t pr = static_cast<uint32_t>(x0 * 13 + y * 4 + t * 7);
        uint32_t pg = static_cast<uint32_t>(x0 * -7 + y * 11 - t * 5);
        uint32_t pb = static_cast<uint32_t>(x0 * 15 + y * 7 - t * 4);
        for (int col = 0; col < w; ++col) {
            const int s0 = sinQ12(shared);
            const int r = (s0 + sinQ12(pr) + 8192) >> 6;
            const int g = (s0 + sinQ12(pg) + 8192) >> 6;
            const int b = (s0 + sinQ12(pb) + 8192) >> 6;
            out[col] = rgb(r, g, b, D, x0 + col);
            shared += 5; pr += 13; pg -= 7; pb += 15;
        }
    HQ_END_ROWS
}

// 18 twist-tunnel: wavy, twisting tunnel with lit ribs and depth fog.
void twistTunnel(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kDeepsea];
    const int tt = static_cast<int>(t);
    HQ_ROWS
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int depth = p.depth + (sinQ12(p.angle * 4 + tt * 6) >> 9);   // wavy wall
            const int twist = p.angle + depth * 3 + tt * 4;
            const int rib = sinQ12(depth * 16 + tt * 12);
            const int stripe = sinQ12(twist * 6);
            const int fog = p.r_q4 > 2040 ? 255 : p.r_q4 >> 3;
            const int lit = 120 + (rib >> 5) + (stripe >> 6);
            out[x - x0] = pal(P, static_cast<unsigned>(clampInt(lit * fog >> 8, 0, 255)), D, x);
        });
    HQ_END_ROWS
}

// 19 voronoi-glass: jittered Voronoi cells with tinted panes and bright leads.
void voronoiGlass(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kPrism];
    constexpr int kShift = 5;                                             // 32 px cells
    const int tt = static_cast<int>(t);
    HQ_ROWS
        const int cy = y >> kShift;
        int lastCx = -1000;
        int px[9], py[9], hue[9], ey[9];
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int cx = x >> kShift;
            if (cx != lastCx) {
                for (int j = 0; j < 3; ++j)
                    for (int i = 0; i < 3; ++i) {
                        const int gx = cx + i - 1, gy = cy + j - 1;
                        const uint32_t hs = hash32(static_cast<uint32_t>(gx) * 73856093U ^ static_cast<uint32_t>(gy) * 19349663U);
                        const int k = j * 3 + i;
                        px[k] = gx * (1 << kShift) + 16 + (sinQ12((hs & 1023U) + tt * 3) * 12 >> 12);
                        py[k] = gy * (1 << kShift) + 16 + (cosQ12(((hs >> 10) & 1023U) + tt * 2) * 12 >> 12);
                        hue[k] = static_cast<int>((hs >> 20) & 255U);
                        ey[k] = (y - py[k]) * (y - py[k]);
                    }
                lastCx = cx;
            }
            int f1 = 1 << 30, f2 = 1 << 30, best = 0;
            static const uint8_t kOrder[9] = {4, 3, 5, 1, 7, 0, 2, 6, 8};   // centre cell first
            for (int o = 0; o < 9; ++o) {
                const int k = kOrder[o];
                if (ey[k] >= f2) continue;                               // cannot rank
                const int dx = x - px[k];
                const int d = dx * dx + ey[k];
                if (d < f1) { f2 = f1; f1 = d; best = k; }
                else if (d < f2) f2 = d;
            }
            const int edge = f2 - f1;                                    // ~ 2 * gap * dist
            const uint32_t c = P[(hue[best] + tt) & 255];
            const int shade = 150 + clampInt(90 - (f1 >> 4), 0, 90);
            if (edge < 40) {
                const int lead = 30 + (edge * 3);
                out[col] = rgb(lead, lead, lead + 8, D, x);
            } else {
                out[col] = shadeOut(c, shade, D, x);
            }
        }
    HQ_END_ROWS
}

// 20 ripple-rain: raindrop rings spreading and fading on a dusk pond.
void rippleRain(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kOcean];
    constexpr int kDrops = 6;
    constexpr int kLife = 64;
    int dx0[kDrops], dy0[kDrops], rad[kDrops], amp[kDrops], inv[kDrops];
    for (int i = 0; i < kDrops; ++i) {
        const uint32_t cycle = (t + static_cast<uint32_t>(i) * 11U) / kLife;
        const uint32_t hs = hash32(cycle * 977U + static_cast<uint32_t>(i) * 131U);
        const int age = static_cast<int>((t + static_cast<uint32_t>(i) * 11U) % kLife);
        dx0[i] = 20 + static_cast<int>(hs % 280U);
        dy0[i] = 20 + static_cast<int>((hs >> 10) % 200U);
        rad[i] = 2 + age * 2;
        amp[i] = (kLife - age) * 4;
        inv[i] = 65536 / (rad[i] + 1);
    }
    HQ_ROWS
        const int base = 70 + (y >> 2);
        int active[kDrops], ey2[kDrops], count = 0;
        for (int i = 0; i < kDrops; ++i) {
            const int ey = y - dy0[i];
            if (ey > -rad[i] - 10 && ey < rad[i] + 10) { active[count] = i; ey2[count++] = ey * ey; }
        }
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            int wave = 0;
            for (int j = 0; j < count; ++j) {
                const int i = active[j];
                const int ex = x - dx0[i];
                const int d2 = ex * ex + ey2[j];
                const int r2 = rad[i] * rad[i];
                const int band = ((d2 - r2) * inv[i]) >> 16;             // ~ 2*(d - r)
                if (band > -16 && band < 16) wave += (sinQ12(band * 32) * amp[i]) >> 12;
            }
            out[col] = pal(P, static_cast<unsigned>(clampInt(base + wave, 0, 255)), D, x);
        }
    HQ_END_ROWS
}

// 21 dna-helix: three depth-shaded double helices with rungs.
void dnaHelix(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kEmerald];
    const ColumnCache& c = columns(21U, t, [t](int x, int16_t* a, int16_t* b, int16_t* m) {
        const int ph = static_cast<int>(x * 6 + t * 8);
        *a = static_cast<int16_t>(sinQ12(ph) * 30 >> 12);                // strand offset
        *b = static_cast<int16_t>(cosQ12(ph) >> 4);                       // depth -256..256
        *m = static_cast<int16_t>(((x + static_cast<int>(t) * 2) % 16) < 2 ? 1 : 0);   // rung column
    });
    HQ_ROWS
        const int bg = 8 + (y >> 4);
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            int idx = bg;
            for (int k = 0; k < 3; ++k) {
                const int cy = 50 + k * 70;
                const int off = c.a[x];
                const int d1 = absI(y - (cy + off)), d2 = absI(y - (cy - off));
                const int z = c.b[x];
                if (d1 < 6) idx = maxI(idx, 140 + (z >> 2) - d1 * 12);
                if (d2 < 6) idx = maxI(idx, 140 - (z >> 2) - d2 * 12);
                if (c.c[x] && y > cy - absI(off) && y < cy + absI(off)) idx = maxI(idx, 90);
            }
            out[col] = pal(P, static_cast<unsigned>(clampInt(idx, 0, 255)), D, x);
        }
    HQ_END_ROWS
}

// 22 nebula-hq: two-octave gas lit by a bright core, dark dust lanes, stars.
void nebulaHq(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t* P = kPalette[kNebula];
    const int tt = static_cast<int>(t);
    HQ_ROWS
        NoiseWalker a(y * 30 + tt * 3), b(y * 90 + tt * 5 + 6000);
        const int cdy = y - 110;
        const int cdy2 = cdy * cdy;
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int gas = (a.at(x * 30 + tt * 4) * 5 + b.at(x * 90 - tt * 3) * 3) >> 3;
            const int cdx = x - 170;
            const int core = falloff((cdx * cdx + cdy2) >> 6) >> 4;
            const int dust = clampInt((150 - gas) * 3, 0, 200);          // dark lanes
            const int shade = 256 - dust + (core >> 1);
            const uint32_t g = P[clampInt(gas + (core >> 1) - 40, 0, 255)];
            const int star = dust < 120 ? starAt(x, y) : 0;
            out[col] = rgb(((red(g) * shade) >> 8) + star, ((green(g) * shade) >> 8) + star,
                           ((blue(g) * shade) >> 8) + star, D, x);
        }
    HQ_END_ROWS
}

// 23 hologram-rings: chromatic concentric rings, segmented arcs and scanlines.
void hologramRings(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const int tt = static_cast<int>(t);
    HQ_ROWS
        const int scan = ((y + tt) & 3) == 0 ? 60 : 0;
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int seg = ((p.angle + tt * ((p.r_q4 >> 9) & 1 ? 3 : -3)) & 127) < 96 ? 1 : 0;
            const int r = p.r_q4 >> 1;
            const int cr = sinQ12(r - tt * 10);
            const int cg = sinQ12(r + 10 - tt * 10);
            const int cb = sinQ12(r + 20 - tt * 10);
            const int fade = kFalloff[minI(p.r_q4 >> 2, 1023)] >> 4;
            const int k = seg * (fade + 60);
            out[x - x0] = rgb(((maxI(cr, 0) >> 4) * k >> 8) + (scan >> 2),
                              ((maxI(cg, 0) >> 4) * k >> 8) + (scan >> 1),
                              ((maxI(cb, 0) >> 4) * k >> 8) + scan + 12, D, x);
        });
    HQ_END_ROWS
}

#undef HQ_ROWS
#undef HQ_END_ROWS

const char* const kNames[kHq16PackCount] = {
    "planet-earth", "gas-giant", "metaball-lava", "brick-tunnel",
    "cloud-flight", "ink-marble", "julia-drift", "glass-orbs",
    "kaleido-texture", "chromatic-zones", "warp-starfield", "aurora-hq",
    "ocean-sunset", "synthwave-hq", "plasma-ball", "fire-noise",
    "caustics-rgb", "interference-rgb", "twist-tunnel", "voronoi-glass",
    "ripple-rain", "dna-helix", "nebula-hq", "hologram-rings"};

}  // namespace

const char* hq16PackName(unsigned local_scene) {
    return local_scene < kHq16PackCount ? kNames[local_scene] : "unknown";
}

void renderHq16Pack(uint16_t* dst, int x, int y, int w, int h, uint32_t tick, unsigned s) {
    if (!validTile(dst, x, y, w, h) || s >= kHq16PackCount) return;
    // 20-bit animation time keeps every signed phase product inside int32.
    tick &= 0xFFFFFU;
    switch (s) {
        case 0: planetEarth(dst, x, y, w, h, tick); break;
        case 1: gasGiant(dst, x, y, w, h, tick); break;
        case 2: metaballLava(dst, x, y, w, h, tick); break;
        case 3: brickTunnel(dst, x, y, w, h, tick); break;
        case 4: cloudFlight(dst, x, y, w, h, tick); break;
        case 5: inkMarble(dst, x, y, w, h, tick); break;
        case 6: juliaDrift(dst, x, y, w, h, tick); break;
        case 7: glassOrbs(dst, x, y, w, h, tick); break;
        case 8: kaleidoTexture(dst, x, y, w, h, tick); break;
        case 9: chromaticZones(dst, x, y, w, h, tick); break;
        case 10: warpStarfield(dst, x, y, w, h, tick); break;
        case 11: auroraHq(dst, x, y, w, h, tick); break;
        case 12: oceanSunset(dst, x, y, w, h, tick); break;
        case 13: synthwaveHq(dst, x, y, w, h, tick); break;
        case 14: plasmaBall(dst, x, y, w, h, tick); break;
        case 15: fireNoise(dst, x, y, w, h, tick); break;
        case 16: causticsRgb(dst, x, y, w, h, tick); break;
        case 17: interferenceRgb(dst, x, y, w, h, tick); break;
        case 18: twistTunnel(dst, x, y, w, h, tick); break;
        case 19: voronoiGlass(dst, x, y, w, h, tick); break;
        case 20: rippleRain(dst, x, y, w, h, tick); break;
        case 21: dnaHelix(dst, x, y, w, h, tick); break;
        case 22: nebulaHq(dst, x, y, w, h, tick); break;
        default: hologramRings(dst, x, y, w, h, tick); break;
    }
}

}  // namespace vl
