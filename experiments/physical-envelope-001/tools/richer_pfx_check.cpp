#include "retro_param_lab.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {
constexpr int W = 320, H = 240;
using Render = void (*)(uint16_t*, int, int, int, int, uint32_t, const vl::RetroParamLabParams&);

bool equal(const std::vector<uint16_t>& a, const std::vector<uint16_t>& b) {
    return a.size() == b.size() && std::memcmp(a.data(), b.data(), a.size() * sizeof(uint16_t)) == 0;
}

bool tileCheck(const vl::RetroParamLabParams& p, uint32_t tick) {
    std::vector<uint16_t> reference(W * H), tiled(W * H);
    vl::renderRetroParamLab(reference.data(), 0, 0, W, H, tick, p);
    for (int rows : {4, 8, 16}) {
        for (int y = 0; y < H; y += rows)
            vl::renderRetroParamLabRicherOptimized(tiled.data() + y * W, 0, y, W, rows, tick, p);
        if (!equal(reference, tiled)) return false;
    }
    std::vector<uint16_t> offset(37 * 9 + 2, 0x55AA);
    vl::renderRetroParamLabRicherOptimized(offset.data() + 1, 41, 73, 37, 9, tick, p);
    if (offset.front() != 0x55AA || offset.back() != 0x55AA) return false;
    for (int y = 0; y < 9; ++y)
        if (std::memcmp(offset.data() + 1 + y * 37, reference.data() + (73 + y) * W + 41,
                        37 * sizeof(uint16_t))) return false;
    return true;
}

double duration(Render render, const vl::RetroParamLabParams& p) {
    std::array<uint16_t, W * 16> pixels{};
    volatile uint16_t consumed = 0;
    const auto start = std::chrono::steady_clock::now();
    for (uint32_t tick = 0; tick < 48; ++tick) {
        for (int y = 0; y < H; y += 16) {
            render(pixels.data(), 0, y, W, 16, tick, p);
            consumed = pixels[(tick * 7919U) % pixels.size()];
        }
    }
    (void)consumed;
    return std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start).count() / 48.0;
}
} // namespace

int main() {
    std::vector<uint16_t> reference(W * H), optimized(W * H);
    unsigned full = 0, boundaries = 0, tilings = 0;
    for (unsigned shape = 0; shape < 2; ++shape) {
        for (uint8_t blend = 0; blend < 4; ++blend) {
            for (uint16_t scale : {64, 65, 255, 256, 512, 1023, 1024}) {
                for (uint32_t tick : {0U, 17U, 0x20000000U, 0xffffffffU}) {
                    const vl::RetroParamLabParams p{65535, 8, 255, scale,
                        static_cast<uint8_t>(shape ? 1 : 2), blend,
                        static_cast<uint8_t>(shape ? 2 : 1)};
                    vl::renderRetroParamLab(reference.data(), 0, 0, W, H, tick, p);
                    vl::renderRetroParamLabRicherOptimized(optimized.data(), 0, 0, W, H, tick, p);
                    if (!equal(reference, optimized)) {
                        std::printf("FAIL,shape=%u,blend=%u,scale=%u,tick=%lu\n", shape, blend, scale,
                                    static_cast<unsigned long>(tick));
                        return 1;
                    }
                    ++full;
                }
            }
            vl::RetroParamLabParams p{32768, 4, 128, 511,
                static_cast<uint8_t>(shape ? 1 : 2), blend,
                static_cast<uint8_t>(shape ? 2 : 1)};
            if (!tileCheck(p, 0xffffffffU)) return 2;
            ++tilings;
            for (uint16_t phase : {0, 1, 63, 64, 65, 32767, 32768, 65535}) {
                p.phase = phase;
                for (uint8_t speed : {0, 1, 8}) {
                    p.speed = speed;
                    std::array<uint16_t, 37 * 9> a{}, b{};
                    vl::renderRetroParamLab(a.data(), -7, -3, 37, 9, 0xffffffffU, p);
                    vl::renderRetroParamLabRicherOptimized(b.data(), -7, -3, 37, 9, 0xffffffffU, p);
                    if (a != b) return 3;
                    ++boundaries;
                }
            }
        }
    }
    // Non-specialized tuples, invalid parameter clamps, and no-op dimensions.
    for (auto p : {vl::RetroParamLabParams{0, 0, 0, 0, 0, 255, 0},
                   vl::RetroParamLabParams{65535, 255, 255, 65535, 255, 255, 255},
                   vl::RetroParamLabParams{256, 2, 10, 768, 3, 1, 2}}) {
        if (!tileCheck(p, 31)) return 4;
        ++tilings;
    }
    uint16_t sentinel = 0xCAFE;
    vl::renderRetroParamLabRicherOptimized(nullptr, 0, 0, 320, 16, 0, vl::retroParamLabDefaults());
    vl::renderRetroParamLabRicherOptimized(&sentinel, 0, 0, 0, 16, 0, vl::retroParamLabDefaults());
    if (sentinel != 0xCAFE) return 5;
    std::printf("RICHER_PFX_EQUIVALENCE,PASS,full_frames=%u,boundaries=%u,tilings=%u\n",
                full, boundaries, tilings);
    for (unsigned shape = 0; shape < 2; ++shape) {
        const vl::RetroParamLabParams p{0, 8, 128, 512,
            static_cast<uint8_t>(shape ? 1 : 2), 3, static_cast<uint8_t>(shape ? 2 : 1)};
        std::printf("HOST_ONLY,shape=%ux%u,generic_us=%.3f,richer_us=%.3f\n", p.layers, p.detail,
                    duration(vl::renderRetroParamLab, p), duration(vl::renderRetroParamLabRicherOptimized, p));
    }
    return 0;
}
