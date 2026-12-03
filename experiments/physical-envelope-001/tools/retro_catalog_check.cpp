#include "retro_showcase_dispatch.h"

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <numeric>
#include <set>
#include <string>
#include <vector>

namespace {
constexpr int kWidth = 320;
constexpr int kHeight = 240;
constexpr int kTileRows = 4;
using Frame = std::vector<uint16_t>;

uint32_t hashFrame(const Frame& frame) {
    uint32_t hash = 2166136261U;
    for (uint16_t pixel : frame) {
        hash = (hash ^ static_cast<uint8_t>(pixel)) * 16777619U;
        hash = (hash ^ static_cast<uint8_t>(pixel >> 8)) * 16777619U;
    }
    return hash;
}

void render(Frame* frame, unsigned scene, uint32_t tick) {
    frame->resize(static_cast<size_t>(kWidth) * kHeight);
    vl::renderRetroShowcase(frame->data(), 0, 0, kWidth, kHeight, tick, scene);
}

void renderRows4(Frame* frame, unsigned scene, uint32_t tick) {
    frame->assign(static_cast<size_t>(kWidth) * kHeight, 0);
    for (int y = 0; y < kHeight; y += kTileRows)
        vl::renderRetroShowcase(frame->data() + y * kWidth, 0, y, kWidth,
                                kTileRows, tick, scene);
}

bool partialMatches(const Frame& full, unsigned scene, uint32_t tick,
                    int x, int y, int w, int h) {
    Frame tile(static_cast<size_t>(w) * h);
    vl::renderRetroShowcase(tile.data(), x, y, w, h, tick, scene);
    for (int row = 0; row < h; ++row)
        for (int col = 0; col < w; ++col)
            if (tile[static_cast<size_t>(row) * w + col] !=
                full[static_cast<size_t>(y + row) * kWidth + x + col]) {
                std::cerr << "PARTIAL_MISMATCH scene=" << scene << " tile=" << x << ',' << y
                          << '+' << w << 'x' << h << " at=" << x + col << ',' << y + row
                          << " tile_pixel=" << tile[static_cast<size_t>(row) * w + col]
                          << " full_pixel=" << full[static_cast<size_t>(y + row) * kWidth + x + col]
                          << '\n';
                return false;
            }
    return true;
}

unsigned colorCount(const Frame& frame) {
    std::array<uint8_t, 65536> seen{};
    unsigned count = 0;
    for (uint16_t pixel : frame) {
        if (!seen[pixel]) { seen[pixel] = 1; ++count; }
    }
    return count;
}

uint8_t expand5(unsigned value) { return static_cast<uint8_t>((value << 3) | (value >> 2)); }
uint8_t expand6(unsigned value) { return static_cast<uint8_t>((value << 2) | (value >> 4)); }

bool writePpm(const std::filesystem::path& path, const Frame& frame) {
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

unsigned expectedTarget(unsigned scene) {
#if defined(VLAB_RETRO_HQ)
    if (scene >= vl::kRetroHq32First) return 32;
    if (scene >= vl::kRetroHq16First) return 16;
    if (scene >= vl::kRetroHq30First) return 30;
#endif
    if (scene < 16U) return 24;
    if (scene < 32U) return 30;
    if (scene < 68U) return 18;
    if (scene < 104U) return 26;
    return 32;
}

bool invalidInputsDoNotWrite() {
    std::array<uint16_t, 64> guard{};
    guard.fill(0xa55aU);
    const auto unchanged = [&guard]() {
        for (uint16_t pixel : guard) if (pixel != 0xa55aU) return false;
        return true;
    };
    vl::renderRetroShowcase(guard.data(), 0, 0, 8, 8, 17, vl::kRetroShowcaseCount);
    if (!unchanged()) return false;
    vl::renderRetroShowcase(guard.data(), -1, 0, 4, 4, 17, 0);
    if (!unchanged()) return false;
    vl::renderRetroShowcase(guard.data(), 319, 239, 2, 2, 17, 0);
    if (!unchanged()) return false;
    vl::renderRetroShowcase(guard.data(), 0, 0, 0, 8, 17, 0);
    return unchanged();
}
}  // namespace

int main(int argc, char** argv) {
    const std::filesystem::path output = argc > 1 ? argv[1] : ".work/retro_catalog_preview";
    std::filesystem::create_directories(output);
#if defined(VLAB_RETRO_HQ)
    constexpr unsigned kExpectedCount = 212U;
#else
    constexpr unsigned kExpectedCount = 140U;
#endif
    if (vl::kRetroShowcaseCount != kExpectedCount) {
        std::cerr << "RETRO_CATALOG_CHECK FAIL expected_count=" << kExpectedCount << " actual="
                  << vl::kRetroShowcaseCount << '\n';
        return 1;
    }

    unsigned failures = invalidInputsDoNotWrite() ? 0U : 1U;
    std::set<std::string> names;
    std::set<uint32_t> hashes;
    Frame full, replay, next, tiled;
    for (unsigned scene = 0; scene < vl::kRetroShowcaseCount; ++scene) {
        const auto* info = vl::retroShowcaseInfo(scene);
        render(&full, scene, 17);
        render(&replay, scene, 17);
        render(&next, scene, 18);
        renderRows4(&tiled, scene, 17);
        const uint32_t hash = hashFrame(full);
        const uint32_t changes = static_cast<uint32_t>(
            std::inner_product(full.begin(), full.end(), next.begin(), uint32_t{0},
                               std::plus<uint32_t>{}, std::not_equal_to<uint16_t>{}));
        const bool same = full == replay;
        const bool rows = full == tiled;
        const bool partial_a = partialMatches(full, scene, 17, 37, 29, 173, 11);
        const bool partial_b = partialMatches(full, scene, 17, 271, 217, 49, 23);
        const bool partial_c = partialMatches(full, scene, 17, 319, 239, 1, 1);
        const bool partial = partial_a && partial_b && partial_c;
        const bool animated = changes > 0U;
        const bool palette = colorCount(full) >= 4U;
        const bool unique_name = info && info->name && names.insert(info->name).second;
        const bool unique_hash = hashes.insert(hash).second;
        const bool metadata = info && info->target_fps == expectedTarget(scene) &&
                              vl::parseRetroShowcase(info->name) == static_cast<int>(scene);
        const std::string filename = "retro-" + std::string(scene < 10 ? "00" : scene < 100 ? "0" : "") +
            std::to_string(scene) + "-" + (info ? info->name : "unknown") + ".ppm";
        const bool saved = writePpm(output / filename, full);
        const bool okay = info && same && rows && partial && animated && palette &&
                          unique_name && unique_hash && metadata && saved;
        failures += okay ? 0U : 1U;
        std::cout << "SCENE,id=" << scene << ",target_fps=" << (info ? unsigned(info->target_fps) : 0U)
                  << ",name=" << (info ? info->name : "unknown")
                  << ",hash=" << std::hex << hash << std::dec
                  << ",changed_tick_pixels=" << changes << ",colors=" << colorCount(full)
                  << ",repeat=" << same << ",rows4=" << rows << ",partial=" << partial
                  << "(" << partial_a << partial_b << partial_c << ")"
                  << ",unique_name=" << unique_name << ",unique_hash=" << unique_hash
                  << ",metadata=" << metadata << ",preview=" << saved
                  << ",result=" << (okay ? "PASS" : "FAIL") << '\n';
    }
    std::cout << "RETRO_CATALOG_CHECK " << (failures ? "FAIL" : "PASS")
              << " scenes=" << vl::kRetroShowcaseCount << " failures=" << failures << '\n';
    return failures ? 1 : 0;
}
