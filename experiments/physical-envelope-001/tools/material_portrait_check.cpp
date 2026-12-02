#include "../src/material_thermal.h"
#include "../src/material_vapour.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
const int kWidth = 240;
const int kHeight = 320;
const size_t kPixels = static_cast<size_t>(kWidth) * kHeight;

void require(bool okay, const char* message) {
    if (!okay) throw std::runtime_error(message);
}

void render(uint16_t* dst, int x, int y, int width, int rows,
            unsigned scene, uint32_t tick) {
    if (scene == 0U) vl::renderThermalFirePortrait(dst, x, y, width, rows, tick);
    else vl::renderVapourFxPortrait(dst, x, y, width, rows, tick, scene - 1U);
}

uint32_t hash(const std::vector<uint16_t>& pixels) {
    uint32_t value = 2166136261U;
    for (uint16_t pixel : pixels) {
        value = (value ^ static_cast<uint8_t>(pixel)) * 16777619U;
        value = (value ^ static_cast<uint8_t>(pixel >> 8)) * 16777619U;
    }
    return value;
}

void writeRaw(const std::string& path, const std::vector<uint16_t>& pixels) {
    std::ofstream out(path.c_str(), std::ios::binary);
    require(out.good(), "cannot open portrait reference output");
    for (uint16_t pixel : pixels) {
        const char bytes[] = {static_cast<char>(pixel),
                              static_cast<char>(pixel >> 8)};
        out.write(bytes, sizeof(bytes));
    }
    require(out.good(), "portrait reference output failed");
}

bool fullFrameEqual(const std::vector<uint16_t>& a,
                    const std::vector<uint16_t>& b) {
    return a == b;
}

bool tiledEqual(const std::vector<uint16_t>& full, unsigned scene,
                uint32_t tick, int stripRows) {
    std::vector<uint16_t> tiled(kPixels, 0xdeadU);
    for (int y = 0; y < kHeight; y += stripRows) {
        const int rows = std::min(stripRows, kHeight - y);
        render(tiled.data() + static_cast<size_t>(y) * kWidth,
               0, y, kWidth, rows, scene, tick);
    }
    return fullFrameEqual(full, tiled);
}

bool cropEqual(const std::vector<uint16_t>& full, unsigned scene,
               uint32_t tick, int x, int y, int width, int rows) {
    std::vector<uint16_t> crop(static_cast<size_t>(width) * rows, 0xbeefU);
    render(crop.data(), x, y, width, rows, scene, tick);
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < width; ++col) {
            if (crop[static_cast<size_t>(row) * width + col] !=
                full[static_cast<size_t>(y + row) * kWidth + x + col]) return false;
        }
    }
    return true;
}

void checkFullscreenNoPan(unsigned effect) {
    std::vector<uint16_t> first(kPixels), replay(kPixels), next(kPixels);
    vl::renderVapourFxPortraitFullscreenNoPan(first.data(), 0, 0, kWidth,
                                               kHeight, 17U, effect);
    vl::renderVapourFxPortraitFullscreenNoPan(replay.data(), 0, 0, kWidth,
                                               kHeight, 17U, effect);
    vl::renderVapourFxPortraitFullscreenNoPan(next.data(), 0, 0, kWidth,
                                               kHeight, 18U, effect);
    require(first == replay, "fixed-field portrait replay changed");
    size_t changed = 0;
    for (size_t i = 0; i < kPixels; ++i) changed += first[i] != next[i];
    require(changed > kPixels / 100 && changed < kPixels * 95 / 100,
            "fixed-camera portrait field must deform over time without a blank-frame transition");
    std::vector<uint16_t> tiled(kPixels);
    for (int y = 0; y < kHeight; y += 8) {
        const int rows = std::min(8, kHeight - y);
        vl::renderVapourFxPortraitFullscreenNoPan(
            tiled.data() + static_cast<size_t>(y) * kWidth, 0, y, kWidth,
            rows, 17U, effect);
    }
    require(first == tiled, "fixed-field portrait tile assembly changed");
    std::printf("VAPOUR_NO_PAN_CHECK,effect=%s,tick=17,changed_tick_pixels=%u,hash=%08x\n",
                effect == 0U ? "smoke" : "steam",
                static_cast<unsigned>(changed), hash(first));
}

bool invalidCallsPreserve(unsigned scene) {
    uint16_t guard = 0xa55aU;
    render(&guard, -1, 0, 1, 1, scene, 17U);
    if (guard != 0xa55aU) return false;
    render(&guard, kWidth, 0, 1, 1, scene, 17U);
    render(&guard, 0, kHeight, 1, 1, scene, 17U);
    render(&guard, kWidth - 1, 0, 2, 1, scene, 17U);
    render(&guard, 0, kHeight - 1, 1, 2, scene, 17U);
    render(&guard, 0, 0, 0, 1, scene, 17U);
    render(&guard, 0, 0, 1, 0, scene, 17U);
    render(nullptr, 0, 0, 1, 1, scene, 17U);
    return guard == 0xa55aU;
}

