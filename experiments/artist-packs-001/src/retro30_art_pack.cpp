#include "retro30_art_pack.h"

#include <array>
#include <cstddef>

namespace vl {
namespace {

struct RGB8 { uint8_t r, g, b; };
using Palette = std::array<uint16_t, 16>;
using PaletteBank = std::array<Palette, 12>;

constexpr RGB8 kStops[12][3] = {
    {{2, 7, 35}, {17, 105, 221}, {185, 244, 255}},
    {{20, 2, 35}, {141, 29, 190}, {255, 188, 232}},
    {{0, 24, 27}, {0, 148, 137}, {187, 255, 154}},
    {{31, 5, 0}, {203, 58, 15}, {255, 227, 137}},
    {{7, 10, 30}, {48, 78, 177}, {130, 255, 227}},
    {{30, 9, 5}, {180, 86, 32}, {255, 221, 164}},
    {{4, 3, 20}, {221, 35, 123}, {255, 180, 195}},
    {{1, 18, 32}, {13, 141, 181}, {166, 255, 247}},
    {{25, 11, 0}, {187, 128, 23}, {255, 245, 177}},
    {{10, 4, 25}, {81, 43, 164}, {246, 139, 255}},
    {{0, 14, 8}, {48, 154, 74}, {222, 255, 120}},
    {{18, 4, 20}, {141, 44, 151}, {129, 231, 255}}
};

constexpr uint8_t mix8(uint8_t a, uint8_t b, unsigned t) {
    return static_cast<uint8_t>((static_cast<unsigned>(a) * (32U - t) +
                                 static_cast<unsigned>(b) * t + 16U) >> 5U);
}

constexpr uint16_t pack565(RGB8 c) {
    return static_cast<uint16_t>(((static_cast<uint16_t>(c.r) >> 3U) << 11U) |
                                 ((static_cast<uint16_t>(c.g) >> 2U) << 5U) |
                                 (static_cast<uint16_t>(c.b) >> 3U));
}

constexpr PaletteBank makePalettes() {
    PaletteBank bank{};
    for (unsigned p = 0; p < bank.size(); ++p) {
        for (unsigned i = 0; i < 16; ++i) {
            const unsigned segment = i < 8U ? 0U : 1U;
            const unsigned local = i < 8U ? i : i - 8U;
            const unsigned amount = local * 32U / 7U;
            const RGB8 a = kStops[p][segment];
            const RGB8 b = kStops[p][segment + 1U];
            bank[p][i] = pack565({mix8(a.r, b.r, amount),
                                  mix8(a.g, b.g, amount),
                                  mix8(a.b, b.b, amount)});
        }
    }
    return bank;
}

constexpr PaletteBank kPalettes = makePalettes();

constexpr uint8_t kBayer8[64] = {
     0,32, 8,40, 2,34,10,42, 48,16,56,24,50,18,58,26,
    12,44, 4,36,14,46, 6,38, 60,28,52,20,62,30,54,22,
     3,35,11,43, 1,33, 9,41, 51,19,59,27,49,17,57,25,
    15,47, 7,39,13,45, 5,37, 63,31,55,23,61,29,53,21
};

constexpr std::array<uint8_t, 256> makeNoise() {
    std::array<uint8_t, 256> result{};
    uint32_t state = 0x83d2e91bU;
    for (std::size_t i = 0; i < result.size(); ++i) {
        state ^= state << 13U;
        state ^= state >> 17U;
        state ^= state << 5U;
        result[i] = static_cast<uint8_t>(state >> 28U);
    }
    return result;
}

constexpr std::array<uint8_t, 256> kNoise = makeNoise();

enum class Kind : uint8_t {
    Flow, Curtain, Bitloom, Ordered, Grain, Cellular, Raster, Facet,
    Caustic, Skyline, Cloud, Prism, Terrain, Stars, Weave, Diamond
};

struct SceneDef {
    const char* name;
    Kind kind;
    uint8_t palette;
    uint8_t a, b, c, d;
    uint8_t mode;
};

// Each small family has six independently composed members. Parameters control
// geometry, time direction, cell scale, highlight placement, and color rhythm.
// The palette is only one part of the variation.
constexpr SceneDef kScenes[] = {
    {"blue-hour-veil", Kind::Flow, 0, 2, 3, 5, 1, 0},
    {"orchid-rivulets", Kind::Flow, 1, 5, 2, 3, 2, 0},
    {"copper-tide", Kind::Flow, 5, 3, 6, 7, 1, 0},
    {"mint-fjord", Kind::Flow, 2, 4, 1, 6, 3, 0},
    {"ultraviolet-weft", Kind::Flow, 9, 7, 3, 2, 4, 0},
    {"rose-current", Kind::Flow, 6, 1, 5, 4, 2, 0},

    {"saffron-curtain", Kind::Curtain, 8, 3, 1, 2, 4, 0},
    {"arctic-palimpsest", Kind::Curtain, 7, 5, 3, 1, 5, 0},
    {"plum-stagewash", Kind::Curtain, 1, 2, 5, 3, 3, 0},
    {"verdigris-banners", Kind::Curtain, 10, 7, 2, 4, 4, 0},
    {"afterglow-ribbons", Kind::Curtain, 3, 4, 4, 2, 5, 0},
    {"deep-sea-drape", Kind::Curtain, 4, 6, 1, 3, 3, 0},

    {"binary-orchard", Kind::Bitloom, 2, 2, 3, 3, 4, 0},
    {"cobalt-circuit", Kind::Bitloom, 0, 5, 1, 4, 3, 0},
    {"amber-switchyard", Kind::Bitloom, 8, 3, 5, 2, 5, 0},
    {"magenta-telemetry", Kind::Bitloom, 6, 4, 2, 5, 4, 0},
    {"tidal-register", Kind::Bitloom, 7, 7, 3, 2, 3, 0},
    {"violet-logic-garden", Kind::Bitloom, 9, 1, 6, 4, 5, 0},

    {"bayer-sunrise", Kind::Ordered, 3, 2, 5, 4, 3, 0},
    {"bayer-opal", Kind::Ordered, 7, 5, 2, 3, 4, 0},
    {"bayer-furnace", Kind::Ordered, 5, 3, 6, 2, 5, 0},
    {"bayer-cosmos", Kind::Ordered, 9, 7, 1, 5, 3, 0},
    {"bayer-mintglass", Kind::Ordered, 2, 4, 3, 2, 4, 0},
    {"bayer-rosechrome", Kind::Ordered, 6, 1, 4, 3, 5, 0},

    {"lapis-grain", Kind::Grain, 0, 2, 3, 5, 1, 0},
    {"ember-grain", Kind::Grain, 3, 5, 1, 3, 2, 0},
    {"seafoam-grain", Kind::Grain, 7, 3, 6, 2, 3, 0},
    {"violet-mineral", Kind::Grain, 9, 4, 2, 4, 5, 0},
    {"ochre-silt", Kind::Grain, 8, 7, 4, 1, 2, 0},
    {"rose-dust", Kind::Grain, 6, 1, 5, 3, 4, 0},

    {"jade-cellarium", Kind::Cellular, 2, 3, 5, 2, 4, 0},
    {"amber-cellarium", Kind::Cellular, 8, 4, 2, 3, 5, 0},
    {"blue-cellarium", Kind::Cellular, 0, 5, 3, 4, 2, 0},
    {"violet-cellarium", Kind::Cellular, 9, 2, 6, 5, 3, 0},
    {"coral-cellarium", Kind::Cellular, 6, 6, 1, 2, 5, 0},
    {"glacier-cellarium", Kind::Cellular, 7, 3, 4, 5, 2, 0},

    {"raster-velvet", Kind::Raster, 1, 3, 2, 4, 3, 0},
    {"raster-topaz", Kind::Raster, 8, 5, 4, 3, 4, 0},
    {"raster-tidepool", Kind::Raster, 7, 2, 5, 2, 5, 0},
    {"raster-cosmos", Kind::Raster, 9, 7, 1, 5, 3, 0},
    {"raster-limewire", Kind::Raster, 10, 4, 3, 3, 5, 0},
    {"raster-rosebeam", Kind::Raster, 6, 6, 2, 4, 2, 0},

    {"faceted-ice", Kind::Facet, 7, 2, 5, 3, 4, 0},
    {"faceted-citrine", Kind::Facet, 8, 5, 2, 4, 3, 0},
    {"faceted-amethyst", Kind::Facet, 9, 3, 6, 2, 5, 0},
    {"faceted-malva", Kind::Facet, 1, 6, 3, 5, 2, 0},
    {"faceted-fern", Kind::Facet, 10, 4, 1, 3, 5, 0},
    {"faceted-copper", Kind::Facet, 5, 7, 4, 2, 3, 0},

    {"caustic-ribbon", Kind::Caustic, 7, 3, 4, 1, 5, 0},
    {"caustic-medallion", Kind::Caustic, 5, 5, 2, 4, 3, 0},
    {"caustic-honey", Kind::Caustic, 8, 2, 6, 3, 4, 0},
    {"caustic-abyss", Kind::Caustic, 0, 6, 3, 5, 2, 0},
    {"caustic-plum", Kind::Caustic, 1, 4, 5, 2, 3, 0},
    {"caustic-aurora", Kind::Caustic, 2, 7, 1, 4, 5, 0},

    {"neon-arcology", Kind::Skyline, 0, 3, 5, 4, 2, 0},
    {"sunset-terraces", Kind::Skyline, 3, 5, 2, 3, 4, 0},
    {"jade-spires", Kind::Skyline, 10, 2, 6, 5, 3, 0},
    {"violet-viaduct", Kind::Skyline, 9, 6, 3, 2, 5, 0},
    {"iceport-silhouette", Kind::Skyline, 7, 4, 1, 4, 3, 0},
    {"copper-nightmarket", Kind::Skyline, 5, 7, 4, 3, 2, 0},

    {"cloud-opal", Kind::Cloud, 7, 3, 4, 2, 5, 0},
    {"cloud-embers", Kind::Cloud, 3, 5, 2, 4, 3, 0},
    {"cloud-lagoon", Kind::Cloud, 0, 2, 6, 3, 4, 0},
    {"cloud-orchid", Kind::Cloud, 1, 6, 1, 5, 2, 0},
    {"cloud-citrus", Kind::Cloud, 10, 4, 5, 2, 3, 0},
    {"cloud-rose", Kind::Cloud, 6, 7, 3, 4, 5, 0},

    {"prism-shards-01", Kind::Prism, 9, 3, 5, 2, 4, 0},
    {"prism-shards-02", Kind::Prism, 3, 5, 2, 4, 3, 0},
    {"prism-shards-03", Kind::Prism, 7, 2, 6, 3, 5, 0},
    {"prism-shards-04", Kind::Prism, 6, 6, 1, 5, 2, 0},
    {"prism-shards-05", Kind::Prism, 8, 4, 4, 3, 5, 0},
    {"prism-shards-06", Kind::Prism, 0, 7, 3, 2, 4, 0},

    {"terrace-of-glass", Kind::Terrain, 7, 2, 5, 3, 4, 0},
    {"cinder-delta", Kind::Terrain, 3, 5, 3, 4, 2, 0},
    {"emerald-ravine", Kind::Terrain, 10, 3, 6, 2, 5, 0},
    {"violet-mesa", Kind::Terrain, 9, 6, 2, 5, 3, 0},
    {"sapphire-badlands", Kind::Terrain, 0, 4, 4, 3, 5, 0},
    {"ochre-dunes", Kind::Terrain, 8, 7, 1, 4, 2, 0},

    {"starship-wake", Kind::Stars, 0, 3, 5, 2, 4, 0},
    {"comet-harbor", Kind::Stars, 7, 5, 2, 4, 3, 0},
    {"rose-nebula-dust", Kind::Stars, 6, 2, 6, 3, 5, 0},
    {"copper-constellation", Kind::Stars, 5, 6, 3, 5, 2, 0},
    {"mint-quasar", Kind::Stars, 2, 4, 1, 3, 5, 0},
    {"ultraviolet-drift", Kind::Stars, 9, 7, 4, 2, 3, 0},

    {"woven-graphite", Kind::Weave, 4, 3, 5, 2, 4, 0},
    {"woven-reef", Kind::Weave, 7, 5, 2, 4, 3, 0},
    {"woven-amber", Kind::Weave, 8, 2, 6, 3, 5, 0},
    {"woven-orchid", Kind::Weave, 1, 6, 1, 5, 2, 0},
    {"woven-fern", Kind::Weave, 10, 4, 4, 2, 5, 0},
    {"woven-copper", Kind::Weave, 5, 7, 3, 4, 2, 0},

    {"diamond-tessera", Kind::Diamond, 9, 3, 5, 2, 4, 0},
    {"diamond-snowfield", Kind::Diamond, 7, 5, 2, 4, 3, 0},
    {"diamond-roseglass", Kind::Diamond, 6, 2, 6, 3, 5, 0},
    {"diamond-copperleaf", Kind::Diamond, 5, 6, 3, 5, 2, 0},
    {"diamond-lagoon", Kind::Diamond, 0, 4, 1, 3, 5, 0},
    {"diamond-velvet", Kind::Diamond, 1, 7, 4, 2, 3, 0}
};

constexpr unsigned kCuratedCount = sizeof(kScenes) / sizeof(kScenes[0]);
constexpr unsigned kSceneCount = 512U;
constexpr unsigned kGeneratedCount = kSceneCount - kCuratedCount;
constexpr unsigned kModesPerFamily = 32U;
constexpr unsigned kGeneratedModes = kModesPerFamily - 6U;

constexpr const char* kFamilyPrefix[16] = {
    "flow", "curtain", "bitloom", "bayer", "grain", "cell",
    "raster", "facet", "caustic", "city", "cloud", "prism",
    "terrain", "stars", "weave", "diamond"
};

struct GeneratedName { char text[11]; };

constexpr std::array<GeneratedName, kGeneratedCount> makeGeneratedNames() {
    std::array<GeneratedName, kGeneratedCount> names{};
    for (unsigned i = 0; i < kGeneratedCount; ++i) {
        const unsigned family = i / kGeneratedModes;
        const unsigned variant = 6U + (i % kGeneratedModes);
        unsigned pos = 0;
        while (kFamilyPrefix[family][pos] != '\0') {
            names[i].text[pos] = kFamilyPrefix[family][pos];
            ++pos;
        }
        names[i].text[pos++] = '-';
        const unsigned shown = variant + 1U;
        names[i].text[pos++] = static_cast<char>('0' + ((shown / 10U) % 10U));
        names[i].text[pos++] = static_cast<char>('0' + (shown % 10U));
        names[i].text[pos] = '\0';
    }
    return names;
}

constexpr auto kGeneratedNames = makeGeneratedNames();

SceneDef makeGeneratedScene(unsigned local_scene) {
    const unsigned extra = local_scene - kCuratedCount;
    const unsigned family = extra / kGeneratedModes;
    const unsigned variant = 6U + (extra % kGeneratedModes);
    SceneDef s{};
    s.kind = static_cast<Kind>(family);
    s.palette = static_cast<uint8_t>((family * 7U + variant * 5U + variant / 3U) % 12U);
    s.a = static_cast<uint8_t>(1U + ((variant * 5U + family * 3U) % 7U));
    s.b = static_cast<uint8_t>(1U + ((variant * 3U + family * 5U) % 6U));
    s.c = static_cast<uint8_t>(1U + ((variant * 2U + family * 7U) % 6U));
    s.d = static_cast<uint8_t>(1U + ((variant * 4U + family * 3U) % 5U));
    s.mode = static_cast<uint8_t>(variant);
    return s;
}

using Renderer = void (*)(uint16_t*, int, int, int, int, uint32_t, const SceneDef&);

inline uint8_t tri4(uint32_t phase) {
    const uint32_t p = phase & 255U;
    const uint32_t reflect = 0U - (p >> 7U);
    return static_cast<uint8_t>(((p ^ reflect) >> 3U) & 15U);
}

inline uint8_t fold32(uint32_t value) {
    const uint32_t p = value & 63U;
    return static_cast<uint8_t>((p ^ (0U - (p >> 5U))) & 31U);
}

inline uint32_t absDiff(int a, int b) {
    const int32_t delta = static_cast<int32_t>(a - b);
    const uint32_t bits = static_cast<uint32_t>(delta);
    const uint32_t sign = 0U - (bits >> 31U);
    return (bits ^ sign) - sign;
}

inline uint32_t cellHash(uint32_t x, uint32_t y) {
    uint32_t h = x * 13U + y * 29U + (x ^ (y << 1U)) * 3U;
    h ^= h >> 5U;
    h ^= h << 3U;
    h ^= h >> 7U;
    return h;
}

inline uint16_t color(const SceneDef& scene, uint32_t index) {
    return kPalettes[scene.palette][index & 15U];
}

void renderFlow(uint16_t* dst, int x, int y, int w, int h, uint32_t time,
                const SceneDef& s) {
    for (int row = 0; row < h; ++row) {
        const int gy = y + row;
        uint16_t* out = dst + row * w;
        const uint32_t stepA = s.a + (s.mode & 3U);
        const uint32_t stepB = s.c + (s.mode % 3U);
        uint32_t a = static_cast<uint32_t>(x * stepA + gy * (s.b + ((s.mode >> 1U) & 3U))) + time * s.d;
        uint32_t b = static_cast<uint32_t>(x * stepB - gy * (s.b + 1U)) - time * (s.a + 1U);
        const uint32_t envelope = static_cast<uint32_t>(gy * (s.c + 1U)) + time * s.b;
        for (int col = 0; col < w; ++col, a += stepA, b += stepB) {
            const uint32_t u = tri4(a);
            const uint32_t v = tri4(b);
            const uint32_t swell = tri4(envelope + (u << 4U));
            out[col] = color(s, (u + (v >> 1U) + (swell >> 2U) + s.d) & 15U);
        }
    }
}

void renderCurtain(uint16_t* dst, int x, int y, int w, int h, uint32_t time,
                   const SceneDef& s) {
    for (int row = 0; row < h; ++row) {
        const int gy = y + row;
        uint16_t* out = dst + row * w;
        const uint32_t veil = static_cast<uint32_t>(gy * s.a) + time * (s.b + 1U);
        const uint32_t soft = tri4(veil);
        const uint32_t drift = (soft >> 2U) + (time >> s.c) +
                               ((static_cast<uint32_t>(gy) * (s.mode + 1U)) >> s.d);
        const uint32_t horizon = static_cast<uint32_t>(gy >> s.d) +
                                 ((static_cast<uint32_t>(gy) * s.mode) >> 4U);
        uint32_t beam = static_cast<uint32_t>(x) + drift;
        for (int col = 0; col < w; ++col, ++beam) {
            const uint32_t band = ((beam >> s.d) + horizon) & 15U;
            const uint32_t fringe = ((beam + horizon) >> 2U) & 3U;
            out[col] = color(s, band + fringe * 2U + (soft >> 2U));
        }
    }
}

void renderBitloom(uint16_t* dst, int x, int y, int w, int h, uint32_t time,
                   const SceneDef& s) {
    for (int row = 0; row < h; ++row) {
        const int gy = y + row;
        uint16_t* out = dst + row * w;
        const uint32_t yy = static_cast<uint32_t>(gy + time * s.b);
        const uint32_t rowCode = ((yy >> s.d) ^ (yy >> (s.d + 2U)) ^
                                   (yy >> (s.d + (s.mode % 3U)))) & 15U;
        for (int col = 0; col < w; ++col) {
            const uint32_t xx = static_cast<uint32_t>(x + col) + time * s.a;
            const uint32_t lo = (xx >> s.c) ^ (xx >> (s.c + 2U)) ^
                                (xx >> (s.c + (s.mode % 3U)));
            const uint32_t planes = (lo ^ (rowCode << 1U) ^
                                     ((xx + yy) >> (s.c + 1U))) & 15U;
            out[col] = color(s, planes + ((xx >> (s.c + 4U)) & 3U));
        }
    }
}

void renderOrdered(uint16_t* dst, int x, int y, int w, int h, uint32_t time,
                   const SceneDef& s) {
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row);
        uint16_t* out = dst + row * w;
        const uint32_t by = (gy + (time >> s.c) + gy * s.mode) & 7U;
        for (int col = 0; col < w; ++col) {
            const uint32_t gx = static_cast<uint32_t>(x + col);
            const uint32_t phaseA = (gx * s.a + gy * (s.b + s.mode + 1U) +
                                     time * s.d) >> 3U;
            const uint32_t phaseB = (gx * (s.c + 2U) - gy * (s.a + 2U) -
                                     time * s.b) >> 3U;
            const uint32_t coarse = tri4(phaseA) + (tri4(phaseB) >> 1U);
            const uint32_t bx = (gx + (time >> (s.c - 1U)) + gy * (s.mode + 1U)) & 7U;
            const uint32_t threshold = kBayer8[(by << 3U) | bx] >> 2U;
            const uint32_t contour = ((gx + gy * s.d + time) >> 5U) & 3U;
            out[col] = color(s, coarse + threshold + contour * 2U);
        }
    }
}

