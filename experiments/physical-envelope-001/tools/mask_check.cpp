#include "../src/mask_kernels.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>

namespace {

const uint16_t kTints565[vl::kMaskMaxLayers] = {
    0xf800U, 0x07e0U, 0x001fU, 0xffe0U,
    0xf81fU, 0x07ffU, 0xffffU, 0x8410U
};

bool fail(const char *name, int layers, size_t offset, size_t index,
          uint16_t expected, uint16_t actual) {
    std::cerr << "FAIL," << name << ",layers=" << layers
              << ",bit_offset=" << offset << ",index=" << index
              << ",expected=0x" << std::hex << expected
              << ",actual=0x" << actual << std::dec << '\n';
    return false;
}

uint32_t nextRandom(uint32_t &state) {
    state = state * 1664525U + 1013904223U;
    return state;
}

uint16_t oraclePixel(uint16_t pixel, unsigned layer) {
    switch (layer & 3U) {
    case 0:
        return static_cast<uint16_t>(pixel ^ 0xffffU);
    case 1: {
        const uint32_t red = ((pixel >> 11) & 31U) >> 1;
        const uint32_t green = ((pixel >> 5) & 63U) >> 1;
        const uint32_t blue = (pixel & 31U) >> 1;
        return static_cast<uint16_t>((red << 11) | (green << 5) | blue);
    }
    case 2: {
        const uint16_t tint = kTints565[layer];
        const uint32_t red = (((pixel >> 11) & 31U) + ((tint >> 11) & 31U)) / 2U;
        const uint32_t green = (((pixel >> 5) & 63U) + ((tint >> 5) & 63U)) / 2U;
        const uint32_t blue = ((pixel & 31U) + (tint & 31U)) / 2U;
        return static_cast<uint16_t>((red << 11) | (green << 5) | blue);
    }
    default:
        return static_cast<uint16_t>(pixel ^ 0x07e0U);
    }
}

uint32_t rotateLeftOracle(uint32_t value, uint32_t amount) {
    const uint32_t shift = amount % 32U;
    if (shift == 0U) return value;
    return static_cast<uint32_t>((value << shift) | (value >> (32U - shift)));
}

uint32_t oraclePatternWord(unsigned layer, uint32_t row, uint32_t frame) {
    const uint32_t broad = rotateLeftOracle(0x00ff00ffU, row + frame * 3U);
    const uint32_t fine = rotateLeftOracle(0x11111111U, row * 3U + frame * 5U + 1U);
    const uint32_t medium = rotateLeftOracle(0x0f0f0f0fU, row * 5U + frame * 7U + 2U);
    const uint32_t blocks = rotateLeftOracle(0x0000ffffU, row * 7U + frame * 11U + 3U);
    const uint32_t checker = ((row + frame) % 2U) != 0U ? 0x55555555U : 0xaaaaaaaaU;
    switch (layer) {
    case 0: return broad;
    case 1: return fine;
    case 2: return medium;
    case 3: return blocks;
    case 4: return broad ^ fine;
    case 5: return broad & medium;
    case 6: return fine | blocks;
    case 7: return medium ^ checker;
    default: return 0U;
    }
}

uint8_t readBit(const uint8_t *plane, size_t bit) {
    return static_cast<uint8_t>((plane[bit >> 3] >> (bit & 7U)) & 1U);
}

bool checkFill() {
    const int counts[] = {1, 2, 4, 8};
    const uint32_t frame = 0xf1234567U;
    uint32_t total_bytes = 0;
    bool frame_changed = false;

    for (size_t ci = 0; ci < sizeof(counts) / sizeof(counts[0]); ++ci) {
        const int layers = counts[ci];
        std::vector<uint8_t> guarded[vl::kMaskMaxLayers];
        std::vector<uint8_t> repeat[vl::kMaskMaxLayers];
        std::vector<uint8_t> moved[vl::kMaskMaxLayers];
        uint8_t *planes[vl::kMaskMaxLayers] = {0};
        uint8_t *repeat_planes[vl::kMaskMaxLayers] = {0};
        uint8_t *moved_planes[vl::kMaskMaxLayers] = {0};

        for (int layer = 0; layer < layers; ++layer) {
            guarded[layer].assign(vl::kMaskFrameBytes + 2U, 0xa5U);
            repeat[layer].assign(vl::kMaskFrameBytes + 2U, 0x5aU);
            moved[layer].assign(vl::kMaskFrameBytes + 2U, 0x69U);
            planes[layer] = guarded[layer].data() + 1;
            repeat_planes[layer] = repeat[layer].data() + 1;
            moved_planes[layer] = moved[layer].data() + 1;
        }

        vl::fillMaskPlanes(planes, layers, frame);
        vl::fillMaskPlanes(repeat_planes, layers, frame);
        vl::fillMaskPlanes(moved_planes, layers, frame + 1U);

        for (int layer = 0; layer < layers; ++layer) {
            if (guarded[layer].front() != 0xa5U || guarded[layer].back() != 0xa5U ||
                repeat[layer].front() != 0x5aU || repeat[layer].back() != 0x5aU ||
                moved[layer].front() != 0x69U || moved[layer].back() != 0x69U) {
                std::cerr << "FAIL,fill-guard,layer=" << layer << '\n';
                return false;
            }
            if (std::memcmp(planes[layer], repeat_planes[layer], vl::kMaskFrameBytes) != 0) {
                std::cerr << "FAIL,fill-determinism,layer=" << layer << '\n';
                return false;
            }
            if (std::memcmp(planes[layer], moved_planes[layer], vl::kMaskFrameBytes) != 0) {
                frame_changed = true;
            }

            for (uint32_t row = 0; row < 240U; ++row) {
                for (uint32_t word = 0; word < 10U; ++word) {
                    const uint32_t expected = oraclePatternWord(static_cast<unsigned>(layer), row, frame);
                    const size_t index = static_cast<size_t>(row) * 40U + word * 4U;
                    const uint8_t expected_bytes[4] = {
                        static_cast<uint8_t>(expected),
                        static_cast<uint8_t>(expected >> 8),
                        static_cast<uint8_t>(expected >> 16),
                        static_cast<uint8_t>(expected >> 24)
                    };
                    if (std::memcmp(planes[layer] + index, expected_bytes, sizeof(expected_bytes)) != 0) {
                        std::cerr << "FAIL,fill-pattern,layer=" << layer
                                  << ",row=" << row << ",word=" << word << '\n';
                        return false;
                    }
                }
            }
            total_bytes += static_cast<uint32_t>(vl::kMaskFrameBytes);
        }
    }

    // Invalid layer counts and duplicate output storage must not be partially written.
    std::vector<uint8_t> sentinel(vl::kMaskFrameBytes, 0x3cU);
    uint8_t *invalid[3] = {sentinel.data(), sentinel.data(), sentinel.data()};
    vl::fillMaskPlanes(invalid, 3, frame);
    if (!std::all_of(sentinel.begin(), sentinel.end(), [](uint8_t value) { return value == 0x3cU; })) {
        std::cerr << "FAIL,fill-invalid-count-mutated\n";
        return false;
    }
    uint8_t *duplicate[2] = {sentinel.data(), sentinel.data()};
    vl::fillMaskPlanes(duplicate, 2, frame);
    if (!std::all_of(sentinel.begin(), sentinel.end(), [](uint8_t value) { return value == 0x3cU; })) {
        std::cerr << "FAIL,fill-duplicate-mutated\n";
        return false;
    }
    vl::fillMaskPlanes(nullptr, 8, frame);
    if (!frame_changed) {
        std::cerr << "FAIL,fill-frame-motion\n";
        return false;
    }
    std::cout << "PASS,fill,counts=1|2|4|8,bytes_checked=" << total_bytes
              << ",pattern_oracle=all_words,repeat=exact,motion=changed,guards=ok\n";
    return true;
}

bool checkOneCase(int layers, size_t bit_offset, size_t pixels, uint32_t &random,
                  size_t &checks) {
    const size_t needed_bits = bit_offset + pixels;
    const size_t bytes = (needed_bits + 7U) / 8U;
    std::vector<uint8_t> masks[vl::kMaskMaxLayers];
    std::vector<uint8_t> original_masks[vl::kMaskMaxLayers];
    const uint8_t *plane_ptrs[vl::kMaskMaxLayers] = {0};
    for (int layer = 0; layer < layers; ++layer) {
        masks[layer].resize(bytes);
        for (size_t i = 0; i < bytes; ++i) masks[layer][i] = static_cast<uint8_t>(nextRandom(random) >> 24);
        original_masks[layer] = masks[layer];
        plane_ptrs[layer] = masks[layer].data();
    }

    std::vector<uint16_t> base_guard(pixels + 2U, 0xa55aU);
    std::vector<uint16_t> reference_guard(pixels + 2U, 0x5aa5U);
    std::vector<uint16_t> fast_guard(pixels + 2U, 0x6996U);
    uint16_t *base = base_guard.data() + 1;
    uint16_t *reference = reference_guard.data() + 1;
    uint16_t *fast = fast_guard.data() + 1;
    for (size_t i = 0; i < pixels; ++i) base[i] = static_cast<uint16_t>(nextRandom(random));

    vl::applyMaskPlanesReference(base, reference, plane_ptrs, bit_offset, pixels, layers);
    vl::applyMaskPlanesFast(base, fast, plane_ptrs, bit_offset, pixels, layers);
    for (size_t i = 0; i < pixels; ++i) {
        uint16_t expected = base[i];
        for (int layer = 0; layer < layers; ++layer) {
            if (readBit(plane_ptrs[layer], bit_offset + i) != 0U) {
                expected = oraclePixel(expected, static_cast<unsigned>(layer));
            }
        }
        if (reference[i] != expected) return fail("reference-oracle", layers, bit_offset, i, expected, reference[i]);
        if (fast[i] != expected) return fail("fast-oracle", layers, bit_offset, i, expected, fast[i]);
        ++checks;
    }
    if (base_guard.front() != 0xa55aU || base_guard.back() != 0xa55aU ||
        reference_guard.front() != 0x5aa5U || reference_guard.back() != 0x5aa5U ||
        fast_guard.front() != 0x6996U || fast_guard.back() != 0x6996U) {
        std::cerr << "FAIL,apply-guard,layers=" << layers << ",offset=" << bit_offset << '\n';
        return false;
    }
    for (int layer = 0; layer < layers; ++layer) {
        if (masks[layer] != original_masks[layer]) {
            std::cerr << "FAIL,mask-mutated,layers=" << layers << ",plane=" << layer << '\n';
            return false;
        }
    }

    std::vector<uint16_t> ref_alias(base_guard.begin(), base_guard.end());
    std::vector<uint16_t> fast_alias(base_guard.begin(), base_guard.end());
    vl::applyMaskPlanesReference(ref_alias.data() + 1, ref_alias.data() + 1,
                                 plane_ptrs, bit_offset, pixels, layers);
    vl::applyMaskPlanesFast(fast_alias.data() + 1, fast_alias.data() + 1,
                            plane_ptrs, bit_offset, pixels, layers);
    for (size_t i = 0; i < pixels; ++i) {
        uint16_t expected = base[i];
        for (int layer = 0; layer < layers; ++layer) {
            if (readBit(plane_ptrs[layer], bit_offset + i) != 0U) {
                expected = oraclePixel(expected, static_cast<unsigned>(layer));
            }
        }
        if (ref_alias[i + 1U] != expected) return fail("reference-alias", layers, bit_offset, i, expected, ref_alias[i + 1U]);
        if (fast_alias[i + 1U] != expected) return fail("fast-alias", layers, bit_offset, i, expected, fast_alias[i + 1U]);
    }
    if (ref_alias.front() != 0xa55aU || ref_alias.back() != 0xa55aU ||
        fast_alias.front() != 0xa55aU || fast_alias.back() != 0xa55aU) {
        std::cerr << "FAIL,alias-guard,layers=" << layers << ",offset=" << bit_offset << '\n';
        return false;
    }
    return true;
}

bool checkHandVectors() {
    const uint16_t base_value = 0x1234U;
    uint8_t storage[4] = {0U, 0U, 0U, 0U};
    const uint8_t *planes[4] = {&storage[0], &storage[1], &storage[2], &storage[3]};
    uint16_t reference = 0;
    uint16_t fast = 0;

    for (unsigned layer = 0; layer < 4U; ++layer) {
        std::memset(storage, 0, sizeof(storage));
        storage[layer] = 1U;
        vl::applyMaskPlanesReference(&base_value, &reference, planes, 0, 1, 4);
        vl::applyMaskPlanesFast(&base_value, &fast, planes, 0, 1, 4);
        const uint16_t expected[] = {0xedcbU, 0x090aU, 0x0919U, 0x15d4U};
        if (reference != expected[layer]) return fail("hand-reference", 4, 0, layer, expected[layer], reference);
        if (fast != expected[layer]) return fail("hand-fast", 4, 0, layer, expected[layer], fast);
    }
    std::cout << "PASS,hand-vectors,invert=edcb,half=090a,blue-tint=0919,green-xor=15d4\n";
    return true;
}

bool checkRandomOffsets() {
    const int counts[] = {1, 2, 4, 8};
    const size_t lengths[] = {1U, 3U, 7U, 8U, 9U, 15U, 17U, 31U, 32U, 33U, 257U};
    uint32_t random = 0x1b1b2026U;
    size_t checks = 0;
    for (size_t ci = 0; ci < sizeof(counts) / sizeof(counts[0]); ++ci) {
        for (size_t offset = 0; offset < 16U; ++offset) {
            for (size_t li = 0; li < sizeof(lengths) / sizeof(lengths[0]); ++li) {
                if (!checkOneCase(counts[ci], offset, lengths[li], random, checks)) return false;
            }
        }
    }
    vl::applyMaskPlanesReference(nullptr, nullptr, nullptr, 0, 0, 0);
    vl::applyMaskPlanesFast(nullptr, nullptr, nullptr, 0, 0, 0);
    uint16_t invalid_guard = 0xbeefU;
    const uint16_t invalid_base = 0x1234U;
    const uint8_t one_mask = 1U;
    const uint8_t *one_plane[] = {&one_mask};
    vl::applyMaskPlanesFast(&invalid_base, &invalid_guard, one_plane, 0, 1, 3);
    if (invalid_guard != 0xbeefU) {
        std::cerr << "FAIL,invalid-layer-count-mutated\n";
        return false;
    }
    std::cout << "PASS,random-offsets,layers=1|2|4|8,offsets=0..15"
              << ",lengths=1|3|7|8|9|15|17|31|32|33|257,pixels_checked=" << checks
              << ",guards=ok,aliases=exact\n";
    return true;
}

bool checkFullFrames() {
    const int counts[] = {1, 2, 4, 8};
    const size_t pixels = 320U * 240U;
    std::vector<uint8_t> masks[vl::kMaskMaxLayers];
    uint8_t *mutable_planes[vl::kMaskMaxLayers] = {0};
    const uint8_t *planes[vl::kMaskMaxLayers] = {0};
    for (int layer = 0; layer < vl::kMaskMaxLayers; ++layer) {
        masks[layer].resize(vl::kMaskFrameBytes);
        mutable_planes[layer] = masks[layer].data();
        planes[layer] = mutable_planes[layer];
    }
    vl::fillMaskPlanes(mutable_planes, 8, 17U);

    std::vector<uint16_t> base(pixels), reference(pixels), fast(pixels);
    uint32_t random = 0xf00d55aaU;
    for (size_t i = 0; i < pixels; ++i) base[i] = static_cast<uint16_t>(nextRandom(random));

    size_t checked = 0;
    for (size_t ci = 0; ci < sizeof(counts) / sizeof(counts[0]); ++ci) {
        const int layers = counts[ci];
        vl::applyMaskPlanesReference(base.data(), reference.data(), planes, 0, pixels, layers);
        vl::applyMaskPlanesFast(base.data(), fast.data(), planes, 0, pixels, layers);
        for (size_t i = 0; i < pixels; ++i) {
            uint16_t expected = base[i];
            for (int layer = 0; layer < layers; ++layer) {
                if (readBit(planes[layer], i) != 0U) expected = oraclePixel(expected, static_cast<unsigned>(layer));
            }
            if (reference[i] != expected) return fail("full-reference", layers, 0, i, expected, reference[i]);
            if (fast[i] != expected) return fail("full-fast", layers, 0, i, expected, fast[i]);
            ++checked;
        }
        std::cout << "PASS,full-frame,layers=" << layers << ",pixels=" << pixels << ",oracle=exact\n";
    }
    std::cout << "PASS,full-frame-total,pixels_checked=" << checked << '\n';
    return true;
}

} // namespace

int main() {
    std::cout << "MASK_CHECK,frame=320x240,bpp=1,bit_order=lsb-first,operations=invert|halfshade|tint|green-xor\n";
    if (!checkFill()) return 1;
    if (!checkHandVectors()) return 1;
    if (!checkRandomOffsets()) return 1;
    if (!checkFullFrames()) return 1;
    std::cout << "PASS,all-mask-checks\n";
    return 0;
}
