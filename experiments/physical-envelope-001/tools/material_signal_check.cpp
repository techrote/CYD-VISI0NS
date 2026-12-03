#include "../src/material_signal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

namespace {

const uint32_t kExpectedHashes[vl::kSignalFxCount] = {
    0x31319bdbu, 0x7caa5717u, 0xe77dd9fbu, 0x1311fdf5u,
    0x4257661cu, 0x6eee1a57u, 0xf8c3d1d8u, 0x0079c2ecu};

uint32_t fnvRgb565(const std::vector<uint16_t>& pixels) {
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < pixels.size(); ++i) {
        hash = (hash ^ static_cast<uint8_t>(pixels[i])) * 16777619u;
        hash = (hash ^ static_cast<uint8_t>(pixels[i] >> 8)) * 16777619u;
    }
    return hash;
}

bool equalPixels(const std::vector<uint16_t>& a,
                 const std::vector<uint16_t>& b) {
    return a.size() == b.size() &&
           memcmp(a.data(), b.data(), a.size() * sizeof(uint16_t)) == 0;
}

bool writePpm(const char* prefix, const char* name,
              const std::vector<uint16_t>& pixels) {
    char path[512];
    const int length = snprintf(path, sizeof(path), "%s-%s.ppm", prefix, name);
    if (length < 0 || static_cast<size_t>(length) >= sizeof(path)) return false;
    FILE* file = fopen(path, "wb");
    if (!file) return false;
    fprintf(file, "P6\n320 240\n255\n");
    bool okay = true;
    for (size_t i = 0; i < pixels.size() && okay; ++i) {
        const uint16_t p = pixels[i];
        const uint8_t rgb[3] = {
            static_cast<uint8_t>(((p >> 11) & 31u) * 255u / 31u),
            static_cast<uint8_t>(((p >> 5) & 63u) * 255u / 63u),
            static_cast<uint8_t>((p & 31u) * 255u / 31u)};
        okay = fwrite(rgb, 1, sizeof(rgb), file) == sizeof(rgb);
    }
    if (fclose(file) != 0) okay = false;
    return okay;
}

bool check(bool condition, const char* name, unsigned effect) {
    if (condition) return true;
    fprintf(stderr, "FAIL effect=%u check=%s\n", effect, name);
    return false;
}

}  // namespace