void renderGrain(uint16_t* dst, int x, int y, int w, int h, uint32_t time,
                 const SceneDef& s) {
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row);
        uint16_t* out = dst + row * w;
        const uint32_t ny = (gy + (time >> s.b) + (gy * (s.mode >> 1U))) & 15U;
        const uint32_t wash = tri4(gy * s.a + time * s.d);
        const uint32_t envelope = (gy * (s.c + 1U) + (time >> 1U)) >> 4U;
        for (int col = 0; col < w; ++col) {
            const uint32_t gx = static_cast<uint32_t>(x + col);
            const uint32_t nx = (gx + time * s.d + gy * (s.mode + 1U)) & 15U;
            const uint32_t grain = kNoise[(ny << 4U) | nx];
            const uint32_t macro = ((gx * s.c + gy * s.b +
                                     ((gx ^ (gy << (s.mode & 3U))) >> 1U)) >> 5U) & 7U;
            out[col] = color(s, grain + macro + (wash >> 1U) + (envelope & 3U));
        }
    }
}

void renderCellular(uint16_t* dst, int x, int y, int w, int h, uint32_t time,
                    const SceneDef& s) {
    const uint32_t cellShift = 3U + (s.c & 1U);
    const uint32_t cellMask = (1U << cellShift) - 1U;
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row) + (time >> s.d);
        uint16_t* out = dst + row * w;
        const uint32_t cy = gy >> cellShift;
        const uint32_t ly = gy & cellMask;
        for (int col = 0; col < w; ++col) {
            const uint32_t gx = static_cast<uint32_t>(x + col) + (time >> (s.d - 1U));
            const uint32_t cx = gx >> cellShift;
            const uint32_t lx = gx & cellMask;
            const uint32_t hash = cellHash(cx * s.a + s.mode * 7U,
                                           cy * s.b + s.mode * 11U);
            const uint32_t fold = (lx ^ (ly * (s.c + (s.mode & 3U))) ^
                                   (lx >> (1U + (s.mode & 1U)))) & 15U;
            const uint32_t seam = (lx == 0U || ly == 0U) ? 8U : 0U;
            const uint32_t core = ((lx == cellMask / 2U) && (ly == cellMask / 2U)) ? 7U : 0U;
            out[col] = color(s, (hash >> 3U) + fold + seam + core + (time & 3U));
        }
    }
}

