#include "retro29_art_pack.h"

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

struct Tile { int x, y, w, h; };

void render(Frame* frame, unsigned scene, uint32_t tick) {
    frame->resize(static_cast<size_t>(kWidth) * kHeight);
    vl::renderRetro29ArtPack(frame->data(), 0, 0, kWidth, kHeight, tick, scene);
}

void renderTiled(Frame* frame, unsigned scene, uint32_t tick) {
    frame->assign(static_cast<size_t>(kWidth) * kHeight, 0U);
    for (int y = 0; y < kHeight; y += kTileRows) {
        vl::renderRetro29ArtPack(frame->data() + static_cast<size_t>(y) * kWidth,
                                 0, y, kWidth, kTileRows, tick, scene);
    }
}

unsigned countColors(const Frame& frame) {
    std::array<uint8_t, 65536> seen{};
    unsigned count = 0;
    for (uint16_t pixel : frame) {
        if (seen[pixel] == 0U) { seen[pixel] = 1U; ++count; }
    }
    return count;
}

uint32_t countChanged(const Frame& a, const Frame& b) {
    uint32_t count = 0;
    for (size_t i = 0; i < a.size(); ++i) count += static_cast<uint32_t>(a[i] != b[i]);
    return count;
}

uint32_t hashFrame(const Frame& frame) {
    uint32_t hash = 2166136261U;
    for (uint16_t pixel : frame) {
        hash = (hash ^ static_cast<uint8_t>(pixel)) * 16777619U;
        hash = (hash ^ static_cast<uint8_t>(pixel >> 8U)) * 16777619U;
    }
    return hash;
}

bool partialTileMatches(const Frame& full, unsigned scene, uint32_t tick, Tile tile) {
    Frame partial(static_cast<size_t>(tile.w) * tile.h);
    vl::renderRetro29ArtPack(partial.data(), tile.x, tile.y, tile.w, tile.h, tick, scene);
    for (int row = 0; row < tile.h; ++row) {
        for (int col = 0; col < tile.w; ++col) {
            const size_t local = static_cast<size_t>(row) * tile.w + col;
            const size_t source = static_cast<size_t>(tile.y + row) * kWidth + tile.x + col;
            if (partial[local] != full[source]) return false;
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
    const std::filesystem::path output = argc > 1 ? argv[1] : ".work/retro29_art_pack_preview";
    std::filesystem::create_directories(output);
    unsigned failures = 0;
    Frame first, replay, next, tiled;
    std::set<std::string> uniqueNames;
    std::set<Frame> uniqueFrames;
    constexpr Tile partialTiles[] = {
        {13, 9, 47, 29}, {297, 227, 23, 13}, {37, 51, 109, 73},
        {17, 0, 303, 7}, {319, 239, 1, 1}, {0, 0, 1, 1}, {123, 87, 1, 1}
    };

    const bool countOkay = vl::retro29ArtPackCount() == vl::kRetro29ArtPackCount &&
                           vl::retro29ArtPackCount() == 512U;
    failures += countOkay ? 0U : 1U;
    for (unsigned scene = 0; scene < vl::retro29ArtPackCount(); ++scene) {
        render(&first, scene, 17U);
        render(&replay, scene, 17U);
        render(&next, scene, 29U);
        renderTiled(&tiled, scene, 17U);

        const char* name = vl::retro29ArtPackName(scene);
        const bool named = name && std::string(name) != "unknown";
        const bool uniqueName = named && uniqueNames.insert(name).second;
        const bool repeatable = first == replay;
        const bool uniqueFrame = uniqueFrames.insert(first).second;
        const bool animated = countChanged(first, next) > 0U;
        const bool palette = countColors(first) >= 4U;
        const bool tiledExactly = first == tiled;
        bool partialExactly = true;
        for (const Tile tile : partialTiles) {
            partialExactly = partialTileMatches(first, scene, 17U, tile) && partialExactly;
        }
        const bool metadata = vl::retro29ArtPackTargetFps(scene) == 29U;
        const uint32_t hash = hashFrame(first);
        const std::string filename = std::string("retro29-") +
                                     (scene < 10U ? "0" : "") + std::to_string(scene) +
                                     "-" + (name ? name : "unknown") + ".ppm";
        const bool saved = writePpm(output / filename, first);

        const bool okay = named && uniqueName && repeatable && uniqueFrame && animated &&
                          palette && tiledExactly && partialExactly && metadata && saved;
        failures += okay ? 0U : 1U;
        std::cout << "SCENE,id=" << scene << ",target_fps=29,name=" << (name ? name : "null")
                  << ",hash=" << std::hex << hash << std::dec
                  << ",changed_tick_pixels=" << countChanged(first, next)
                  << ",colors=" << countColors(first)
                  << ",unique_name=" << uniqueName << ",unique_frame=" << uniqueFrame
                  << ",repeat=" << repeatable << ",tiled=" << tiledExactly
                  << ",partial_tiles=" << partialExactly << ",animated=" << animated
                  << ",metadata=" << metadata << ",preview=" << saved
                  << ",result=" << (okay ? "PASS" : "FAIL") << '\n';
    }

    std::array<uint16_t, 16> guard{};
    guard.fill(0xa55aU);
    const auto invalidCalls = [&guard]() {
        vl::renderRetro29ArtPack(guard.data(), 0, 0, 4, 4, 17U, vl::kRetro29ArtPackCount);
        vl::renderRetro29ArtPack(guard.data(), -1, 0, 4, 4, 17U, 0U);
        vl::renderRetro29ArtPack(guard.data(), 320, 0, 1, 1, 17U, 0U);
        vl::renderRetro29ArtPack(guard.data(), 0, 240, 1, 1, 17U, 0U);
        vl::renderRetro29ArtPack(guard.data(), 0, 0, 0, 1, 17U, 0U);
        vl::renderRetro29ArtPack(guard.data(), 0, 0, 1, 0, 17U, 0U);
        vl::renderRetro29ArtPack(guard.data(), 0, 0, 321, 1, 17U, 0U);
        vl::renderRetro29ArtPack(guard.data(), 0, 0, 1, 241, 17U, 0U);
        vl::renderRetro29ArtPack(guard.data(), std::numeric_limits<int>::max(), 0, 1, 1, 17U, 0U);
        vl::renderRetro29ArtPack(guard.data(), 0, std::numeric_limits<int>::min(), 1, 1, 17U, 0U);
        vl::renderRetro29ArtPack(nullptr, 0, 0, 1, 1, 17U, 0U);
    };
    invalidCalls();
    bool untouched = true;
    for (uint16_t pixel : guard) untouched = untouched && pixel == 0xa55aU;
    failures += untouched ? 0U : 1U;

    std::cout << (failures ? "RETRO29_ART_PACK_CHECK FAIL" : "RETRO29_ART_PACK_CHECK PASS")
              << " scenes=" << vl::retro29ArtPackCount() << " failures=" << failures
              << " count=" << countOkay << " invalid_guard=" << untouched << '\n';
    return failures ? 1 : 0;
}
