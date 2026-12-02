#include "retro_param_lab.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
#include <vector>

namespace {
constexpr int kWidth = 320;
constexpr int kHeight = 240;

uint32_t frameHash(const std::vector<uint16_t>& pixels) {
    uint32_t hash = 2166136261U;
    for (uint16_t pixel : pixels) {
        hash = (hash ^ static_cast<uint8_t>(pixel)) * 16777619U;
        hash = (hash ^ static_cast<uint8_t>(pixel >> 8)) * 16777619U;
    }
    return hash;
}

unsigned countColors(const std::vector<uint16_t>& pixels) {
    std::set<uint16_t> colors(pixels.begin(), pixels.end());
    return static_cast<unsigned>(colors.size());
}

bool same(const uint16_t* a, const uint16_t* b, size_t pixels) {
    return std::memcmp(a, b, pixels * sizeof(uint16_t)) == 0;
}

bool writePpm(const std::vector<uint16_t>& pixels, const char* path) {
    std::ofstream output(path, std::ios::binary);
    if (!output) return false;
    output << "P6\n" << kWidth << ' ' << kHeight << "\n255\n";
    for (uint16_t pixel : pixels) {
        const char rgb[3] = {
            static_cast<char>(((pixel >> 11) & 31U) * 255U / 31U),
            static_cast<char>(((pixel >> 5) & 63U) * 255U / 63U),
            static_cast<char>((pixel & 31U) * 255U / 31U),
        };
        output.write(rgb, sizeof(rgb));
    }
    return output.good();
}

bool checkTiles(const std::vector<uint16_t>& full, uint32_t tick,
                const vl::RetroParamLabParams& params) {
    for (int rows : {4, 8, 16}) {
        std::vector<uint16_t> tile(static_cast<size_t>(kWidth) * rows);
        for (int y = 0; y < kHeight; y += rows) {
            vl::renderRetroParamLab(tile.data(), 0, y, kWidth, rows, tick, params);
            if (!same(tile.data(), full.data() + static_cast<size_t>(y) * kWidth,
                      static_cast<size_t>(kWidth) * rows)) return false;
#if defined(VLAB_RETRO_PFX_PHASE_CACHE)
            vl::renderRetroParamLabCachedPhases(tile.data(), 0, y, kWidth, rows, tick, params);
            if (!same(tile.data(), full.data() + static_cast<size_t>(y) * kWidth,
                      static_cast<size_t>(kWidth) * rows)) return false;
#endif
#if defined(VLAB_RETRO_PFX_SPECIALIZED_BLEND)
            vl::renderRetroParamLabSpecializedBlend(tile.data(), 0, y, kWidth, rows, tick, params);
            if (!same(tile.data(), full.data() + static_cast<size_t>(y) * kWidth,
                      static_cast<size_t>(kWidth) * rows)) return false;
#endif
        }
    }
    std::vector<uint16_t> offset(37U * 9U);
    vl::renderRetroParamLab(offset.data(), 41, 73, 37, 9, tick, params);
    for (int y = 0; y < 9; ++y) {
        if (!same(offset.data() + static_cast<size_t>(y) * 37,
                  full.data() + static_cast<size_t>(73 + y) * kWidth + 41, 37)) return false;
    }
#if defined(VLAB_RETRO_PFX_PHASE_CACHE)
    vl::renderRetroParamLabCachedPhases(offset.data(), 41, 73, 37, 9, tick, params);
    for (int y = 0; y < 9; ++y) {
        if (!same(offset.data() + static_cast<size_t>(y) * 37,
                  full.data() + static_cast<size_t>(73 + y) * kWidth + 41, 37)) return false;
    }
#endif
#if defined(VLAB_RETRO_PFX_SPECIALIZED_BLEND)
    vl::renderRetroParamLabSpecializedBlend(offset.data(), 41, 73, 37, 9, tick, params);
    for (int y = 0; y < 9; ++y) {
        if (!same(offset.data() + static_cast<size_t>(y) * 37,
                  full.data() + static_cast<size_t>(73 + y) * kWidth + 41, 37)) return false;
    }
#endif
    return true;
}
}  // namespace

