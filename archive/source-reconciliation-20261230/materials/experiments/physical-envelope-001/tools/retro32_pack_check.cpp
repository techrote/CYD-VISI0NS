#include "retro32_pack.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <set>
#include <string>
#include <vector>

namespace {
constexpr int kWidth = 320;
constexpr int kHeight = 240;
constexpr int kTileRows = 4;
using Frame = std::vector<uint16_t>;

void render(Frame* frame, unsigned scene, uint32_t tick) {
    frame->resize(kWidth * kHeight);
    vl::renderRetro32Pack(frame->data(), 0, 0, kWidth, kHeight, tick, scene);
}

void renderTiled(Frame* frame, unsigned scene, uint32_t tick) {
    frame->assign(kWidth * kHeight, 0);
    for (int y = 0; y < kHeight; y += kTileRows)
        vl::renderRetro32Pack(frame->data() + y * kWidth, 0, y, kWidth, kTileRows, tick, scene);
}

unsigned countColors(const Frame& frame) {
    std::array<uint8_t, 65536> seen{};
    unsigned count = 0;
    for (uint16_t pixel : frame) {
        if (!seen[pixel]) { seen[pixel] = 1; ++count; }
    }
    return count;
}

uint32_t changedPixels(const Frame& a, const Frame& b) {
    uint32_t changed = 0;
    for (size_t i = 0; i < a.size(); ++i) changed += a[i] != b[i];
    return changed;
}

uint32_t hashFrame(const Frame& frame) {
    uint32_t hash = 2166136261U;
    for (uint16_t pixel : frame) {
        hash = (hash ^ static_cast<uint8_t>(pixel)) * 16777619U;
        hash = (hash ^ static_cast<uint8_t>(pixel >> 8U)) * 16777619U;
    }
    return hash;
}

struct Tile { int x, y, w, h; };

bool partialTileMatches(const Frame& full, unsigned scene, uint32_t tick, Tile tile) {
    std::vector<uint16_t> pixels(static_cast<size_t>(tile.w) * tile.h, 0);
    vl::renderRetro32Pack(pixels.data(), tile.x, tile.y, tile.w, tile.h, tick, scene);
    for (int row = 0; row < tile.h; ++row) {
        for (int col = 0; col < tile.w; ++col) {
            if (pixels[static_cast<size_t>(row) * tile.w + col] !=
                full[static_cast<size_t>(tile.y + row) * kWidth + tile.x + col]) return false;
        }
    }
    return true;
}

uint8_t expand5(unsigned value) { return static_cast<uint8_t>((value << 3U) | (value >> 2U)); }
uint8_t expand6(unsigned value) { return static_cast<uint8_t>((value << 2U) | (value >> 4U)); }

bool writePpm(const std::filesystem::path& path, const Frame& frame) {
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;
    out << "P6\n" << kWidth << " " << kHeight << "\n255\n";
    for (uint16_t pixel : frame) {
        const char rgb[3] = {
            static_cast<char>(expand5((pixel >> 11U) & 31U)),
            static_cast<char>(expand6((pixel >> 5U) & 63U)),
            static_cast<char>(expand5(pixel & 31U))
        };
        out.write(rgb, sizeof(rgb));
    }
    return static_cast<bool>(out);
}
}  // namespace

