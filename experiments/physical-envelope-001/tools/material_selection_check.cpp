#include "../src/material_frame_selection.h"

#include <assert.h>
#include <stdio.h>

int main() {
    uint32_t mask = 0;
    assert(vl::parseMaterialFrameSelection("", &mask) && mask == 0x00ffffffU);
    assert(vl::parseMaterialFrameSelection(" \t ", &mask) && mask == 0x00ffffffU);
    assert(vl::parseMaterialFrameSelection("Ice MERCURY lava led", &mask));
    assert(mask == ((1U << vl::kMaterialIce) | (1U << vl::kMaterialMercury) |
                    (1U << vl::kMaterialLava) | (1U << vl::kMaterialLed)));
    assert(vl::parseMaterialFrameSelection("\tcharged-metal wet-stone\t", &mask));
    assert(mask == ((1U << vl::kMaterialChargedMetal) | (1U << vl::kMaterialWetStone)));
    const char* rejected[] = {"ice ice", "ICE ice", "ice mercuryx", "ice,lava",
                             "all", "unknown", "abcdefghijklmnopqrstuvwxyz0123456789"};
    for (unsigned i = 0; i < sizeof(rejected) / sizeof(rejected[0]); ++i) {
        mask = 0x5a5a5a5aU;
        assert(!vl::parseMaterialFrameSelection(rejected[i], &mask));
        assert(mask == 0x5a5a5a5aU);
    }
    assert(!vl::parseMaterialFrameSelection(nullptr, &mask));
    assert(!vl::parseMaterialFrameSelection("ice", nullptr));
    for (unsigned i = 0; i < vl::kMaterialFxCount; ++i) {
        assert(vl::parseMaterialFrameSelection(vl::materialFxName(i), &mask));
        assert(mask == (1U << i));
    }
    puts("PASS material selection: all-24 default, selected effects, atomic refusal");
}
