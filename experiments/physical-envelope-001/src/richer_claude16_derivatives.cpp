#include "richer_claude16_derivatives.h"

#include "hq16_pack.h"
#include "hq_kit.h"

namespace vl {
namespace {
using namespace hq;

inline int abs16(int v) { return v < 0 ? -v : v; }

// Claude's planet-earth becomes a ringed exoplanet with three independently
// moving bands. The lower half of the projected ring is in front of the globe;
// its far half is hidden by the unchanged source sphere.
void ringedWorld(uint16_t* dst, int x0, int y0, int w, int h, uint32_t tick) {
    tick &= 0xFFFFFU;
    renderHq16Pack(dst, x0, y0, w, h, tick, 0);
    const int moonDx = cosQ12(tick * 3U) * 138 >> 12;
    const int moonX = 160 + moonDx;
    const int moonY = 120 + (sinQ12(tick * 3U) * 45 >> 12) + (moonDx >> 2);

    for (int row = 0; row < h; ++row) {
        const int y = y0 + row;
        const uint32_t* D = kDither[y & 3];
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int dx = x - 160;
            const int dy = y - 120;
            const int tiltV = dy - (dx >> 2);
            const int q = (dx * dx * 256) / (132 * 132) +
                          (tiltV * tiltV * 256) / (43 * 43);
            const int insideWorld = dx * dx + dy * dy < 96 * 96;
            if ((!insideWorld || tiltV > 0) && q >= 218 && q <= 291) {
                const int wave = sinQ12(static_cast<uint32_t>(dx * 3 + tiltV * 9) + tick * 3U);
                int layer = -1;
                if (q < 239) layer = 0;           // broad, dark inner dust
                else if (q < 251) layer = 1;      // copper inner edge
                else if (q < 260) layer = 2;      // luminous cyan core
                else if (q < 274) layer = 3;      // violet outer band
                else layer = 4;                   // sparse, icy outer debris
                const int shimmer = (wave >> 7) + ((dx + static_cast<int>(tick)) & 31);
                const int index = clampInt(52 + layer * 31 + shimmer, 0, 255);
                const unsigned palette = layer == 0 ? kSteel :
                    (layer == 1 ? kCopper : (layer == 2 ? kNeon : (layer == 3 ? kUltraviolet : kOpal)));
                int brightness = layer == 0 ? 154 : (layer == 4 ? 194 : 256);
                if (layer == 2 && wave < -2600) brightness = 176;
                out[col] = shadeOut(kPalette[palette][index], brightness, D, x);
            }

            // A small moving moon crosses the ring plane. A cheap radial
            // approximation keeps it bright and faceted without another
            // per-pixel sphere lookup.
            const int sx = x - moonX, sy = y - moonY;
            const int sd = sx * sx + sy * sy;
            if (sd < 13 * 13) {
                const int limb = (13 * 13 - sd) >> 1;
                const int facets = sinQ12(static_cast<uint32_t>(sx * 12 + sy * 7) + tick * 2U) >> 7;
                out[col] = rgb(92 + limb + facets, 148 + limb + facets,
                               194 + limb + facets, D, x);
            }
        }
    }
}

// Claude's cloud-flight becomes a supercell with a slow rotating eye and three
// branching electrical leaders. The cloud renderer supplies the large-scale
// depth and illumination; these sparse overlays supply motion and a focal
// event without adding any persistent framebuffer or cache.
void supercellStrike(uint16_t* dst, int x0, int y0, int w, int h, uint32_t tick) {
    tick &= 0xFFFFFU;
    renderHq16Pack(dst, x0, y0, w, h, tick, 4);
    const int eyeX = 213 + (sinQ12(tick * 2U) * 23 >> 12);
    const int eyeY = 145 + (cosQ12(tick * 3U) * 12 >> 12);
    const int strikeX = 111 + (sinQ12(tick * 2U + 280U) * 34 >> 12);

    for (int row = 0; row < h; ++row) {
        const int y = y0 + row;
        const uint32_t* D = kDither[y & 3];
        uint16_t* out = dst + row * w;
        const int ey = y - eyeY;
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col;
            const int ex = x - eyeX;
            const int r2 = ex * ex + ey * ey;
            if (r2 < 65 * 65) {
                const int spiral = sinQ12(static_cast<uint32_t>(r2 >> 1) +
                                          static_cast<uint32_t>(ex * 17 - ey * 13) + tick * 4U);
                const int ring = abs16((spiral >> 4) + 104);
                if (ring < 86) {
                    const int depth = clampInt((86 - ring) * 3, 0, 220);
                    const int c = 38 + depth + ((ex + ey + static_cast<int>(tick)) & 15);
                    out[col] = rgb(c >> 1, c + 14, 178 + (depth >> 2), D, x);
                }
            }

            // Jagged vertical trunk, plus two diverging branches. The hash is
            // a deterministic 8-row electrical knot, never runtime RNG.
            const int jitter = static_cast<int>(hash32(static_cast<uint32_t>(y >> 3) * 0x9E3779B1U + tick * 13U) & 15U) - 7;
            const int trunk = strikeX + (y - 35) / 10 +
                              (sinQ12(static_cast<uint32_t>(y * 7) + tick * 5U) >> 9) + jitter;
            int nearest = abs16(x - trunk);
            const int branchA = trunk + (y - 92) / 3 +
                                (sinQ12(static_cast<uint32_t>(y * 5 + tick * 3U)) >> 8);
            const int branchB = trunk - (y - 128) / 4 +
                                (sinQ12(static_cast<uint32_t>(y * 4 + tick * 4U + 200U)) >> 8);
            if (y >= 92 && y < 178) nearest = (nearest < abs16(x - branchA)) ? nearest : abs16(x - branchA);
            if (y >= 128 && y < 210) nearest = (nearest < abs16(x - branchB)) ? nearest : abs16(x - branchB);
            if (y >= 35 && y < 220 && nearest < 24) {
                const int glow = kFalloff[nearest * nearest] >> 4;
                const uint32_t old = (static_cast<uint32_t>((out[col] >> 11) & 31U) * 255U / 31U << 21) |
                                     (static_cast<uint32_t>((out[col] >> 5) & 63U) * 255U / 63U << 10) |
                                     (static_cast<uint32_t>(out[col] & 31U) * 255U / 31U);
                const int core = nearest <= 1 ? 255 : 0;
                out[col] = rgb((red(old) + glow / 2 + core) >> 1,
                               (green(old) + glow + core) >> 1,
                               clampInt(blue(old) + glow + core, 0, 248), D, x);
            }
        }
    }
}

}  // namespace

const char* richerClaude16Name(unsigned local_scene) {
    static const char* const names[kRicherClaude16Count] = {
        "ringed-world", "supercell-strike"};
    return local_scene < kRicherClaude16Count ? names[local_scene] : "unknown";
}

void renderRicherClaude16(uint16_t* dst, int x, int y, int w, int h,
                          uint32_t tick, unsigned local_scene) {
    if (!hq::validTile(dst, x, y, w, h) || local_scene >= kRicherClaude16Count) return;
    if (local_scene == 0) ringedWorld(dst, x, y, w, h, tick);
    else supercellStrike(dst, x, y, w, h, tick);
}

}  // namespace vl