void checkLandscapeRestoration(const std::vector<uint16_t>& landscape,
                               unsigned scene) {
    std::vector<uint16_t> actual(320U * 240U);
    if (scene == 0U) {
        vl::renderThermalFirePortrait(actual.data(), 0, 0, 240, 320, 18U);
        vl::renderThermalFx(actual.data(), 0, 0, 320, 240, 17U, 0U);
    } else {
        vl::renderVapourFxPortrait(actual.data(), 0, 0, 240, 320, 18U, scene - 1U);
        vl::renderVapourFx(actual.data(), 0, 0, 320, 240, 17U, scene - 1U);
    }
    require(actual == landscape, "portrait-to-landscape cache restoration changed reference");
}
}  // namespace

int main(int argc, char** argv) {
    try {
        const char* names[] = {"fire", "smoke", "steam"};
        std::vector<uint16_t> frame(kPixels), replay(kPixels), landscape(320U * 240U);
        const uint32_t ticks[] = {0U, 17U, 18U, 255U, 0xffffffffU};
        const uint32_t expected[3][5] = {
            {0xda1331abU, 0x185a2e02U, 0xf964e2baU, 0x6d1115aeU, 0x3bc771e4U},
            {0x0da63d42U, 0xab05705aU, 0x9dd46269U, 0xa263933bU, 0x92da7cebU},
            {0xd75a80fcU, 0xe10308e5U, 0x802b8935U, 0xbf61a821U, 0x1f05fcc5U}};
        for (unsigned scene = 0; scene < 3; ++scene) {
            for (size_t t = 0; t < sizeof(ticks) / sizeof(ticks[0]); ++t) {
                const uint32_t tick = ticks[t];
                render(frame.data(), 0, 0, kWidth, kHeight, scene, tick);
                render(replay.data(), 0, 0, kWidth, kHeight, scene, tick);
                require(fullFrameEqual(frame, replay), "portrait replay changed");
                require(hash(frame) == expected[scene][t], "portrait oracle hash mismatch");
                for (int rows : {4, 8, 16, 7, 31})
                    require(tiledEqual(frame, scene, tick, rows), "portrait strip assembly changed");
                require(cropEqual(frame, scene, tick, 0, 0, 1, 1), "top-left crop mismatch");
                require(cropEqual(frame, scene, tick, 239, 0, 1, 1), "top-right crop mismatch");
                require(cropEqual(frame, scene, tick, 0, 319, 1, 1), "bottom-left crop mismatch");
                require(cropEqual(frame, scene, tick, 239, 319, 1, 1), "bottom-right crop mismatch");
                require(cropEqual(frame, scene, tick, 37, 41, 129, 177), "portrait interior crop mismatch");
                require(invalidCallsPreserve(scene), "invalid portrait bounds changed destination");
                std::printf("PORTRAIT_HASH,scene=%s,tick=%u,fnv32=%08x\n",
                            names[scene], tick, hash(frame));
            }
            render(frame.data(), 0, 0, kWidth, kHeight, scene, 0U);
            const std::vector<uint16_t> initial = frame;
            render(frame.data(), 0, 0, kWidth, kHeight, scene, 18U);
            require(frame != initial, "portrait animation did not change");
            if (scene == 0U) {
                vl::renderThermalFx(landscape.data(), 0, 0, 320, 240, 17U, 0U);
                require(hash(landscape) == 0x4d7cb600U, "landscape fire oracle changed");
            } else {
                vl::renderVapourFx(landscape.data(), 0, 0, 320, 240, 17U, scene - 1U);
                require(hash(landscape) == (scene == 1U ? 0xffda810bU : 0x42308b82U),
                        "landscape vapour oracle changed");
            }
            checkLandscapeRestoration(landscape, scene);
            std::printf("PORTRAIT_STATE,scene=%s,field_payload_bytes=%u\n", names[scene],
                        scene == 0U ? 9882U : 38962U);
        }

        checkFullscreenNoPan(0U);
        checkFullscreenNoPan(1U);

        render(frame.data(), 0, 0, kWidth, kHeight, 0U, 17U);
        if (argc == 3 && std::string(argv[1]) == "--preview") {
            for (unsigned scene = 0; scene < 3; ++scene) {
                render(frame.data(), 0, 0, kWidth, kHeight, scene, 17U);
                writeRaw(std::string(argv[2]) + "/" + names[scene] + "-t017.rgb565le", frame);
            }
        } else {
            require(argc == 1, "usage: material_portrait_check [--preview existing-directory]");
        }
        std::puts("PORTRAIT_CHECK PASS");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "PORTRAIT_CHECK FAIL,%s\n", error.what());
        return 1;
    }
}