int main(int argc, char** argv) {
    using namespace vl;
    const char* previewPrefix = 0;
    uint32_t previewTick = 17;
    if ((argc == 3 || argc == 4) && strcmp(argv[1], "--preview") == 0) {
        previewPrefix = argv[2];
        if (argc == 4) previewTick = static_cast<uint32_t>(strtoul(argv[3], 0, 10));
    } else if (argc != 1) {
        fprintf(stderr, "usage: material_signal_check [--preview <path-prefix> [tick]]\n");
        return 2;
    }
    bool okay = true;
    std::vector<uint16_t> full(kSignalFxWidth * kSignalFxHeight, 0);
    std::vector<uint16_t> replay(full.size(), 0);
    std::vector<uint16_t> tiled(full.size(), 0);
    std::vector<uint32_t> hashes(kSignalFxCount, 0);

    printf("SIGNALCHECK begin width=%d height=%d effects=%u state=%lu\n",
           kSignalFxWidth, kSignalFxHeight, kSignalFxCount,
           static_cast<unsigned long>(signalFxStateBytes()));
    okay &= check(signalFxStateBytes() == 9891u, "state-bytes", 0);
    okay &= check(signalFxName(kSignalFxCount) != 0 &&
                  strcmp(signalFxName(kSignalFxCount), "unknown") == 0,
                  "invalid-name", kSignalFxCount);

    for (unsigned effect = 0; effect < kSignalFxCount; ++effect) {
        renderSignalFx(full.data(), 0, 0, kSignalFxWidth, kSignalFxHeight, 17, effect);
        hashes[effect] = fnvRgb565(full);
        printf("SIGNALHASH effect=%s tick=17 fnv1a=%08x bytes=%u\n",
               signalFxName(effect), hashes[effect],
               static_cast<unsigned>(full.size() * sizeof(uint16_t)));
        if (previewPrefix) {
            const std::vector<uint16_t>* preview = &full;
            if (previewTick != 17u) {
                renderSignalFx(replay.data(), 0, 0, kSignalFxWidth, kSignalFxHeight,
                               previewTick, effect);
                preview = &replay;
            }
            if (!writePpm(previewPrefix, signalFxName(effect), *preview)) {
                fprintf(stderr, "FAIL preview-write effect=%u\n", effect);
                okay = false;
            }
        }
        okay &= check(hashes[effect] == kExpectedHashes[effect], "frozen-hash", effect);

        renderSignalFx(replay.data(), 0, 0, kSignalFxWidth, kSignalFxHeight, 17, effect);
        okay &= check(equalPixels(full, replay), "deterministic-replay", effect);

        renderSignalFx(tiled.data(), 0, 0, kSignalFxWidth, kSignalFxHeight, 18, effect);
        const uint32_t nextHash = fnvRgb565(tiled);
        okay &= check(nextHash != hashes[effect], "time-changes-image", effect);

        renderSignalFx(tiled.data(), 0, 0, kSignalFxWidth, 0, 17, effect);
        for (int y = 0; y < kSignalFxHeight; y += 13) {
            const int rows = (y + 13 <= kSignalFxHeight) ? 13 : kSignalFxHeight - y;
            renderSignalFx(tiled.data() + y * kSignalFxWidth, 0, y,
                           kSignalFxWidth, rows, 17, effect);
        }
        okay &= check(equalPixels(full, tiled), "13-row-strip-equivalence", effect);

        const int cropX = 73, cropY = 41, cropW = 119, cropH = 87;
        std::vector<uint16_t> crop(cropW * cropH, 0);
        renderSignalFx(crop.data(), cropX, cropY, cropW, cropH, 17, effect);
        bool cropMatches = true;
        for (int y = 0; y < cropH && cropMatches; ++y)
            cropMatches = memcmp(crop.data() + y * cropW,
                                 full.data() + (cropY + y) * kSignalFxWidth + cropX,
                                 cropW * sizeof(uint16_t)) == 0;
        okay &= check(cropMatches, "crop-equivalence", effect);

        const uint32_t maxTickHash = [&]() {
            renderSignalFx(replay.data(), 0, 0, kSignalFxWidth, kSignalFxHeight,
                           0xffffffffu, effect);
            return fnvRgb565(replay);
        }();
        okay &= check(maxTickHash != 0u, "max-tick-defined", effect);
        renderSignalFx(replay.data(), 0, 0, kSignalFxWidth, kSignalFxHeight,
                       17, effect);
        okay &= check(equalPixels(full, replay), "replay-after-phase-change", effect);
    }

    for (unsigned a = 0; a < kSignalFxCount; ++a)
        for (unsigned b = a + 1; b < kSignalFxCount; ++b)
            okay &= check(hashes[a] != hashes[b], "effects-distinct", a);

    uint16_t guarded[8] = {0x1111, 0x2222, 0x3333, 0x4444,
                           0x5555, 0x6666, 0x7777, 0x8888};
    renderSignalFx(guarded + 1, 5, 9, 3, 2, 37, 0);
    okay &= check(guarded[0] == 0x1111 && guarded[7] == 0x8888,
                  "write-guards", 0);
    renderSignalFx(guarded + 1, -1, 0, 3, 2, 37, 0);
    renderSignalFx(guarded + 1, 319, 0, 3, 2, 37, 0);
    renderSignalFx(guarded + 1, 0, 239, 3, 2, 37, 0);
    renderSignalFx(guarded + 1, 0, 0, 3, 2, 37, kSignalFxCount);
    renderSignalFx(guarded + 1, 0, 0, 3, 2, 37, 0xffffffffu);
    renderSignalFx(0, 0, 0, 3, 2, 37, 0);
    okay &= check(guarded[0] == 0x1111 && guarded[7] == 0x8888,
                  "invalid-input-no-write", 0);

    printf("SIGNALCHECK %s\n", okay ? "PASS" : "FAIL");
    return okay ? 0 : 1;
}
