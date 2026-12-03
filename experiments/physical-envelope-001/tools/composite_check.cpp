#include "../src/composite_kernels.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

bool fail(const char *what, unsigned frame, const char *scene, size_t index,
          uint16_t expected, uint16_t actual) {
    std::cerr << "FAIL," << what << ",scene=" << scene
              << ",frame=" << frame << ",index=" << index
              << ",expected=0x" << std::hex << expected
              << ",actual=0x" << actual << std::dec << '\n';
    return false;
}

uint16_t oracleBlend565(uint16_t a, uint16_t b, uint8_t alpha) {
    const uint32_t wb = alpha > 16U ? 16U : alpha;
    const uint32_t wa = 16U - wb;
    const uint32_t ca = a;
    const uint32_t cb = b;
    const uint32_t red = ((((ca >> 11) & 31U) * wa + ((cb >> 11) & 31U) * wb) >> 4) & 31U;
    const uint32_t green = ((((ca >> 5) & 63U) * wa + ((cb >> 5) & 63U) * wb) >> 4) & 63U;
    const uint32_t blue = (((ca & 31U) * wa + (cb & 31U) * wb) >> 4) & 31U;
    return static_cast<uint16_t>((red << 11) | (green << 5) | blue);
}

uint16_t oracleExpand222(uint8_t source) {
    static const uint8_t expand2to5[4] = {0, 10, 21, 31};
    static const uint8_t expand2to6[4] = {0, 21, 42, 63};
    const uint8_t red = expand2to5[(source >> 6) & 3U];
    const uint8_t green = expand2to6[(source >> 4) & 3U];
    const uint8_t blue = expand2to5[(source >> 2) & 3U];
    return static_cast<uint16_t>((static_cast<uint16_t>(red) << 11) |
                                 (static_cast<uint16_t>(green) << 5) | blue);
}

uint16_t oracle1555(uint16_t base, uint16_t source) {
    if ((source & 0x8000U) == 0) return base;
    const uint16_t red = static_cast<uint16_t>((source >> 10) & 31U);
    const uint16_t green5 = static_cast<uint16_t>((source >> 5) & 31U);
    const uint16_t green6 = static_cast<uint16_t>((green5 * 2U) + (green5 / 16U));
    const uint16_t blue = static_cast<uint16_t>(source & 31U);
    return static_cast<uint16_t>((red << 11) | (green6 << 5) | blue);
}

uint16_t oracle222Coverage(uint16_t base, uint8_t source) {
    const uint8_t alpha = source & 3U;
    if (alpha == 0U) return base;
    if (alpha == 1U) return oracleBlend565(base, oracleExpand222(source), 8);
    if (alpha == 2U) return oracleExpand222(source);
    return 0;
}

uint16_t oracle222Four(uint16_t base, uint8_t source) {
    const uint8_t alpha = source & 3U;
    const uint16_t color = oracleExpand222(source);
    if (alpha == 0U) return base;
    if (alpha == 3U) return color;
    const uint32_t weight_source = alpha;
    const uint32_t weight_base = 3U - weight_source;
    const uint32_t red = (((base >> 11) & 31U) * weight_base + ((color >> 11) & 31U) * weight_source) / 3U;
    const uint32_t green = (((base >> 5) & 63U) * weight_base + ((color >> 5) & 63U) * weight_source) / 3U;
    const uint32_t blue = ((base & 31U) * weight_base + (color & 31U) * weight_source) / 3U;
    return static_cast<uint16_t>((red << 11) | (green << 5) | blue);
}

uint16_t oracle222Invert(uint16_t base, uint8_t source) {
    const uint8_t alpha = source & 3U;
    if (alpha == 0U) return base;
    if (alpha == 1U) return oracleBlend565(base, oracleExpand222(source), 8);
    if (alpha == 2U) return oracleExpand222(source);
    return static_cast<uint16_t>(base ^ 0xffffU);
}

uint16_t swap16(uint16_t value) {
    return static_cast<uint16_t>((value >> 8) | (value << 8));
}

uint32_t nextRandom(uint32_t &state) {
    state = state * 1664525U + 1013904223U;
    return state;
}

