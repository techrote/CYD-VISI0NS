// Exact-output oracle and host timing proxy for the 140-scene retro catalog.
//
//   retro_oracle hashes                  # every scene, ticks 0..63, tile rows 4/16/1/7 + full frame
//   retro_oracle sweep [first] [count]   # every consecutive tick, every scene, 4-row tiles
//   retro_oracle bench [frames]          # per-scene host time per 4-row tile (proxy only)
//
// An optimized build must reproduce the baseline hashes/sweep byte-for-byte.
#include "retro_showcase_dispatch.h"

#include <chrono>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

namespace {
constexpr int kWidth = 320;
constexpr int kHeight = 240;

uint32_t fnv(const std::vector<uint16_t>& pixels) {
    uint32_t hash = 2166136261u;
    for (uint16_t p : pixels) {
        hash = (hash ^ static_cast<uint8_t>(p)) * 16777619u;
        hash = (hash ^ static_cast<uint8_t>(p >> 8)) * 16777619u;
    }
    return hash;
}

void renderTiles(std::vector<uint16_t>& frame, unsigned scene, uint32_t tick, int rows) {
    for (int y = 0; y < kHeight; y += rows) {
        const int h = kHeight - y < rows ? kHeight - y : rows;
        vl::renderRetroShowcase(frame.data() + static_cast<size_t>(y) * kWidth, 0, y, kWidth, h,
                                tick, scene);
    }
}

int hashes() {
    std::vector<uint16_t> frame(static_cast<size_t>(kWidth) * kHeight);
    static const int kRows[] = {4, 16, 1, 7, kHeight};
    printf("scene,tick,rows,fnv32\n");
    for (unsigned scene = 0; scene < vl::kRetroShowcaseCount; ++scene) {
        for (uint32_t tick = 0; tick < 64; ++tick) {
            for (int rows : kRows) {
                if (rows != 4 && tick % 16 != 3) continue;
                renderTiles(frame, scene, tick, rows);
                printf("%u,%u,%d,%08x\n", scene, tick, rows, fnv(frame));
            }
        }
        // Large and wrapping ticks.
        static const uint32_t kFar[] = {1000u, 65535u, 65536u, 1000003u, 0x7fffffffu, 0xfffffff0u};
        for (uint32_t tick : kFar) {
            renderTiles(frame, scene, tick, 4);
            printf("%u,%u,4,%08x\n", scene, tick, fnv(frame));
        }
    }
    return 0;
}

int sweep(int argc, char** argv) {
    const uint32_t first = argc > 2 ? static_cast<uint32_t>(strtoul(argv[2], 0, 0)) : 0u;
    const uint32_t count = argc > 3 ? static_cast<uint32_t>(strtoul(argv[3], 0, 0)) : 256u;
    std::vector<uint16_t> frame(static_cast<size_t>(kWidth) * kHeight);
    printf("scene,tick,fnv32\n");
    for (unsigned scene = 0; scene < vl::kRetroShowcaseCount; ++scene)
        for (uint32_t tick = first; tick < first + count; ++tick) {
            renderTiles(frame, scene, tick, 4);
            printf("%u,%u,%08x\n", scene, tick, fnv(frame));
        }
    return 0;
}

int bench(int argc, char** argv) {
    const int frames = argc > 2 ? atoi(argv[2]) : 8;
    std::vector<uint16_t> tile(static_cast<size_t>(kWidth) * 4);
    printf("scene,name,target_fps,frame_us_min,worst_tile_us_min\n");
    volatile uint16_t sink = 0;
    for (unsigned scene = 0; scene < vl::kRetroShowcaseCount; ++scene) {
        double best = 1e30, worstTile = 1e30;
        for (int rep = 0; rep < 5; ++rep) {
            double total = 0, worst = 0;
            for (int f = 0; f < frames; ++f) {
                for (int y = 0; y < kHeight; y += 4) {
                    const auto a = std::chrono::steady_clock::now();
                    vl::renderRetroShowcase(tile.data(), 0, y, kWidth, 4, static_cast<uint32_t>(f + 3), scene);
                    const auto b = std::chrono::steady_clock::now();
                    const double us = std::chrono::duration<double, std::micro>(b - a).count();
                    total += us;
                    if (us > worst) worst = us;
                    sink ^= tile[5];
                }
            }
            if (total / frames < best) best = total / frames;
            if (worst < worstTile) worstTile = worst;
        }
        const vl::RetroShowcaseInfo* info = vl::retroShowcaseInfo(scene);
        printf("%u,%s,%u,%.1f,%.2f\n", scene, info ? info->name : "?", info ? info->target_fps : 0u,
               best, worstTile);
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc >= 2 && strcmp(argv[1], "hashes") == 0) return hashes();
    if (argc >= 2 && strcmp(argv[1], "sweep") == 0) return sweep(argc, argv);
    if (argc >= 2 && strcmp(argv[1], "bench") == 0) return bench(argc, argv);
    fprintf(stderr, "usage: retro_oracle hashes | sweep [first] [count] | bench [frames]\n");
    return 2;
}