void renderRaster(uint16_t* dst, int x, int y, int w, int h, uint32_t time,
                  const SceneDef& s) {
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row);
        uint16_t* out = dst + row * w;
        const uint32_t line = tri4(gy * s.a + time * s.b);
        const uint32_t slot = (gy + (time >> s.d)) >> s.c;
        const uint32_t rowShear = (line >> 2U) + ((slot & 3U) << 2U);
        for (int col = 0; col < w; ++col) {
            const uint32_t gx = static_cast<uint32_t>(x + col);
            const uint32_t source = (gx * ((s.mode % 3U) + 1U) +
                                     static_cast<uint32_t>(gy * ((s.mode >> 1U) + 1U)) +
                                     rowShear + time * s.c) >> s.d;
            const uint32_t subpixel = ((gx + time) >> 2U) & 3U;
            const uint32_t gate = ((source >> 2U) ^ slot) & 1U;
            out[col] = color(s, source + subpixel * s.a + (gate << 3U));
        }
    }
}

void renderFacet(uint16_t* dst, int x, int y, int w, int h, uint32_t time,
                 const SceneDef& s) {
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row) + time * s.d;
        uint16_t* out = dst + row * w;
        const uint32_t fy = fold32((gy * s.a + gy * (s.mode + 1U)) >> 1U);
        for (int col = 0; col < w; ++col) {
            const uint32_t gx = static_cast<uint32_t>(x + col) + time * s.b;
            const uint32_t fx = fold32((gx * s.c + gy * ((s.mode >> 1U) + 1U)) >> 1U);
            const uint32_t lo = fx < fy ? fx : fy;
            const uint32_t hi = fx > fy ? fx : fy;
            const uint32_t bevel = ((fx ^ fy) + (hi >> 1U)) & 15U;
            const uint32_t facet = ((lo * s.d) + (hi >> 1U) + bevel) >> 2U;
            out[col] = color(s, facet + ((fx + fy + (time >> 2U)) >> 3U));
        }
    }
}

