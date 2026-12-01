#include "../src/material_dispatch.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <vector>

// Host-only attribution benchmark. These clocks do not measure ESP32 or SPI.
namespace {
uint64_t nanos(clockid_t clock) {
    timespec value;
    if (clock_gettime(clock, &value) != 0) { perror("clock_gettime"); exit(2); }
    return static_cast<uint64_t>(value.tv_sec) * 1000000000u + value.tv_nsec;
}
uint32_t hashFrame(const std::vector<uint16_t>& frame) {
    uint32_t hash = 2166136261u;
    for (uint16_t pixel : frame) {
        hash = (hash ^ static_cast<uint8_t>(pixel)) * 16777619u;
        hash = (hash ^ static_cast<uint8_t>(pixel >> 8)) * 16777619u;
    }
    return hash;
}
void raster(std::vector<uint16_t>& frame, uint32_t tick, unsigned effect) {
    for (int y = 0; y < 240; y += 16) {
        vl::renderMaterialFx(frame.data() + static_cast<size_t>(y) * 320,
                             0, y, 320, 16, tick, effect);
    }
}
unsigned positive(const char* value) {
    char* end = 0;
    const unsigned long n = strtoul(value, &end, 10);
    if (!value[0] || *end || n == 0 || n > 100000) exit(2);
    return static_cast<unsigned>(n);
}
}  // namespace

int main(int argc, char** argv) {
    if (argc != 5) {
        fprintf(stderr, "usage: material_kernel_benchmark label warmups samples repeats\n");
        return 2;
    }
    const unsigned warmups = positive(argv[2]);
    const unsigned samples = positive(argv[3]);
    const unsigned repeats = positive(argv[4]);
    const unsigned effects[] = {vl::kMaterialIce, vl::kMaterialMercury,
                                 vl::kMaterialLava, vl::kMaterialLed};
    std::vector<uint16_t> frame(320u * 240u);
    puts("label,effect,repeat,sample,tick,prepare_cpu_ns,raster_cpu_ns,total_cpu_ns,total_wall_ns,fnv32");
    for (unsigned repeat = 0; repeat < repeats; ++repeat) {
        for (unsigned effect : effects) {
            for (unsigned i = 0; i < warmups; ++i) {
                const uint32_t tick = 100000u + repeat * 4096u + i;
                vl::prepareMaterialFx(tick, effect);
                raster(frame, tick, effect);
            }
            for (unsigned i = 0; i < samples; ++i) {
                const uint32_t tick = 17u + i * 12u + repeat * 4096u;
                const uint64_t wall0 = nanos(CLOCK_MONOTONIC);
                const uint64_t cpu0 = nanos(CLOCK_PROCESS_CPUTIME_ID);
                vl::prepareMaterialFx(tick, effect);
                const uint64_t cpu1 = nanos(CLOCK_PROCESS_CPUTIME_ID);
                raster(frame, tick, effect);
                const uint64_t cpu2 = nanos(CLOCK_PROCESS_CPUTIME_ID);
                const uint64_t wall1 = nanos(CLOCK_MONOTONIC);
                printf("%s,%s,%u,%u,%u,%llu,%llu,%llu,%llu,%08x\n",
                       argv[1], vl::materialFxName(effect), repeat, i, tick,
                       static_cast<unsigned long long>(cpu1 - cpu0),
                       static_cast<unsigned long long>(cpu2 - cpu1),
                       static_cast<unsigned long long>(cpu2 - cpu0),
                       static_cast<unsigned long long>(wall1 - wall0), hashFrame(frame));
            }
        }
    }
}