bool checkBlendKernels() {
    const size_t counts[] = {1, 3, 37, 257};
    uint32_t random = 0x5a17c0deU;
    size_t checked = 0;

    for (size_t ci = 0; ci < sizeof(counts) / sizeof(counts[0]); ++ci) {
        const size_t count = counts[ci];
        std::vector<uint16_t> a(count), b(count);
        std::vector<uint8_t> alpha(count);
        std::vector<uint16_t> scalar_guard(count + 2, 0xa55aU);
        std::vector<uint16_t> packed_guard(count + 2, 0x5aa5U);
        uint16_t *scalar = scalar_guard.data() + 1;
        uint16_t *packed = packed_guard.data() + 1;

        for (size_t i = 0; i < count; ++i) {
            a[i] = static_cast<uint16_t>(nextRandom(random));
            b[i] = static_cast<uint16_t>(nextRandom(random));
        }

        // Rotate all 256 input byte weights through every lane. This covers
        // endpoints 0/16 plus every value above the 0..16 clamp ceiling.
        for (unsigned weight = 0; weight <= 255U; ++weight) {
            for (size_t i = 0; i < count; ++i) {
                alpha[i] = static_cast<uint8_t>((weight + i * 73U) & 255U);
            }
            vl::blendAlpha565Reference(a.data(), b.data(), scalar, alpha.data(), count);
            vl::blendAlpha565Fast(a.data(), b.data(), packed, alpha.data(), count);
            for (size_t i = 0; i < count; ++i) {
                const uint16_t expected = oracleBlend565(a[i], b[i], alpha[i]);
                if (scalar[i] != expected) return fail("alpha-reference", weight, "blend", i, expected, scalar[i]);
                if (packed[i] != expected) return fail("alpha-packed", weight, "blend", i, expected, packed[i]);
                ++checked;
            }
            if (scalar_guard.front() != 0xa55aU || scalar_guard.back() != 0xa55aU ||
                packed_guard.front() != 0x5aa5U || packed_guard.back() != 0x5aa5U) {
                std::cerr << "FAIL,alpha-guard,count=" << count << ",weight=" << weight << '\n';
                return false;
            }
        }

        // Exact in-place aliases are part of the documented buffer contract.
        std::vector<uint16_t> alias_a = a;
        std::vector<uint16_t> alias_b = b;
        for (size_t i = 0; i < count; ++i) alpha[i] = static_cast<uint8_t>((i * 11U) & 255U);
        vl::blendAlpha565Fast(alias_a.data(), b.data(), alias_a.data(), alpha.data(), count);
        vl::blendAlpha565Reference(a.data(), alias_b.data(), alias_b.data(), alpha.data(), count);
        for (size_t i = 0; i < count; ++i) {
            const uint16_t expected = oracleBlend565(a[i], b[i], alpha[i]);
            if (alias_a[i] != expected) return fail("alias-a", 0, "blend", i, expected, alias_a[i]);
            if (alias_b[i] != expected) return fail("alias-b", 0, "blend", i, expected, alias_b[i]);
        }
    }

    // A zero-length call must not dereference null pointers.
    vl::blendAlpha565Reference(nullptr, nullptr, nullptr, nullptr, 0);
    vl::blendAlpha565Fast(nullptr, nullptr, nullptr, nullptr, 0);
    const uint16_t primary_a = 0x1234U;
    const uint16_t primary_b = 0xf81fU;
    if (oracleBlend565(primary_a, primary_b, 0) != primary_a ||
        oracleBlend565(primary_a, primary_b, 16) != primary_b) {
        std::cerr << "FAIL,alpha-endpoints\n";
        return false;
    }
    std::cout << "PASS,alpha-blend,pixels_checked=" << checked
              << ",weights=0..255,counts=1|3|37|257,guards=ok,aliases=ok\n";
    return true;
}