void renderCaustic(uint16_t* dst, int x, int y, int w, int h, uint32_t time,
                   const SceneDef& s) {
    for (int row = 0; row < h; ++row) {
        const int gy = y + row;
        uint16_t* out = dst + row * w;
        uint32_t p = static_cast<uint32_t>(x * s.a + gy * s.b) + time * s.d;
        uint32_t q = static_cast<uint32_t>(x * s.c - gy * (s.d + 1U)) - time * s.a;
        const uint32_t vertical = static_cast<uint32_t>(gy * (s.a + 2U)) + time * s.b;
        for (int col = 0; col < w; ++col, p += s.a, q += s.c) {
            const uint32_t a = tri4(p);
            const uint32_t b = tri4(q);
            const uint32_t c = tri4(vertical + (a << 3U) +
                                    static_cast<uint32_t>(x + col) * (s.mode + 1U));
            const uint32_t glint = (a + b + c) > (s.c * 5U) ? 15U : 0U;
            out[col] = color(s, ((a + b + (c >> 1U)) >> 1U) + glint);
        }
    }
}

void renderSkyline(uint16_t* dst, int x, int y, int w, int h, uint32_t time,
                   const SceneDef& s) {
    const uint32_t skylineBase = 78U + (s.a * 7U) + ((s.mode % 6U) * 3U);
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row);
        uint16_t* out = dst + row * w;
        const uint32_t sky = (gy * s.b + (time >> 1U)) >> 4U;
        for (int col = 0; col < w; ++col) {
            const uint32_t gx = static_cast<uint32_t>(x + col) + time * s.d;
            const uint32_t block = (gx + gy * (s.mode + 1U)) >> (s.c + 2U);
            const uint32_t hash = cellHash(block + s.b + s.mode * 3U,
                                           s.a + s.d + s.mode * 7U);
            const uint32_t building = skylineBase + (hash & 31U) + ((hash >> 7U) & 15U);
            const uint32_t windowX = (gx >> s.c) & 3U;
            const uint32_t windowY = (gy >> s.c) & 7U;
            const bool lit = (((windowX + windowY + block + (time >> 3U)) & 3U) == 0U);
            if (gy > building) {
                const uint32_t facade = ((gx >> (s.c + 1U)) + (gy >> 3U) + (hash >> 4U)) & 15U;
                out[col] = color(s, facade + (lit ? 8U : 0U));
            } else {
                const uint32_t cloud = ((gx * s.d + sky + (gy >> 3U)) >> 3U) & 15U;
                out[col] = color(s, cloud);
            }
        }
    }
}

