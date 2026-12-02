// Exact-output oracle and host timing proxy for the 26-effect material packet.
//
//   material_oracle hashes  > hashes.csv   # every effect x 24 ticks, rows 16/4/7/1, portrait
//   material_oracle sweep [first] [count] # every consecutive tick, all effects
//   material_oracle bench [effect] [frames] # host-only timing proxy (not target evidence)
//
// The hashes mode is the gate for exact-output optimizations: an optimized build
// must reproduce the baseline CSV byte-for-byte. Tile heights 4/7/1 prove that
// output is independent of the DMA tile split used on the target (row 4 default).
#include "../src/material_dispatch.h"

#include <chrono>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

namespace {

uint32_t fnv(const std::vector<uint16_t>& pixels) {
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < pixels.size(); ++i) {
        hash = (hash ^ static_cast<uint8_t>(pixels[i])) * 16777619u;
        hash = (hash ^ static_cast<uint8_t>(pixels[i] >> 8)) * 16777619u;
    }
    return hash;
}

void renderFrame(std::vector<uint16_t>& frame, unsigned effect, uint32_t tick,
                 int tileRows, bool portrait) {
    const vl::MaterialViewport view = portrait ? vl::materialPortraitViewport()
                                               : vl::materialLandscapeViewport();
    if (!portrait) vl::prepareMaterialFx(tick, effect);
    for (int y = 0; y < view.height; y += tileRows) {
        const int rows = view.height - y < tileRows ? view.height - y : tileRows;
        uint16_t* tile = frame.data() + static_cast<size_t>(y) * view.width;
        if (portrait)
            vl::renderMaterialFxViewport(tile, 0, y, view.width, rows, tick, effect, view);
        else
            vl::renderMaterialFx(tile, 0, y, view.width, rows, tick, effect);
    }
}

int hashes() {
    std::vector<uint16_t> frame(320 * 240);
    static const int kRows[] = {16, 4, 7, 1};
    printf("effect,orientation,tick,rows,fnv32\n");
    for (unsigned effect = 0; effect < vl::kMaterialFxCount; ++effect) {
        for (unsigned sample = 0; sample < 24; ++sample) {
            const uint32_t tick = 17u + sample * 12u;
            for (int rows : kRows) {
                // Rows other than 16 are checked on a subset of ticks to bound runtime.
                if (rows != 16 && sample % 6 != 0) continue;
                renderFrame(frame, effect, tick, rows, false);
                printf("%s,landscape,%u,%d,%08x\n", vl::materialFxName(effect), tick, rows, fnv(frame));
            }
        }
        // Tick 18 is the MATERIALCHECK animation probe.
        renderFrame(frame, effect, 18, 4, false);
        printf("%s,landscape,18,4,%08x\n", vl::materialFxName(effect), fnv(frame));
    }
    for (unsigned effect = 0; effect < vl::kMaterialFxCount; ++effect) {
        if (!vl::materialFxSupportsPortrait(effect)) continue;
        for (unsigned sample = 0; sample < 24; ++sample) {
            const uint32_t tick = 17u + sample * 12u;
            for (int rows : kRows) {
                if (rows != 16 && sample % 6 != 0) continue;
                renderFrame(frame, effect, tick, rows, true);
                printf("%s,portrait,%u,%d,%08x\n", vl::materialFxName(effect), tick, rows, fnv(frame));
            }
        }
    }
    return 0;
}

// Every tick in [first, first + count) for every effect at 16-row tiles.
int sweep(int argc, char** argv) {
    const uint32_t first = argc > 2 ? static_cast<uint32_t>(strtoul(argv[2], 0, 0)) : 0u;
    const uint32_t count = argc > 3 ? static_cast<uint32_t>(strtoul(argv[3], 0, 0)) : 512u;
    std::vector<uint16_t> frame(320 * 240);
    const int only = argc > 4 ? vl::parseMaterialFx(argv[4]) : -1;
    printf("effect,tick,fnv32\n");
    for (unsigned effect = 0; effect < vl::kMaterialFxCount; ++effect) {
        if (only >= 0 && static_cast<unsigned>(only) != effect) continue;
        for (uint32_t tick = first; tick < first + count; ++tick) {
            renderFrame(frame, effect, tick, 16, false);
            printf("%s,%u,%08x\n", vl::materialFxName(effect), tick, fnv(frame));
        }
    }
    return 0;
}

int bench(int argc, char** argv) {
    const int only = argc > 2 ? vl::parseMaterialFx(argv[2]) : -1;
    const int frames = argc > 3 ? atoi(argv[3]) : 30;
    std::vector<uint16_t> tile(320 * 4);
    printf("effect,frames,prepare_us_per_frame,raster_us_per_frame\n");
    for (unsigned effect = 0; effect < vl::kMaterialFxCount; ++effect) {
        if (only >= 0 && static_cast<unsigned>(only) != effect) continue;
        // Per-frame minimum over seven repetitions suppresses host scheduling
        // noise. A different tick is prepared between repetitions so every
        // timed prepare recomputes its cache.
        double prep = 0, raster = 0;
        volatile uint16_t sink = 0;
        for (int f = 0; f < frames; ++f) {
            const uint32_t tick = 17u + static_cast<uint32_t>(f);
            double bestPrep = 1e30, bestRaster = 1e30;
            for (int rep = 0; rep < 7; ++rep) {
                vl::prepareMaterialFx(tick + 100000u, effect);
                const auto a = std::chrono::steady_clock::now();
                vl::prepareMaterialFx(tick, effect);
                const auto b = std::chrono::steady_clock::now();
                for (int y = 0; y < 240; y += 4) {
                    vl::renderMaterialFx(tile.data(), 0, y, 320, 4, tick, effect);
                    sink ^= tile[y];
                }
                const auto c = std::chrono::steady_clock::now();
                const double p = std::chrono::duration<double, std::micro>(b - a).count();
                const double r = std::chrono::duration<double, std::micro>(c - b).count();
                if (p < bestPrep) bestPrep = p;
                if (r < bestRaster) bestRaster = r;
            }
            prep += bestPrep;
            raster += bestRaster;
        }
        printf("%s,%d,%.1f,%.1f\n", vl::materialFxName(effect), frames, prep / frames, raster / frames);
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc >= 2 && strcmp(argv[1], "hashes") == 0) return hashes();
    if (argc >= 2 && strcmp(argv[1], "sweep") == 0) return sweep(argc, argv);
    if (argc >= 2 && strcmp(argv[1], "bench") == 0) return bench(argc, argv);
    fprintf(stderr, "usage: material_oracle hashes | bench [effect] [frames]\n");
    return 2;
}