int main() {
    std::array<vl::RetroParamLabParams, 8> cases{};
    cases[0] = vl::retroParamLabDefaults();
    cases[1] = {16384, 1, 48, 128, 1, 0, 1};
    cases[2] = {32768, 2, 96, 256, 3, 1, 2};
    cases[3] = {49152, 3, 144, 384, 5, 2, 3};
    cases[4] = {12000, 4, 192, 512, 8, 3, 4};
    cases[5] = {22000, 0, 24, 64, 2, 0, 4};
    cases[6] = {42000, 8, 224, 1024, 6, 1, 1};
    cases[7] = {60000, 5, 80, 768, 4, 2, 2};

    std::set<uint32_t> outputs;
    for (size_t index = 0; index < cases.size(); ++index) {
        const auto& params = cases[index];
        std::vector<uint16_t> frame(static_cast<size_t>(kWidth) * kHeight);
        std::vector<uint16_t> replay(frame.size());
        std::vector<uint16_t> next(frame.size());
        vl::renderRetroParamLab(frame.data(), 0, 0, kWidth, kHeight, 17, params);
        vl::renderRetroParamLab(replay.data(), 0, 0, kWidth, kHeight, 17, params);
        if (frame != replay) {
            std::fprintf(stderr, "determinism failure at case %u\n", static_cast<unsigned>(index));
            return 1;
        }
#if defined(VLAB_RETRO_PFX_PHASE_CACHE)
        std::vector<uint16_t> cached(frame.size());
        vl::renderRetroParamLabCachedPhases(cached.data(), 0, 0, kWidth, kHeight, 17, params);
        if (frame != cached) {
            std::fprintf(stderr, "cached/reference mismatch at case %u\n", static_cast<unsigned>(index));
            return 1;
        }
#endif
#if defined(VLAB_RETRO_PFX_SPECIALIZED_BLEND)
        std::vector<uint16_t> specialized(frame.size());
        vl::renderRetroParamLabSpecializedBlend(specialized.data(), 0, 0, kWidth, kHeight, 17, params);
        if (frame != specialized) {
            std::fprintf(stderr, "specialized/reference mismatch at case %u\n", static_cast<unsigned>(index));
            return 1;
        }
#endif
        if (params.speed != 0) {
            vl::renderRetroParamLab(next.data(), 0, 0, kWidth, kHeight, 18, params);
            if (frame == next) {
                std::fprintf(stderr, "motion failure at case %u\n", static_cast<unsigned>(index));
                return 1;
            }
#if defined(VLAB_RETRO_PFX_PHASE_CACHE)
            vl::renderRetroParamLabCachedPhases(cached.data(), 0, 0, kWidth, kHeight, 18, params);
            if (next != cached) {
                std::fprintf(stderr, "next-frame cached/reference mismatch at case %u\n",
                             static_cast<unsigned>(index));
                return 1;
            }
#endif
#if defined(VLAB_RETRO_PFX_SPECIALIZED_BLEND)
            vl::renderRetroParamLabSpecializedBlend(specialized.data(), 0, 0, kWidth, kHeight, 18, params);
            if (next != specialized) {
                std::fprintf(stderr, "next-frame specialized/reference mismatch at case %u\n",
                             static_cast<unsigned>(index));
                return 1;
            }
#endif
        }
        if (countColors(frame) < 16 || !checkTiles(frame, 17, params)) {
            std::fprintf(stderr, "color/tile failure at case %u\n", static_cast<unsigned>(index));
            return 1;
        }
        const uint32_t hash = frameHash(frame);
        if (!outputs.insert(hash).second) {
            std::fprintf(stderr, "variant collision at case %u\n", static_cast<unsigned>(index));
            return 1;
        }
        std::printf("PFX_CHECK,index=%u,tuple=%08lx,hash=%08lx,colors=%u\n",
                    static_cast<unsigned>(index),
                    static_cast<unsigned long>(vl::retroParamLabTupleHash(params)),
                    static_cast<unsigned long>(hash), countColors(frame));
        if ((index == 0 && !writePpm(frame, ".work/param-control-rig/pfx-default.ppm")) ||
            (index == 4 && !writePpm(frame, ".work/param-control-rig/pfx-rich.ppm"))) {
            std::fprintf(stderr, "preview write failed for case %u\n", static_cast<unsigned>(index));
            return 1;
        }
    }
    const vl::RetroParamLabParams physical_baseline{0, 8, 128, 512, 1, 1, 1};
    std::vector<uint16_t> physical_reference(static_cast<size_t>(kWidth) * kHeight);
    vl::renderRetroParamLab(physical_reference.data(), 0, 0, kWidth, kHeight,
                            17, physical_baseline);
    constexpr uint32_t kPhysicalFrame17Hash = 0x5dae1f81U;
    if (frameHash(physical_reference) != kPhysicalFrame17Hash) {
        std::fprintf(stderr, "baseline source changed physical tick-17 RGB565 hash: %08lx\n",
                     static_cast<unsigned long>(frameHash(physical_reference)));
        return 1;
    }
#if defined(VLAB_RETRO_PFX_PHASE_CACHE)
    std::vector<uint16_t> physical_cached(physical_reference.size());
    vl::renderRetroParamLabCachedPhases(physical_cached.data(), 0, 0, kWidth, kHeight,
                                        17, physical_baseline);
    if (physical_cached != physical_reference) {
        std::fputs("cache differs from the physically captured tick-17 RGB565 baseline\n", stderr);
        return 1;
    }
#endif
#if defined(VLAB_RETRO_PFX_SPECIALIZED_BLEND)
    std::vector<uint16_t> physical_specialized(physical_reference.size());
    vl::renderRetroParamLabSpecializedBlend(physical_specialized.data(), 0, 0, kWidth, kHeight,
                                            17, physical_baseline);
    if (physical_specialized != physical_reference) {
        std::fputs("specialized kernel differs from the physically captured tick-17 RGB565 baseline\n", stderr);
        return 1;
    }
#endif
    std::printf("PFX_PHYSICAL_BASELINE,PASS,tick=17,hash=%08lx\n",
                static_cast<unsigned long>(frameHash(physical_reference)));
#if defined(VLAB_RETRO_PFX_PHASE_CACHE)
    constexpr int scales[] = {64, 256, 512, 768, 1024};
    unsigned checked = 0;
    for (int layers = 1; layers <= 8; ++layers) {
        for (int detail = 1; detail <= 4; ++detail) {
            for (int blend = 0; blend <= 3; ++blend) {
                const unsigned selector = static_cast<unsigned>(layers + detail + blend);
                const vl::RetroParamLabParams params{
                    static_cast<uint16_t>((layers * 8191 + detail * 1237 + blend * 4001) & 65535),
                    static_cast<uint8_t>(selector % 9),
                    static_cast<uint8_t>((layers * 37 + detail * 53 + blend * 71) & 255),
                    static_cast<uint16_t>(scales[selector % 5]),
                    static_cast<uint8_t>(layers),
                    static_cast<uint8_t>(blend),
                    static_cast<uint8_t>(detail),
                };
                const uint32_t tick = static_cast<uint32_t>(layers * 179 + detail * 73 + blend * 31);
                std::vector<uint16_t> reference(static_cast<size_t>(kWidth) * kHeight);
                std::vector<uint16_t> cached(reference.size());
                vl::renderRetroParamLab(reference.data(), 0, 0, kWidth, kHeight, tick, params);
                vl::renderRetroParamLabCachedPhases(cached.data(), 0, 0, kWidth, kHeight, tick, params);
                if (reference != cached) {
                    std::fprintf(stderr, "exhaustive cached/reference mismatch at layers=%d detail=%d blend=%d scale=%u\n",
                                 layers, detail, blend, static_cast<unsigned>(params.scale_q8));
                    return 1;
                }
                ++checked;
            }
        }
    }

    constexpr uint32_t boundary_ticks[] = {
        0x0fffffffU, 0x10000000U, 0x10000001U,
        0x1fffffffU, 0x20000000U,
        0xffffffefU, 0xfffffff0U, 0xfffffff1U,
    };
    unsigned boundary_checks = 0;
    for (uint16_t phase : {uint16_t{0}, uint16_t{65535}}) {
        const vl::RetroParamLabParams boundary_case{phase, 8, 255, 1024, 8, 2, 4};
        std::vector<uint16_t> boundary_reference(static_cast<size_t>(kWidth) * kHeight);
        std::vector<uint16_t> boundary_cached(boundary_reference.size());
        for (uint32_t tick : boundary_ticks) {
            vl::renderRetroParamLab(boundary_reference.data(), 0, 0, kWidth, kHeight,
                                    tick, boundary_case);
            vl::renderRetroParamLabCachedPhases(boundary_cached.data(), 0, 0, kWidth, kHeight,
                                                tick, boundary_case);
            if (boundary_reference != boundary_cached) {
                std::fprintf(stderr,
                             "cached/reference mismatch at phase-boundary tick=%08lx phase=%u\n",
                             static_cast<unsigned long>(tick), static_cast<unsigned>(phase));
                return 1;
            }
            ++boundary_checks;
        }
    }
    std::printf("PFX_CACHE_EQUIVALENCE,PASS,tuples=%u,scale_values=5,blends=4,boundary_checks=%u\n",
                checked, boundary_checks);
#endif
#if defined(VLAB_RETRO_PFX_SPECIALIZED_BLEND)
    constexpr int specialized_scales[] = {64, 256, 512, 768, 1024};
    unsigned specialized_checked = 0;
    for (int layers = 1; layers <= 8; ++layers) {
        for (int detail = 1; detail <= 4; ++detail) {
            for (int blend = 0; blend <= 3; ++blend) {
                const unsigned selector = static_cast<unsigned>(layers + detail + blend);
                const vl::RetroParamLabParams params{
                    static_cast<uint16_t>((layers * 8191 + detail * 1237 + blend * 4001) & 65535),
                    static_cast<uint8_t>(selector % 9),
                    static_cast<uint8_t>((layers * 37 + detail * 53 + blend * 71) & 255),
                    static_cast<uint16_t>(specialized_scales[selector % 5]),
                    static_cast<uint8_t>(layers),
                    static_cast<uint8_t>(blend),
                    static_cast<uint8_t>(detail),
                };
                const uint32_t tick = static_cast<uint32_t>(layers * 179 + detail * 73 + blend * 31);
                std::vector<uint16_t> reference(static_cast<size_t>(kWidth) * kHeight);
                std::vector<uint16_t> specialized(reference.size());
                vl::renderRetroParamLab(reference.data(), 0, 0, kWidth, kHeight, tick, params);
                vl::renderRetroParamLabSpecializedBlend(specialized.data(), 0, 0, kWidth, kHeight,
                                                        tick, params);
                if (reference != specialized) {
                    std::fprintf(stderr,
                                 "exhaustive specialized/reference mismatch at layers=%d detail=%d blend=%d scale=%u\n",
                                 layers, detail, blend, static_cast<unsigned>(params.scale_q8));
                    return 1;
                }
                ++specialized_checked;
            }
        }
    }

    constexpr uint32_t specialized_boundary_ticks[] = {
        0x0fffffffU, 0x10000000U, 0x10000001U,
        0x1fffffffU, 0x20000000U,
        0xffffffefU, 0xfffffff0U, 0xfffffff1U,
    };
    unsigned specialized_boundary_checks = 0;
    for (uint16_t phase : {uint16_t{0}, uint16_t{65535}}) {
        for (int blend = 0; blend <= 3; ++blend) {
            const vl::RetroParamLabParams boundary_case{phase, 8, 255, 1024, 8,
                                                        static_cast<uint8_t>(blend), 4};
            std::vector<uint16_t> boundary_reference(static_cast<size_t>(kWidth) * kHeight);
            std::vector<uint16_t> boundary_specialized(boundary_reference.size());
            for (uint32_t tick : specialized_boundary_ticks) {
                vl::renderRetroParamLab(boundary_reference.data(), 0, 0, kWidth, kHeight,
                                        tick, boundary_case);
                vl::renderRetroParamLabSpecializedBlend(boundary_specialized.data(), 0, 0,
                                                        kWidth, kHeight, tick, boundary_case);
                if (boundary_reference != boundary_specialized) {
                    std::fprintf(stderr,
                                 "specialized/reference mismatch at phase-boundary tick=%08lx phase=%u blend=%d\n",
                                 static_cast<unsigned long>(tick), static_cast<unsigned>(phase), blend);
                    return 1;
                }
                ++specialized_boundary_checks;
            }
        }
    }
    std::printf("PFX_SPECIALIZED_EQUIVALENCE,PASS,tuples=%u,scale_values=5,blends=4,boundary_checks=%u\n",
                specialized_checked, specialized_boundary_checks);
#endif
    std::puts("PFX_CHECK_RESULT,PASS,cases=8,native=320x240,tile_rows=4|8|16,offset_tile=37x9");
    return 0;
}