void renderCloud(uint16_t* dst, int x, int y, int w, int h, uint32_t time,
                 const SceneDef& s) {
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row);
        uint16_t* out = dst + row * w;
        const uint32_t ny = (gy + (time >> s.c) +
                             gy * ((s.mode >> 1U) + 1U)) & 15U;
        const uint32_t swell = tri4(gy * s.a + time * s.b);
        const uint32_t band = ((gy * s.d + swell * 3U) >> 4U) & 15U;
        for (int col = 0; col < w; ++col) {
            const uint32_t gx = static_cast<uint32_t>(x + col);
            const uint32_t nx = (gx + time * s.d + gy * (s.mode + 1U)) & 15U;
            const uint32_t grain = kNoise[(ny << 4U) | nx];
            const uint32_t envelope = tri4((gx * s.c + gy * (s.b + 1U)) + time);
            const uint32_t cloud = (grain + (envelope >> 1U) + band) >> 1U;
            out[col] = color(s, cloud);
        }
    }
}

void renderPrism(uint16_t* dst, int x, int y, int w, int h, uint32_t time,
                 const SceneDef& s) {
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row) + (time >> 1U);
        uint16_t* out = dst + row * w;
        const uint32_t rowBits = (gy >> s.d) ^ (gy >> (s.d + 2U));
        for (int col = 0; col < w; ++col) {
            const uint32_t gx = static_cast<uint32_t>(x + col) + time * s.a;
            const uint32_t xBits = (gx >> s.c) ^ (gx >> (s.c + 2U));
            const uint32_t modeBits = (gy >> (s.d + (s.mode % 3U))) ^
                                      (gx >> (s.c + ((s.mode >> 1U) % 3U)));
            const uint32_t mask = (xBits ^ (rowBits << 1U) ^ (xBits >> 2U) ^ modeBits) & 15U;
            const uint32_t shard = ((gx + gy + time) >> (s.b + 1U)) & 7U;
            const uint32_t edge = ((gx ^ gy) >> s.b) & 3U;
            out[col] = color(s, mask + shard + (edge << 1U));
        }
    }
}