bool check1555Kernels() {
    const size_t count = 65536U;
    std::vector<uint16_t> base(count), source(count), expected(count);
    std::vector<uint16_t> reference(count), fast(count);
    uint32_t random = 0x1555c0deU;
    for (size_t i = 0; i < count; ++i) {
        source[i] = static_cast<uint16_t>(i);
        base[i] = static_cast<uint16_t>(nextRandom(random) ^ static_cast<uint32_t>(i * 811U));
        expected[i] = oracle1555(base[i], source[i]);
    }
    vl::composite1555Reference(base.data(), source.data(), reference.data(), count);
    vl::composite1555Fast(base.data(), source.data(), fast.data(), count);
    for (size_t i = 0; i < count; ++i) {
        if (reference[i] != expected[i]) return fail("argb1555-reference", 0, "binary-argb1555", i, expected[i], reference[i]);
        if (fast[i] != expected[i]) return fail("argb1555-fast", 0, "binary-argb1555", i, expected[i], fast[i]);
    }
    std::vector<uint16_t> alias = base;
    vl::composite1555Fast(alias.data(), source.data(), alias.data(), count);
    for (size_t i = 0; i < count; ++i) {
        if (alias[i] != expected[i]) return fail("argb1555-alias", 0, "binary-argb1555", i, expected[i], alias[i]);
    }

    const size_t odd_counts[] = {1, 3, 37, 257};
    for (size_t ci = 0; ci < sizeof(odd_counts) / sizeof(odd_counts[0]); ++ci) {
        const size_t n = odd_counts[ci];
        std::vector<uint16_t> b(n), s(n), out(n), in_place(n);
        for (size_t i = 0; i < n; ++i) {
            b[i] = static_cast<uint16_t>(nextRandom(random));
            s[i] = static_cast<uint16_t>(nextRandom(random));
            in_place[i] = b[i];
        }
        vl::composite1555Reference(b.data(), s.data(), out.data(), n);
        for (size_t i = 0; i < n; ++i) {
            const uint16_t want = oracle1555(b[i], s[i]);
            if (out[i] != want) return fail("argb1555-odd", 0, "binary-argb1555", i, want, out[i]);
        }
        vl::composite1555Fast(in_place.data(), s.data(), in_place.data(), n);
        for (size_t i = 0; i < n; ++i) {
            const uint16_t want = oracle1555(b[i], s[i]);
            if (in_place[i] != want) return fail("argb1555-odd-alias", 0, "binary-argb1555", i, want, in_place[i]);
        }
    }
    vl::composite1555Reference(nullptr, nullptr, nullptr, 0);
    vl::composite1555Fast(nullptr, nullptr, nullptr, 0);
    const uint16_t base_color = 0x1234U;
    const uint16_t red1555 = 0xfc00U;
    const uint16_t green1555 = 0x83e0U;
    const uint16_t blue1555 = 0x801fU;
    if (oracle1555(base_color, 0x7fffU) != base_color ||
        oracle1555(base_color, red1555) != 0xf800U ||
        oracle1555(base_color, green1555) != 0x07e0U ||
        oracle1555(base_color, blue1555) != 0x001fU) {
        std::cerr << "FAIL,argb1555-primary-colors\n";
        return false;
    }
    std::cout << "PASS,argb1555,all_words=65536,opaque_words=32768,odd_counts=1|3|37|257,alias=base\n";
    return true;
}

typedef void (*Blend222Fn)(const uint16_t *, const uint8_t *, uint16_t *, size_t);
typedef uint16_t (*Oracle222Fn)(uint16_t, uint8_t);

