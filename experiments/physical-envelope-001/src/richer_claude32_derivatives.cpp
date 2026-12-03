#include "richer_claude32_derivatives.h"

#include "hq_kit.h"

namespace vl {
namespace {
using namespace hq;

inline int abs32(int v) { return v < 0 ? -v : v; }
inline int min32(int a, int b) { return a < b ? a : b; }

// 0: Lensing Crown. A gravity-lens derivative with a deep capture shadow,
//    a phase-distorted photon ring, a second orbit, and narrow polar jets.
void lensingCrown(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t time = t & 0xffffU;
    const uint32_t* nebula = kPalette[kNebula];
    const uint32_t* prism = kPalette[kPrism];
    const uint32_t* ice = kPalette[kIce];
    for (int row = 0; row < h; ++row) {
        const int y = y0 + row;
        const uint32_t* dither = kDither[y & 3];
        uint16_t* out = dst + row * w;
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int r = p.r_q4 >> 2;  // quarter pixels
            const int a = p.angle;
            const int dx = abs32(x - 160);
            const int dy = abs32(y - 120);

            const int bend = (sinQ12(a * 3 + time * 3) >> 7) +
                             (sinQ12(a * 5 - time * 2) >> 8);
            const int photon = abs32(r - (288 + bend));
            const int outer = abs32(r - (456 + (bend >> 1)));
            const int flow = sinQ12((r >> 1) - a * 5 + time * 4) +
                             sinQ12(a * 7 + r * 2 - time * 3);
            const int radial = min32(255, (r * 3) >> 2);
            unsigned index = static_cast<unsigned>(clampInt(18 + radial / 3 +
                                      ((flow + 8192) >> 7), 0, 255));
            const uint32_t* palette = nebula;

            // A broad coloured accretion veil encloses the black capture disk.
            if (outer < 50) {
                palette = prism;
                index = static_cast<unsigned>(176 + clampInt((50 - outer) * 1, 0, 72) +
                                               ((flow >> 9) & 7));
            }
            if (photon < 42) {
                palette = prism;
                index = static_cast<unsigned>(clampInt(164 + ((42 - photon) * 2) +
                                      ((sinQ12(a * 9 + time * 5) + 4096) >> 7), 0, 255));
            }
            if (photon < 10) {
                palette = ice;
                index = static_cast<unsigned>(clampInt(208 + ((flow + 8192) >> 7), 0, 255));
            }

            // A narrow pair of relativistic jets adds a vertical silhouette and
            // moves a hot packet along the beam without per-pixel random state.
            if (dy > 72 && dy < 116) {
                const int jetWidth = 5 + ((dy - 72) >> 3);
                if (dx < jetWidth) {
                    const int packet = abs32(static_cast<int>((dy * 24U + time * 13U) & 255U) - 128);
                    if (dx < 2 || packet < 18) {
                        palette = ice;
                        index = static_cast<unsigned>(clampInt(194 + (18 - min32(18, packet)) * 3, 0, 255));
                    }
                }
            }

            // The event horizon remains almost black, with a thin blue rim.
            if (r < 202) {
                palette = kPalette[kDeepsea];
                index = static_cast<unsigned>(r > 174 ? 5 + (r - 174) * 2 : 0);
            }

            // Sparse stationary stars are hash-stable, so the lens appears to
            // bend a field of distant points rather than emit random glitter.
            const uint32_t star = hash32(static_cast<uint32_t>((x >> 3) * 0x1f123bb5U) ^
                                         static_cast<uint32_t>((y >> 3) * 0x5f356495U));
            uint16_t pixel = pal(palette, index, dither, x);
            if (r > 350 && (star & 127U) == 3U &&
                (x & 7) == static_cast<int>((star >> 8) & 7U) &&
                (y & 7) == static_cast<int>((star >> 11) & 7U)) {
                pixel = pal(ice, 170U + ((star >> 18) & 63U), dither, x);
            }
            out[x - x0] = pixel;
        });
    }
}

// 1: Silkstorm Vortex. A silk-ribbon/swirl-stripe derivative: two counter-
//    winding spectral shears cross into a continuous iridescent whirlpool.
void silkstormVortex(uint16_t* dst, int x0, int y0, int w, int h, uint32_t t) {
    const uint32_t time = t & 0xffffU;
    const uint32_t* aurora = kPalette[kAurora];
    const uint32_t* prism = kPalette[kPrism];
    const uint32_t* gold = kPalette[kGold];
    for (int row = 0; row < h; ++row) {
        const int y = y0 + row;
        const uint32_t* dither = kDither[y & 3];
        uint16_t* out = dst + row * w;
        polarRow(x0, w, y, [&](int x, PolarSample p) {
            const int r = p.r_q4 >> 2;
            const int a = p.angle;
            const int phaseA = a * 3 + r * 5 + static_cast<int>(time) * 5;
            const int phaseB = a * 7 - r * 3 - static_cast<int>(time) * 4 + 211;
            const int phaseC = a * 2 + r * 9 - static_cast<int>(time) * 2;
            const int wa = sinQ12(static_cast<uint32_t>(phaseA));
            const int wb = sinQ12(static_cast<uint32_t>(phaseB));
            const int wc = sinQ12(static_cast<uint32_t>(phaseC));
            const int field = wa + wb + (wc >> 1);
            const int radialGlow = min32(72, r >> 4);
            unsigned index = static_cast<unsigned>(clampInt(32 + radialGlow +
                                      ((field + 10240) >> 6), 0, 255));
            const uint32_t* palette = aurora;

            // Thin high-energy crests make the two warped sheets read as
            // ribbons instead of a generic plasma field.
            if (abs32(wa) < 300) {
                palette = prism;
                index = static_cast<unsigned>(clampInt(174 + ((wb + wc + 8192) >> 7), 0, 255));
            }
            if (abs32(wb) < 190 && r > 44) {
                palette = gold;
                index = static_cast<unsigned>(clampInt(150 + ((wa + 4096) >> 6), 0, 255));
            }
            // The vortex core breathes through an opalescent hot spot. The
            // phase is continuous, so the animation does not jump at wrap.
            if (r < 110) {
                palette = prism;
                index = static_cast<unsigned>(clampInt(188 + ((field + 12288) >> 7), 0, 255));
            }
            out[x - x0] = pal(palette, index, dither, x);
        });
    }
}

}  // namespace

const char* richerClaude32Name(unsigned local) {
    static const char* names[] = {"lensing-crown", "silkstorm-vortex"};
    return local < 2 ? names[local] : "unknown";
}

void renderRicherClaude32(uint16_t* dst, int x, int y, int w, int h,
                          uint32_t tick, unsigned local) {
    if (!dst || w <= 0 || h <= 0 || local > 1) return;
    if (local == 0) lensingCrown(dst, x, y, w, h, tick);
    else silkstormVortex(dst, x, y, w, h, tick);
}

}  // namespace vl