void renderTerrain(uint16_t* dst, int x, int y, int w, int h, uint32_t time,
                   const SceneDef& s) {
    for (int row = 0; row < h; ++row) {
        const int gy = y + row;
        uint16_t* out = dst + row * w;
        const uint32_t ridgeA = 76U + tri4(static_cast<uint32_t>(time + gy * (s.a + s.mode))) * 5U;
        const uint32_t ridgeB = 124U + tri4(static_cast<uint32_t>(time * s.b + gy * (s.c + 1U + s.mode))) * 3U;
        for (int col = 0; col < w; ++col) {
            const uint32_t gx = static_cast<uint32_t>(x + col);
            const uint32_t near = static_cast<uint32_t>(static_cast<int>(ridgeA) +
                                   static_cast<int>((gx * (s.d + 1U + (s.mode % 3U)) + time) >> 6U));
            const uint32_t far = ridgeB + ((gx * (s.a + 1U) + (time >> 1U) +
                                            ((gx ^ gy) << (s.mode & 1U))) >> 6U);
            uint32_t shade;
            if (static_cast<uint32_t>(gy) < near) {
                shade = ((static_cast<uint32_t>(gy) * s.c + gx * s.b + (time >> 1U)) >> 4U) & 15U;
            } else if (static_cast<uint32_t>(gy) < far) {
                shade = 6U + (((gx >> s.c) ^ (static_cast<uint32_t>(gy) >> 2U)) & 7U);
            } else {
                const uint32_t depth = static_cast<uint32_t>(gy) - far;
                const uint32_t strata = ((gx * s.d + depth * s.a + (time >> 2U)) >> 3U) & 7U;
                shade = 4U + strata;
            }
            out[col] = color(s, shade);
        }
    }
}