bool check2222Kernel(const char *label, Blend222Fn reference_fn,
                     Blend222Fn fast_fn, Oracle222Fn oracle_fn) {
    const size_t count = 256U * 37U;
    std::vector<uint16_t> base(count), expected(count);
    std::vector<uint8_t> source(count);
    std::vector<uint16_t> reference_guard(count + 2, 0xa55aU);
    std::vector<uint16_t> fast_guard(count + 2, 0x5aa5U);
    uint16_t *reference = reference_guard.data() + 1;
    uint16_t *fast = fast_guard.data() + 1;
    uint32_t random = 0x2222c0deU;
    for (size_t i = 0; i < count; ++i) {
        source[i] = static_cast<uint8_t>(i & 255U);
        base[i] = static_cast<uint16_t>(nextRandom(random));
        expected[i] = oracle_fn(base[i], source[i]);
    }
    reference_fn(base.data(), source.data(), reference, count);
    fast_fn(base.data(), source.data(), fast, count);
    for (size_t i = 0; i < count; ++i) {
        if (reference[i] != expected[i]) return fail("rgb222-reference", source[i], label, i, expected[i], reference[i]);
        if (fast[i] != expected[i]) return fail("rgb222-fast", source[i], label, i, expected[i], fast[i]);
    }
    if (reference_guard.front() != 0xa55aU || reference_guard.back() != 0xa55aU ||
        fast_guard.front() != 0x5aa5U || fast_guard.back() != 0x5aa5U) {
        std::cerr << "FAIL,rgb222-guard,case=" << label << '\n';
        return false;
    }

    std::vector<uint16_t> alias = base;
    fast_fn(alias.data(), source.data(), alias.data(), count);
    for (size_t i = 0; i < count; ++i) {
        const uint16_t want = oracle_fn(base[i], source[i]);
        if (alias[i] != want) return fail("rgb222-alias", source[i], label, i, want, alias[i]);
    }

    const size_t odd_counts[] = {1, 3, 37, 257};
    for (size_t ci = 0; ci < sizeof(odd_counts) / sizeof(odd_counts[0]); ++ci) {
        const size_t n = odd_counts[ci];
        std::vector<uint16_t> b(n), out(n), in_place(n);
        std::vector<uint8_t> s(n);
        for (size_t i = 0; i < n; ++i) {
            b[i] = static_cast<uint16_t>(nextRandom(random));
            in_place[i] = b[i];
            s[i] = static_cast<uint8_t>((i * 79U + 255U) & 255U);
        }
        reference_fn(b.data(), s.data(), out.data(), n);
        fast_fn(in_place.data(), s.data(), in_place.data(), n);
        for (size_t i = 0; i < n; ++i) {
            const uint16_t want = oracle_fn(b[i], s[i]);
            if (out[i] != want) return fail("rgb222-odd", s[i], label, i, want, out[i]);
            if (in_place[i] != want) return fail("rgb222-odd-alias", s[i], label, i, want, in_place[i]);
        }
    }
    reference_fn(nullptr, nullptr, nullptr, 0);
    fast_fn(nullptr, nullptr, nullptr, 0);
    std::cout << "PASS," << label << ",all_codes=256,varied_bases=" << count
              << ",odd_counts=1|3|37|257,alias=base\n";
    return true;
}

bool checkRgb2222Mapping() {
    const uint16_t base = 0x1234U;
    if (oracle222Coverage(base, 0x00U) != base) return fail("mapping-a0", 0, "rgb222-half", 0, base, oracle222Coverage(base, 0x00U));
    if (oracle222Coverage(base, 0xc2U) != 0xf800U) return fail("mapping-red", 0, "rgb222-half", 0, 0xf800U, oracle222Coverage(base, 0xc2U));
    if (oracle222Coverage(base, 0x32U) != 0x07e0U) return fail("mapping-green", 0, "rgb222-half", 0, 0x07e0U, oracle222Coverage(base, 0x32U));
    if (oracle222Coverage(base, 0x0eU) != 0x001fU) return fail("mapping-blue", 0, "rgb222-half", 0, 0x001fU, oracle222Coverage(base, 0x0eU));
    if (oracle222Coverage(base, 0xc3U) != 0) return fail("mapping-a3-black", 0, "rgb222-half", 0, 0, oracle222Coverage(base, 0xc3U));
    if (oracle222Four(0, 0xc1U) != 0x5000U) return fail("mapping-a1-third", 0, "rgba2222-four", 0, 0x5000U, oracle222Four(0, 0xc1U));
    if (oracle222Four(0, 0xc2U) != 0xa000U) return fail("mapping-a2-two-thirds", 0, "rgba2222-four", 0, 0xa000U, oracle222Four(0, 0xc2U));
    if (oracle222Four(base, 0xc3U) != 0xf800U) return fail("mapping-a3-opaque", 0, "rgba2222-four", 0, 0xf800U, oracle222Four(base, 0xc3U));
    if (oracle222Invert(base, 0xc3U) != 0xedcbU) return fail("mapping-invert", 0, "rgb222-invert", 0, 0xedcbU, oracle222Invert(base, 0xc3U));
    std::cout << "PASS,rgb2222-mapping,primary-colors=exact,alpha-endpoints=exact,a3-black/invert=exact\n";
    return true;
}

