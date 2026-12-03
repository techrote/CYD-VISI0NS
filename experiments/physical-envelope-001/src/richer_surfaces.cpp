// Original native-resolution surface studies for classic LX6 CYD.
#include "richer_surfaces.h"
#include "hq_kit.h"

namespace vl {
namespace {
using namespace hq;
constexpr const char* kNames[18] = {
    "liquid-glass", "abyss-caustics", "opal-silk", "molten-chrome",
    "petrol-marble", "cobalt-eddies", "aurora-volume", "jade-cells",
    "ember-continents", "glacial-fracture", "velvet-smoke", "steam-organza",
    "copper-braid", "mercury-tide", "pearl-shell", "acid-pools",
    "solar-convection", "biolum-current"
};
constexpr uint8_t kPalettes[18] = {
    kOcean, kDeepsea, kOpal, kCopper, kPrism, kOcean, kAurora, kEmerald,
    kMagma, kIce, kTwilight, kSteel, kCopper, kSteel, kOpal, kEmerald,
    kFire, kDeepsea
};
// The cache holds column terms, never a scaled image. Full key permits
// same-tick serial parameter edits and arbitrary tile order.
struct SurfaceCache {
    uint32_t tick = 0;
    unsigned scene = 0;
    RicherParams params{};
    bool ready = false;
    int16_t u[320], a[320], b[320];
};
SurfaceCache g_cache;
// Pearl's angular terms depend only on angle and frame parameters, not radius.
// Exact int16/int8 tables replace two repeated sine lookups per pixel. Their
// lifetime is the complete shared-cache key below; no allocation is needed.
int16_t g_pearlAngleWarp[1024];
int8_t g_pearlAngleLight[1024];
inline int absI(int x) { return x < 0 ? -x : x; }
inline bool equalParams(const RicherParams& a, const RicherParams& b) {
    return a.phase == b.phase && a.scale_q8 == b.scale_q8 && a.speed == b.speed &&
           a.hue == b.hue && a.amount == b.amount && a.quality == b.quality;
}
inline int wave(int x) { return sinQ12(static_cast<uint32_t>(x)); }
const SurfaceCache& prepare(uint32_t tick, unsigned scene, const RicherParams& p, unsigned phase) {
    if (!g_cache.ready || g_cache.tick != tick || g_cache.scene != scene || !equalParams(g_cache.params, p)) {
        const int scale = clampInt(p.scale_q8, 64, 1024);
        for (int x = 0; x < 320; ++x) {
            const int u = ((x - 160) * scale) >> 7;
            g_cache.u[x] = static_cast<int16_t>(u);
            g_cache.a[x] = static_cast<int16_t>(wave(u * 2 + static_cast<int>(phase)));
            g_cache.b[x] = static_cast<int16_t>(wave(u * 3 - static_cast<int>(phase * 2U)));
        }
        if (scene == 14) {
            const int bend = 8 + (p.amount >> 2);
            const int t = static_cast<int>(phase);
            for (int angle = 0; angle < 1024; ++angle) {
                g_pearlAngleWarp[angle] = static_cast<int16_t>((wave(angle * 3 + t) * bend) >> 10);
                g_pearlAngleLight[angle] = static_cast<int8_t>(wave(angle + t) >> 7);
            }
        }
        g_cache.tick = tick; g_cache.scene = scene; g_cache.params = p; g_cache.ready = true;
    }
    return g_cache;
}

template<unsigned Scene>
void render(uint16_t* dst, int x0, int y0, int w, int h, uint32_t tick, const RicherParams& p) {
    // Mask time before signed field math: all phases are periodic modulo 1024.
    const unsigned phase = ((p.phase >> 6) + tick * static_cast<unsigned>(p.speed)) & 1023U;
    const int t = static_cast<int>(phase);
    const int scale = clampInt(p.scale_q8, 64, 1024);
    const int bend = 8 + (p.amount >> 2);
    const SurfaceCache& c = prepare(tick, Scene, p, phase);
    const uint32_t* palette = kPalette[kPalettes[Scene]];
    for (int row = 0; row < h; ++row) {
        const int y = y0 + row;
        const int v = ((y - 120) * scale) >> 7;
        const int rowA = wave(v * 3 - t), rowB = wave(v * 2 + t * 2);
        const int warp = (rowA * bend) >> 12;
        const uint32_t* dither = kDither[y & 3];
        uint16_t* out = dst + row * w;
        for (int col = 0; col < w; ++col) {
            const int x = x0 + col, u = c.u[x], a = c.a[x], b = c.b[x];
            int index = 0;
            if constexpr (Scene == 0) { // Rounded moving refractive lenses.
                const int field = wave(u * 2 + warp + t) + rowB;
                index = 120 + (wave((field >> 5) + v + t) >> 5);
            } else if constexpr (Scene == 1) { // Narrow folded caustic ridges.
                const int q = absI(wave(u * 3 + warp + t) + rowB);
                index = clampInt(255 - (q >> 3), 0, 255);
            } else if constexpr (Scene == 2) { // Long curved silky reflection threads.
                const int fold = wave(u * 5 + warp + (b >> 6) + t);
                index = 128 + (fold >> 6) + (rowB >> 7) + (wave(u + v * 2 - t) >> 7);
            } else if constexpr (Scene == 3) { // Metallic reflections with a moving highlight.
                const int z = (a * rowB) >> 12;
                index = 112 + (z >> 5) + (wave(u * 2 - v * 3 + (z >> 5) + t) >> 6);
            } else if constexpr (Scene == 4) { // Nested oil-like coherent marbling lobes.
                const int lobe = wave(u + warp - t) + rowB;
                index = 128 + (wave((lobe >> 4) + v + t) >> 5) + (a >> 8);
            } else if constexpr (Scene == 5) { // Curling polar eddies and spiral filaments.
                const PolarSample q = polarAt(x, y);
                const int curl = q.angle * 3 + ((q.r_q4 * scale) >> 11) - t;
                index = 128 + (wave(curl + (a >> 6)) >> 6) + (wave((q.r_q4 >> 2) + t) >> 6);
            } else if constexpr (Scene == 6) { // Vertical curtains drifting sideways in depth.
                const int curtain = wave(u * 4 + warp + (rowB >> 6) + t);
                index = (((curtain + 4096) >> 5) * (192 + (rowA >> 6))) >> 8;
            } else if constexpr (Scene == 7) { // Rounded jade cell walls and deformed interiors.
                const int cell = absI(wave(u * 3 + warp + t)) + absI(rowB);
                index = 224 - (cell >> 5) + (b >> 8);
            } else if constexpr (Scene == 8) { // Dark continents with glowing channel boundaries.
                const int field = wave(u * 2 + warp - t) + rowB + (b >> 1);
                index = clampInt(255 - (absI(field) >> 3), 0, 255) + ((field > 1800) ? 20 : 0);
            } else if constexpr (Scene == 9) { // Fine ice creases over broad frosted bands.
                const int crease = absI(wave(u * 4 + warp + t) - rowB);
                index = 96 + (crease >> 6) + (wave(u - v * 2 + t) >> 7);
            } else if constexpr (Scene == 10) { // Full-field twisting smoke; no plume mask/sparkles.
                const int cloud = wave(u + (rowB >> 5) + t) + wave(v * 2 + (a >> 5) - t);
                index = 96 + (cloud >> 7) + (wave(u + v - t * 2) >> 8);
            } else if constexpr (Scene == 11) { // Sheer steam sheets with uneven curling folds.
                const int thin = wave(u * 2 + warp + t) + wave(v * 3 + (b >> 5) - t);
                index = 128 + (thin >> 7) + (absI(a - rowA) >> 7);
            } else if constexpr (Scene == 12) { // Copper threads over/under curved carriers.
                const int crossing = wave(u * 4 + v * 2 + warp + t);
                const int thread = wave(u * 2 - v * 4 + (b >> 6) - t);
                index = 128 + (((crossing * thread) >> 12) >> 5) + (rowA >> 8);
            } else if constexpr (Scene == 13) { // Broad liquid-metal normals and specular stripe.
                const int normal = wave(u + warp + t) + rowB;
                index = 128 + (wave((normal >> 4) + (b >> 7)) >> 5);
            } else if constexpr (Scene == 14) { // Curled concentric pearlescent shell growth.
                const PolarSample q = polarAt(x, y);
                const int rings = ((q.r_q4 * scale) >> 10) + g_pearlAngleWarp[q.angle];
                index = 128 + (wave(rings - t * 2) >> 6) + g_pearlAngleLight[q.angle];
            } else if constexpr (Scene == 15) { // Rounded irregular acid pools with internal light.
                const int field = wave(u * 2 + warp + t) + wave(v * 2 + (a >> 6) - t);
                index = 128 + (field >> 6) + (wave((field >> 5) - t) >> 6);
            } else if constexpr (Scene == 16) { // Hot centers and deforming convection boundaries.
                const int field = wave(u * 2 + (rowB >> 5) + t) + rowA;
                index = 32 + (absI(field) >> 5) + (wave(u * 5 - v * 2 + t) >> 8);
            } else { // Sparse luminous streams over broad deep-sea currents.
                const int flow = wave(u * 3 + (rowA >> 5) - t) + rowB;
                const int ridge = clampInt(255 - (absI(flow) >> 3), 0, 255);
                index = (ridge >> 1) + 32 + (wave(u + v + t) >> 7);
            }
            // quality1 deliberately aliases quality0; no hidden fidelity loss.
            out[col] = pal(palette, static_cast<unsigned>(clampInt(index, 0, 255) + p.hue), dither, x);
        }
    }
}
}
const char* richerSurfacesName(unsigned id) { return id < 18 ? kNames[id] : nullptr; }
void renderRicherSurfaces(uint16_t* dst, int x, int y, int w, int h,
                          uint32_t tick, unsigned id, const RicherParams& p) {
    if (!hq::validTile(dst, x, y, w, h) || id >= 18) return;
    switch (id) {
#define SURFACE_CASE(N) case N: render<N>(dst, x, y, w, h, tick, p); break
        SURFACE_CASE(0); SURFACE_CASE(1); SURFACE_CASE(2); SURFACE_CASE(3);
        SURFACE_CASE(4); SURFACE_CASE(5); SURFACE_CASE(6); SURFACE_CASE(7);
        SURFACE_CASE(8); SURFACE_CASE(9); SURFACE_CASE(10); SURFACE_CASE(11);
        SURFACE_CASE(12); SURFACE_CASE(13); SURFACE_CASE(14); SURFACE_CASE(15);
        SURFACE_CASE(16); SURFACE_CASE(17);
#undef SURFACE_CASE
    }
}
}