void renderStars(uint16_t* dst, int x, int y, int w, int h, uint32_t time,
                 const SceneDef& s) {
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row) + (time >> s.b);
        uint16_t* out = dst + row * w;
        const uint32_t haze = tri4(gy * s.a + time * s.d);
        for (int col = 0; col < w; ++col) {
            const uint32_t gx = static_cast<uint32_t>(x + col) + time * s.c;
            const uint32_t cx = gx >> 2U;
            const uint32_t cy = gy >> 2U;
            const uint32_t hash = cellHash(cx + s.mode * 17U, cy + s.mode * 31U);
            const uint32_t sparse = (s.mode % 3U) == 0U ? 31U : 15U;
            const uint32_t sparkle = ((hash & sparse) == 0U) ? 15U :
                                      (((hash & 63U) == 1U) ? 11U : 0U);
            const uint32_t streak = ((gx + (hash >> 8U) + time) & 15U) == 0U ? 5U : 0U;
            const uint32_t nebula = tri4((gx * s.a + gy * (s.d + 1U)) + time);
            out[col] = color(s, sparkle + streak + (haze >> 1U) + (nebula >> 2U));
        }
    }
}

void renderWeave(uint16_t* dst, int x, int y, int w, int h, uint32_t time,
                 const SceneDef& s) {
    const uint32_t shiftX = s.c + 2U;
    const uint32_t shiftY = s.d + 2U;
    for (int row = 0; row < h; ++row) {
        const uint32_t gy = static_cast<uint32_t>(y + row) + (time >> 1U);
        uint16_t* out = dst + row * w;
        const uint32_t cy = gy >> shiftY;
        const uint32_t ly = gy & ((1U << shiftY) - 1U);
        for (int col = 0; col < w; ++col) {
            const uint32_t gx = static_cast<uint32_t>(x + col) + time * s.a;
            const uint32_t cx = gx >> shiftX;
            const uint32_t lx = gx & ((1U << shiftX) - 1U);
            const uint32_t warp = ((cx + cy + (time >> s.b) +
                                    ((cx ^ cy) >> (s.mode & 2U))) & 1U);
            const uint32_t thread = ((lx * (s.a + (s.mode & 3U)) +
                                      ly * (s.b + (s.mode >> 1U)) +
                                      (cx ^ cy) + (lx >> (1U + (s.mode & 1U)))) >> 2U) & 15U;
            const uint32_t over = (warp == 0U) ? ((lx < ly) ? 8U : 0U) : ((ly < lx) ? 8U : 0U);
            const uint32_t glint = ((lx == 0U) || (ly == 0U)) ? 4U : 0U;
            out[col] = color(s, thread + over + glint);
        }
    }
}