bool writePreview(const char *path) {
    if (path == nullptr || path[0] == '\0') return false;
    const int tile_width = 320;
    const int tile_height = 240;
    const int columns = 4;
    const int rows = 2;
    std::vector<std::vector<uint16_t>> tiles(vl::kCompositeSceneCount,
        std::vector<uint16_t>(static_cast<size_t>(tile_width) * tile_height));
    for(size_t scene=0;scene<vl::kCompositeSceneCount;++scene)
        vl::renderCompositeReference(tiles[scene].data(),0,0,tile_width,tile_height,
                                      static_cast<vl::CompositeScene>(scene),17U);
    std::ofstream image(path, std::ios::binary);
    if (!image) {
        std::cerr << "FAIL,preview-open,path=" << path << '\n';
        return false;
    }
    image << "P6\n" << columns * tile_width << ' ' << rows * tile_height << "\n255\n";
    for (int y = 0; y < rows * tile_height; ++y) {
        for (int x = 0; x < columns * tile_width; ++x) {
            const int scene_index = (y / tile_height) * columns + (x / tile_width);
            uint8_t r = 0, g = 0, b = 0;
            if (scene_index < static_cast<int>(vl::kCompositeSceneCount)) {
                const std::vector<uint16_t> &tile=tiles[static_cast<size_t>(scene_index)];
                const uint16_t pixel = tile[static_cast<size_t>(y % tile_height) * tile_width +
                                            static_cast<size_t>(x % tile_width)];
                const uint8_t r5 = static_cast<uint8_t>((pixel >> 11) & 31U);
                const uint8_t g6 = static_cast<uint8_t>((pixel >> 5) & 63U);
                const uint8_t b5 = static_cast<uint8_t>(pixel & 31U);
                r = static_cast<uint8_t>((r5 * 255U + 15U) / 31U);
                g = static_cast<uint8_t>((g6 * 255U + 31U) / 63U);
                b = static_cast<uint8_t>((b5 * 255U + 15U) / 31U);
            }
            const char rgb[3] = {static_cast<char>(r), static_cast<char>(g), static_cast<char>(b)};
            image.write(rgb, sizeof(rgb));
        }
    }
    if (!image) {
        std::cerr << "FAIL,preview-write,path=" << path << '\n';
        return false;
    }
    std::cout << "PASS,preview,path=" << path << ",size=1280x480,frame=17\n";
    return true;
}

const vl::CompositeScene kScenes[vl::kCompositeSceneCount] = {
    vl::CompositeScene::DualField,
    vl::CompositeScene::MaskedField,
    vl::CompositeScene::Layered,
    vl::CompositeScene::Binary1555,
    vl::CompositeScene::Coverage2222,
    vl::CompositeScene::Alpha2222,
    vl::CompositeScene::Coverage2222Invert
};

bool checkCrop(vl::CompositeScene scene, uint32_t frame,
               int x, int y, int w, int h) {
    const size_t count = static_cast<size_t>(w) * static_cast<size_t>(h);
    std::vector<uint16_t> ref_guard(count + 2, 0x96a5U);
    std::vector<uint16_t> fast_guard(count + 2, 0xa569U);
    std::vector<uint16_t> wire_guard(count + 2, 0x6996U);
    uint16_t *reference = ref_guard.data() + 1;
    uint16_t *fast = fast_guard.data() + 1;
    uint16_t *wire = wire_guard.data() + 1;

    vl::renderCompositeReference(reference, x, y, w, h, scene, frame);
    vl::renderCompositeFast(fast, x, y, w, h, scene, frame, false);
    vl::renderCompositeFast(wire, x, y, w, h, scene, frame, true);
    for (size_t i = 0; i < count; ++i) {
        if (reference[i] != fast[i]) return fail("crop-fast", frame, vl::compositeName(scene), i, reference[i], fast[i]);
        const uint16_t expected_wire = swap16(reference[i]);
        if (wire[i] != expected_wire) return fail("crop-wire", frame, vl::compositeName(scene), i, expected_wire, wire[i]);
    }
    if (ref_guard.front() != 0x96a5U || ref_guard.back() != 0x96a5U ||
        fast_guard.front() != 0xa569U || fast_guard.back() != 0xa569U ||
        wire_guard.front() != 0x6996U || wire_guard.back() != 0x6996U) {
        std::cerr << "FAIL,crop-guard,scene=" << vl::compositeName(scene) << '\n';
        return false;
    }
    return true;
}