int main(int argc, char** argv) {
    const std::filesystem::path output = argc > 1 ? argv[1] : ".work/retro32_pack_preview";
    std::filesystem::create_directories(output);
    unsigned failures = 0;
    Frame first, replay, next, tiled;
    std::set<std::string> names;
    std::set<uint32_t> hashes;
    constexpr Tile kPartialTiles[] = {
        {3, 5, 37, 19}, {307, 219, 13, 21}, {301, 233, 19, 7},
        {317, 237, 3, 3}, {319, 239, 1, 1}, {0, 0, 1, 1}
    };
    for (unsigned scene = 0; scene < vl::kRetro32PackCount; ++scene) {
        render(&first, scene, 17);
        render(&replay, scene, 17);
        render(&next, scene, 18);
        renderTiled(&tiled, scene, 17);
        const uint32_t changes = changedPixels(first, next);
        const uint32_t hash = hashFrame(first);
        const unsigned colors = countColors(first);
        const bool same = first == replay;
        const bool tiles = first == tiled;
        bool partial_tiles = true;
        for (const Tile tile : kPartialTiles)
            partial_tiles = partialTileMatches(first, scene, 17, tile) && partial_tiles;
        const bool animated = changes > 0;
        const bool palette = colors >= 4;
        const char* scene_name = vl::retro32PackName(scene);
        const bool named = scene_name && std::string(scene_name) != "unknown";
        const bool unique_name = named && names.insert(scene_name).second;
        const bool unique_frame = hashes.insert(hash).second;
        const bool metadata = named && vl::retro32PackTargetFps(scene) == 32U;
        const bool saved = writePpm(output / (std::string("retro32-") +
            (scene < 10 ? "0" : "") + std::to_string(scene) + "-" +
            (scene_name ? scene_name : "unknown") + ".ppm"), first);
        const bool okay = same && unique_frame && unique_name && tiles && partial_tiles &&
                          animated && palette && metadata && saved;
        failures += okay ? 0U : 1U;
        std::cout << "SCENE,id=" << scene << ",target_fps=32,name=" << (scene_name ? scene_name : "null")
                  << ",hash=" << std::hex << hash << std::dec
                  << ",changed_tick_pixels=" << changes << ",colors=" << colors
                  << ",repeat=" << same << ",unique_name=" << unique_name
                  << ",unique_hash=" << unique_frame << ",tiled=" << tiles
                  << ",partial_tiles=" << partial_tiles << ",animated=" << animated
                  << ",metadata=" << metadata << ",preview=" << saved
                  << ",result=" << (okay ? "PASS" : "FAIL") << '\n';
    }

    std::array<uint16_t, 16> guard{};
    guard.fill(0xa55aU);
    const auto invalid_calls = [&guard]() {
        vl::renderRetro32Pack(guard.data(), 0, 0, 4, 4, 17, vl::kRetro32PackCount);
        vl::renderRetro32Pack(guard.data(), -1, 0, 4, 4, 17, 0);
        vl::renderRetro32Pack(guard.data(), 320, 0, 1, 1, 17, 0);
        vl::renderRetro32Pack(guard.data(), 0, 240, 1, 1, 17, 0);
        vl::renderRetro32Pack(guard.data(), 0, 0, 0, 1, 17, 0);
        vl::renderRetro32Pack(guard.data(), 0, 0, 1, 0, 17, 0);
        vl::renderRetro32Pack(guard.data(), 0, 0, 321, 1, 17, 0);
        vl::renderRetro32Pack(guard.data(), 0, 0, 1, 241, 17, 0);
        vl::renderRetro32Pack(guard.data(), std::numeric_limits<int>::max(), 0, 1, 1, 17, 0);
        vl::renderRetro32Pack(guard.data(), 0, std::numeric_limits<int>::max(), 1, 1, 17, 0);
        vl::renderRetro32Pack(nullptr, 0, 0, 1, 1, 17, 0);
    };
    invalid_calls();
    const bool invalid_safe = std::all_of(guard.begin(), guard.end(),
                                         [](uint16_t pixel) { return pixel == 0xa55aU; });
    failures += invalid_safe ? 0U : 1U;
    std::cout << "INVALID_INPUTS,result=" << (invalid_safe ? "PASS" : "FAIL") << '\n';
    std::cout << "TARGET_CAVEAT,design_target_fps=32,spi_hz=40000000,ideal_frame_wire_us=30720,available_margin_before_overhead_us=530,physical_qualification=required\n";
    std::cout << (failures ? "RETRO32_PACK_CHECK FAIL" : "RETRO32_PACK_CHECK PASS")
              << " scenes=" << vl::kRetro32PackCount << " failures=" << failures << '\n';
    return failures ? 1 : 0;
}