template <unsigned Mode>
void renderDiamondShape(uint16_t* dst, int x, int y, int w, int h, uint32_t time,
                        const SceneDef& s) {
    const int centerX = 156 + static_cast<int>((time >> s.c) & 15U) - 7;
    const int centerY = 116 + static_cast<int>((time >> s.d) & 7U) - 3;
    for (int row = 0; row < h; ++row) {
        const int gy = y + row;
        uint16_t* out = dst + row * w;
        const uint32_t dy = absDiff(gy, centerY);
        for (int col = 0; col < w; ++col) {
            const int gx = x + col;
            const uint32_t dx = absDiff(gx, centerX);
            uint32_t field;
            if constexpr (Mode == 0U) {
                field = dx + dy;
            } else if constexpr (Mode == 1U) {
                field = dx > dy ? dx : dy;
            } else if constexpr (Mode == 2U) {
                const uint32_t lo = dx < dy ? dx : dy;
                const uint32_t hi = dx > dy ? dx : dy;
                field = (lo * 2U) + (hi >> 1U);
            } else if constexpr (Mode == 3U) {
                const uint32_t u = absDiff(gx + gy, centerX + centerY);
                const uint32_t v = absDiff(gx - gy, centerX - centerY);
                field = (u + v) >> 1U;
            } else if constexpr (Mode == 4U) {
                const uint32_t fx = fold32(static_cast<uint32_t>(gx) + time * s.a);
                const uint32_t fy = fold32(static_cast<uint32_t>(gy) + time * s.b);
                field = absDiff(static_cast<int>(fx), 16) + absDiff(static_cast<int>(fy), 16);
            } else {
                field = ((dx * dx) >> 5U) + ((dy * dy) >> 4U);
            }
            const uint32_t ripple = tri4((field * s.a) + ((dx + dy) * s.b) + time * s.d);
            const uint32_t edge = ((field >> s.c) ^ ((dx + dy) >> (s.c + 1U))) & 7U;
            const uint32_t glow = field < (28U + s.a * 5U) ? 8U : 0U;
            out[col] = color(s, ripple + edge + glow);
        }
    }
}

void renderDiamond(uint16_t* dst, int x, int y, int w, int h, uint32_t time,
                   const SceneDef& s) {
    switch (s.mode % 6U) {
        case 0U: renderDiamondShape<0>(dst, x, y, w, h, time, s); break;
        case 1U: renderDiamondShape<1>(dst, x, y, w, h, time, s); break;
        case 2U: renderDiamondShape<2>(dst, x, y, w, h, time, s); break;
        case 3U: renderDiamondShape<3>(dst, x, y, w, h, time, s); break;
        case 4U: renderDiamondShape<4>(dst, x, y, w, h, time, s); break;
        default: renderDiamondShape<5>(dst, x, y, w, h, time, s); break;
    }
}

constexpr Renderer kRenderers[] = {
    &renderFlow, &renderCurtain, &renderBitloom, &renderOrdered,
    &renderGrain, &renderCellular, &renderRaster, &renderFacet,
    &renderCaustic, &renderSkyline, &renderCloud, &renderPrism,
    &renderTerrain, &renderStars, &renderWeave, &renderDiamond
};

}  // namespace

void renderRetro30ArtPack(uint16_t* dst, int x, int y, int w, int h,
                          uint32_t tick, unsigned local_scene) {
    if (!dst || x < 0 || y < 0 || w <= 0 || h <= 0 || w > 320 || h > 240 ||
        x > 320 - w || y > 240 - h || local_scene >= kSceneCount) return;
    SceneDef scene;
    if (local_scene < kCuratedCount) {
        scene = kScenes[local_scene];
        scene.mode = static_cast<uint8_t>(local_scene % 6U);
    } else {
        scene = makeGeneratedScene(local_scene);
    }
    kRenderers[static_cast<unsigned>(scene.kind)](dst, x, y, w, h, tick, scene);
}

const char* retro30ArtPackName(unsigned local_scene) {
    if (local_scene < kCuratedCount) return kScenes[local_scene].name;
    if (local_scene < kSceneCount) return kGeneratedNames[local_scene - kCuratedCount].text;
    return "unknown";
}

unsigned retro30ArtPackCount() { return kSceneCount; }

uint8_t retro30ArtPackTargetFps(unsigned local_scene) {
    return local_scene < kSceneCount ? 30U : 0U;
}

}  // namespace vl
