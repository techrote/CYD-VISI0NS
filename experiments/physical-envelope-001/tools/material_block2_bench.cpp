#include "../src/material_block2.h"
#include "../src/material_dispatch.h"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <vector>

namespace {
using Clock = std::chrono::steady_clock;

double wallUs(Clock::time_point a, Clock::time_point b) {
    return std::chrono::duration<double, std::micro>(b - a).count();
}

double cpuUs(std::clock_t a, std::clock_t b) {
    return 1000000.0 * static_cast<double>(b - a) / CLOCKS_PER_SEC;
}

uint32_t fnv565(const std::vector<uint16_t>& frame) {
    uint32_t h = 2166136261u;
    for (uint16_t pixel : frame) {
        h = (h ^ static_cast<uint8_t>(pixel)) * 16777619u;
        h = (h ^ static_cast<uint8_t>(pixel >> 8)) * 16777619u;
    }
    return h;
}

}  // namespace

int main() {
    std::vector<uint16_t> frame(320 * 240);
    std::puts("effect,quality,rows,rep,sample,tick,prepare_wall_us,raster_wall_us,total_wall_us,prepare_process_cpu_us,raster_process_cpu_us,total_process_cpu_us,fnv32");
    // Fixed ticks and A-B / B-A / B-A / A-B cohort order. Each mode gets three
    // warmups and 40 measured frames per repetition; hashes are outside timing.
    const unsigned firstMode[] = {0, 1, 1, 0};
    for (unsigned rep = 0; rep < 4; ++rep) {
        for (unsigned effect : {unsigned(vl::kMaterialIce), unsigned(vl::kMaterialMercury), unsigned(vl::kMaterialLava)}) {
            for (int tileRows : {4, 8, 16}) {
                for (unsigned order = 0; order < 2; ++order) {
                    const bool block2 = (firstMode[rep] ^ order) != 0;
                    for (int sample = -3; sample < 40; ++sample) {
                        const uint32_t tick = 17u + static_cast<unsigned>(sample + 3) * 12u;
                        const auto a = Clock::now();
                        const auto ca = std::clock();
                        vl::prepareMaterialFx(tick, effect);
                        const auto cb = std::clock();
                        const auto b = Clock::now();
                        for (int y = 0; y < 240; y += tileRows) {
                            if (block2) {
                                if (!vl::renderMaterialBlock2(frame.data() + y * 320, 0, y, 320, tileRows, tick, effect)) return 1;
                            } else {
                                vl::renderMaterialFx(frame.data() + y * 320, 0, y, 320, tileRows, tick, effect);
                            }
                        }
                        const auto cc = std::clock();
                        const auto c = Clock::now();
                        if (sample >= 0) {
                            std::printf("%s,%s,%d,%u,%d,%u,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%08x\n",
                                        vl::materialFxName(effect), block2 ? "block2" : "full", tileRows, rep,
                                        sample, tick, wallUs(a,b), wallUs(b,c), wallUs(a,c),
                                        cpuUs(ca,cb), cpuUs(cb,cc), cpuUs(ca,cc), fnv565(frame));
                        }
                    }
                }
            }
        }
    }
    return 0;
}