bool checkFullFrames() {
    const uint32_t frames[] = {0U, 1U, 17U, 255U, 65535U};
    const size_t pixels = 320U * 240U;
    std::vector<uint16_t> reference(pixels), fast(pixels), wire(pixels);

    for (size_t s = 0; s < vl::kCompositeSceneCount; ++s) {
        for (size_t f = 0; f < sizeof(frames) / sizeof(frames[0]); ++f) {
            const vl::CompositeScene scene = kScenes[s];
            const uint32_t frame = frames[f];
            vl::renderCompositeReference(reference.data(), 0, 0, 320, 240, scene, frame);
            vl::renderCompositeFast(fast.data(), 0, 0, 320, 240, scene, frame, false);
            vl::renderCompositeFast(wire.data(), 0, 0, 320, 240, scene, frame, true);
            size_t distinct = 0;
            uint16_t previous = 0;
            std::vector<uint16_t> sorted(reference);
            std::sort(sorted.begin(), sorted.end());
            for (size_t i = 0; i < pixels; ++i) {
                if (reference[i] != fast[i]) return fail("full-fast", frame, vl::compositeName(scene), i, reference[i], fast[i]);
                const uint16_t expected_wire = swap16(reference[i]);
                if (wire[i] != expected_wire) return fail("full-wire", frame, vl::compositeName(scene), i, expected_wire, wire[i]);
                if (i == 0 || sorted[i] != previous) ++distinct;
                previous = sorted[i];
            }
            if (distinct < 128) {
                std::cerr << "FAIL,scene-variety,scene=" << vl::compositeName(scene)
                          << ",frame=" << frame << ",distinct=" << distinct << '\n';
                return false;
            }
            std::cout << "PASS,full-frame,scene=" << vl::compositeName(scene)
                      << ",frame=" << frame << ",pixels=" << pixels
                      << ",distinct=" << distinct << ",wire=exact\n";
        }
    }
    return true;
}

bool checkCropsAndNoOps() {
    const uint32_t frames[] = {0U, 17U, 65535U};
    const int crops[][4] = {
        {13, 9, 37, 19},
        {319, 239, 5, 3},
        {-11, 237, 17, 9},
        {101, -23, 1, 7},
        {-33, -5, 9, 1}
    };
    for (size_t s = 0; s < vl::kCompositeSceneCount; ++s) {
        for (size_t f = 0; f < sizeof(frames) / sizeof(frames[0]); ++f) {
            for (size_t c = 0; c < sizeof(crops) / sizeof(crops[0]); ++c) {
                if (!checkCrop(kScenes[s], frames[f], crops[c][0], crops[c][1],
                               crops[c][2], crops[c][3])) return false;
            }
        }
    }
    uint16_t guard = 0xbeefU;
    vl::renderCompositeReference(&guard, 0, 0, 0, 1, vl::CompositeScene::DualField, 0);
    vl::renderCompositeFast(&guard, 0, 0, 1, 0, vl::CompositeScene::Layered, 0, false);
    vl::renderCompositeReference(nullptr, 0, 0, 1, 1, vl::CompositeScene::Layered, 0);
    if (guard != 0xbeefU) {
        std::cerr << "FAIL,no-op-guard\n";
        return false;
    }
    std::cout << "PASS,crops,odd-widths=ok,negative-origins=ok,guards=ok,no-ops=ok\n";
    return true;
}

} // namespace

int main(int argc, char **argv) {
    std::cout << "COMPOSITE_CHECK,scenes=dual-field|masked-field|layered-four-layer"
                 "|binary-argb1555|rgb222-half|rgba2222-four|rgb222-invert"
                 ",frames=0|1|17|255|65535,blend=all-byte-weights\n";
    if (!checkBlendKernels()) return 1;
    if (!check1555Kernels()) return 1;
    if (!check2222Kernel("rgb222-half", vl::composite2222Reference,
                         vl::composite2222Fast, oracle222Coverage)) return 1;
    if (!check2222Kernel("rgba2222-four", vl::composite2222FourReference,
                         vl::composite2222FourFast, oracle222Four)) return 1;
    if (!check2222Kernel("rgb222-invert", vl::composite2222InvertReference,
                         vl::composite2222InvertFast, oracle222Invert)) return 1;
    if (!checkRgb2222Mapping()) return 1;
    if (!checkFullFrames()) return 1;
    if (!checkCropsAndNoOps()) return 1;
    if (argc == 3 && std::strcmp(argv[1], "--preview") == 0) {
        if (!writePreview(argv[2])) return 1;
    } else if (argc != 1) {
        std::cerr << "usage: composite_check [--preview OUTPUT.ppm]\n";
        return 2;
    }
    std::cout << "PASS,all-composite-checks\n";
    return 0;
}
