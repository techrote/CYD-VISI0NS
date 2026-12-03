#include "../src/material_wires.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <vector>

namespace {

uint32_t hashFrame(const std::vector<uint16_t>& pixels) {
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < pixels.size(); ++i) {
        hash = (hash ^ (pixels[i] & 255u)) * 16777619u;
        hash = (hash ^ (pixels[i] >> 8)) * 16777619u;
    }
    return hash;
}

bool equalFrames(const std::vector<uint16_t>& a,
                 const std::vector<uint16_t>& b) {
    return a.size() == b.size() &&
           memcmp(a.data(), b.data(), a.size() * sizeof(uint16_t)) == 0;
}

bool check(bool condition, const char* name) {
    if (condition) return true;
    fprintf(stderr, "FAIL %s\n", name);
    return false;
}

}  // namespace

int main() {
    using namespace vl;
    bool ok = true;
    std::vector<uint16_t> frame(kWireFxWidth * kWireFxHeight, 0);
    std::vector<uint16_t> replay(frame.size(), 0);
    std::vector<uint16_t> tiled(frame.size(), 0xa55au);

    prepareWireFx(37);
    renderWireFx(frame.data(), 0, 0, kWireFxWidth, kWireFxHeight, 37);
    prepareWireFx(37);
    renderWireFx(replay.data(), 0, 0, kWireFxWidth, kWireFxHeight, 37);
    ok &= check(equalFrames(frame, replay), "replay");
    const uint32_t firstHash = hashFrame(frame);
    printf("WIRECHECK tick=37 fnv1a=%08x state_bytes=%lu\n",
           firstHash, static_cast<unsigned long>(wireFxStateBytes()));
    ok &= check(firstHash == 0x8b10759du, "frozen-frame-hash");

    renderWireFx(tiled.data(), 0, 0, kWireFxWidth, 80, 37);
    renderWireFx(tiled.data() + 80 * kWireFxWidth, 0, 80, kWireFxWidth, 80, 37);
    renderWireFx(tiled.data() + 160 * kWireFxWidth, 0, 160, kWireFxWidth, 80, 37);
    ok &= check(equalFrames(frame, tiled), "three-strip-equivalence");

    std::vector<uint16_t> crop(117 * 73, 0);
    renderWireFx(crop.data(), 91, 67, 117, 73, 37);
    bool cropMatches = true;
    for (int y = 0; y < 73 && cropMatches; ++y) {
        cropMatches = memcmp(crop.data() + y * 117,
                             frame.data() + (y + 67) * kWireFxWidth + 91,
                             117 * sizeof(uint16_t)) == 0;
    }
    ok &= check(cropMatches, "crop-equivalence");

    renderWireFx(frame.data(), 0, 0, kWireFxWidth, kWireFxHeight, 38);
    ok &= check(hashFrame(frame) != firstHash, "animated-time");

    uint16_t guarded[8] = {0x1111, 0x2222, 0x3333, 0x4444,
                           0x5555, 0x6666, 0x7777, 0x8888};
    renderWireFx(guarded + 1, 0, 0, 3, 2, 37);
    ok &= check(guarded[0] == 0x1111 && guarded[7] == 0x8888,
                "write-guards");
    renderWireFx(guarded + 1, -1, 0, 3, 2, 37);
    renderWireFx(guarded + 1, 319, 0, 3, 2, 37);
    renderWireFx(guarded + 1, 0, 239, 3, 2, 37);
    renderWireFx(0, 0, 0, 3, 2, 37);
    ok &= check(guarded[0] == 0x1111 && guarded[7] == 0x8888,
                "invalid-crop-no-write");

    printf("%s\n", ok ? "WIRECHECK PASS" : "WIRECHECK FAIL");
    return ok ? 0 : 1;
}
