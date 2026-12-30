#include "retro_showcase_dispatch.h"

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {
constexpr int kWidth = 320;
constexpr int kHeight = 240;
constexpr int kTileRows = 4;
using Frame = std::vector<uint16_t>;

uint32_t hashFrame(const Frame &frame) {
    uint32_t hash = 2166136261U;
    for (uint16_t pixel : frame) {
        hash = (hash ^ static_cast<uint8_t>(pixel)) * 16777619U;
        hash = (hash ^ static_cast<uint8_t>(pixel >> 8)) * 16777619U;
    }
    return hash;
}

void render(Frame *out, unsigned scene, uint32_t tick) {
    out->resize(kWidth * kHeight);
    vl::renderRetroShowcase(out->data(), 0, 0, kWidth, kHeight, tick, scene);
}

void renderTiled(Frame *out, unsigned scene, uint32_t tick) {
    out->assign(kWidth * kHeight, 0);
    for (int y = 0; y < kHeight; y += kTileRows) {
        vl::renderRetroShowcase(out->data() + y * kWidth, 0, y, kWidth, kTileRows, tick, scene);
    }
}

unsigned countColors(const Frame &frame) {
    std::array<uint8_t, 65536> seen{};
    unsigned count = 0;
    for (uint16_t pixel : frame) {
        if (!seen[pixel]) { seen[pixel] = 1; ++count; }
    }
    return count;
}

uint32_t countChanges(const Frame &a, const Frame &b) {
    uint32_t changed = 0;
    for (size_t i = 0; i < a.size(); ++i) changed += a[i] != b[i];
    return changed;
}

uint8_t expand5(unsigned v) { return static_cast<uint8_t>((v << 3) | (v >> 2)); }
uint8_t expand6(unsigned v) { return static_cast<uint8_t>((v << 2) | (v >> 4)); }

bool writePpm(const std::filesystem::path &path, const Frame &frame) {
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;
    out << "P6\n" << kWidth << " " << kHeight << "\n255\n";
    for (uint16_t pixel : frame) {
        const char rgb[3] = {
            static_cast<char>(expand5((pixel >> 11) & 31U)),
            static_cast<char>(expand6((pixel >> 5) & 63U)),
            static_cast<char>(expand5(pixel & 31U))
        };
        out.write(rgb, sizeof(rgb));
    }
    return static_cast<bool>(out);
}
}  // namespace

int main(int argc, char **argv) {
    const std::filesystem::path output = argc > 1 ? argv[1] : "retro-showcase-native";
    std::filesystem::create_directories(output);
    unsigned failures = 0;
    Frame first, replay, next, tiled;
    for (unsigned scene = 0; scene < vl::kRetroShowcaseCount; ++scene) {
        render(&first, scene, 17);
        render(&replay, scene, 17);
        render(&next, scene, 18);
        renderTiled(&tiled, scene, 17);
        const auto *info = vl::retroShowcaseInfo(scene);
        const uint32_t changes = countChanges(first, next);
        const unsigned colors = countColors(first);
        const bool same = first == replay;
        const bool tiles = first == tiled;
        const bool animated = changes > 0;
        const bool palette = colors >= 4;
        const bool okay = info && same && tiles && animated && palette;
        failures += okay ? 0U : 1U;
        const std::string filename = "retro-" + (scene < 10 ? std::string("0") : std::string()) +
            std::to_string(scene) + "-" + (info ? info->name : "unknown") + ".ppm";
        const bool saved = writePpm(output / filename, first);
        failures += saved ? 0U : 1U;
        std::cout << "SCENE,id=" << scene << ",target_fps=" << unsigned(info ? info->target_fps : 0)
                  << ",name=" << (info ? info->name : "unknown")
                  << ",hash=" << std::hex << hashFrame(first) << std::dec
                  << ",changed_tick_pixels=" << changes << ",colors=" << colors
                  << ",repeat=" << same << ",tiled=" << tiles << ",animated=" << animated
                  << ",preview=" << saved << ",result=" << (okay && saved ? "PASS" : "FAIL") << '\n';
    }
    std::cout << (failures ? "RETRO_SHOWCASE_CHECK FAIL" : "RETRO_SHOWCASE_CHECK PASS")
              << " scenes=" << vl::kRetroShowcaseCount << " failures=" << failures << '\n';
    return failures ? 1 : 0;
}
