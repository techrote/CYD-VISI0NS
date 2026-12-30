#include "retro30_art_pack.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <string>
#include <vector>

namespace {
constexpr int kWidth = 320;
constexpr int kHeight = 240;
constexpr int kStrip = 4;
using Frame = std::vector<uint16_t>;

uint32_t hashFrame(const Frame& frame) {
    uint32_t hash = 2166136261U;
    for (uint16_t pixel : frame) {
        hash = (hash ^ static_cast<uint8_t>(pixel)) * 16777619U;
        hash = (hash ^ static_cast<uint8_t>(pixel >> 8U)) * 16777619U;
    }
    return hash;
}

unsigned countColors(const Frame& frame) {
    std::array<uint8_t, 65536> seen{};
    unsigned count = 0;
    for (uint16_t pixel : frame) {
        if (!seen[pixel]) { seen[pixel] = 1; ++count; }
    }
    return count;
}

uint32_t countChanges(const Frame& a, const Frame& b) {
    uint32_t changed = 0;
    for (size_t i = 0; i < a.size(); ++i) changed += a[i] != b[i];
    return changed;
}

bool regionMatches(const Frame& full, unsigned scene, uint32_t tick,
                   int x, int y, int w, int h) {
    Frame tile(static_cast<size_t>(w) * static_cast<size_t>(h), 0);
    vl::renderRetro30ArtPack(tile.data(), x, y, w, h, tick, scene);
    for (int row = 0; row < h; ++row) {
        const auto got = tile.begin() + static_cast<size_t>(row) * w;
        const auto want = full.begin() + static_cast<size_t>(y + row) * kWidth + x;
        if (!std::equal(got, got + w, want)) return false;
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
    const std::filesystem::path output = argc > 1 ? argv[1] : ".work/retro30_art_preview";
    std::filesystem::create_directories(output);

    const unsigned sceneCount = vl::retro30ArtPackCount();
    Frame full(kWidth * kHeight), replay(kWidth * kHeight), next(kWidth * kHeight);
    Frame tiled(kWidth * kHeight);
    std::set<std::string> names;
    std::set<uint32_t> hashes;
    unsigned failures = 0;

    for (unsigned scene = 0; scene < sceneCount; ++scene) {
        const char* name = vl::retro30ArtPackName(scene);
        vl::renderRetro30ArtPack(full.data(), 0, 0, kWidth, kHeight, 17, scene);
        vl::renderRetro30ArtPack(replay.data(), 0, 0, kWidth, kHeight, 17, scene);
        vl::renderRetro30ArtPack(next.data(), 0, 0, kWidth, kHeight, 18, scene);
        std::fill(tiled.begin(), tiled.end(), 0);
        for (int y = 0; y < kHeight; y += kStrip) {
            vl::renderRetro30ArtPack(tiled.data() + y * kWidth,
                                     0, y, kWidth, kStrip, 17, scene);
        }

        const bool partialA = regionMatches(full, scene, 17, 11, 13, 103, 71);
        const bool partialB = regionMatches(full, scene, 17, 301, 229, 19, 11);
        const bool partialC = regionMatches(full, scene, 17, 319, 237, 1, 3);
        const bool partialD = regionMatches(full, scene, 17, 127, 91, 1, 1);
        const bool partial = partialA && partialB && partialC && partialD;
        const char* rawName = name ? name : "null";
        const bool goodName = name && std::string(name) != "unknown" && names.insert(name).second;
        const uint32_t hash = hashFrame(full);
        const bool uniqueHash = hashes.insert(hash).second;
        const unsigned colors = countColors(full);
        const uint32_t changed = countChanges(full, next);
        const bool good = goodName && uniqueHash &&
            vl::retro30ArtPackTargetFps(scene) == 30U && full == replay && full == tiled &&
            partial && changed > 0 && colors >= 8 &&
            writePpm(output / (std::string(rawName) + ".ppm"), full);
        if (!good) ++failures;

        std::cout << "SCENE,id=" << scene << ",name=" << rawName
                  << ",target_fps=" << static_cast<unsigned>(vl::retro30ArtPackTargetFps(scene))
                  << ",hash=" << std::hex << hash << std::dec
                  << ",colors=" << colors << ",changed=" << changed
                  << ",repeat=" << (full == replay) << ",row4=" << (full == tiled)
                  << ",partials=" << partial << '[' << partialA << partialB
                  << partialC << partialD << ']' << ",unique=" << uniqueHash
                  << ",result=" << (good ? "PASS" : "FAIL") << '\n';
    }

    Frame sentinel(kWidth * kHeight, 0xa55aU);
    const Frame before = sentinel;
    vl::renderRetro30ArtPack(sentinel.data(), -1, 0, 1, 1, 17, 0);
    vl::renderRetro30ArtPack(sentinel.data(), 0, 0, 321, 1, 17, 0);
    vl::renderRetro30ArtPack(sentinel.data(), 0, 0, 320, 241, 17, 0);
    vl::renderRetro30ArtPack(sentinel.data(), 319, 0, 2, 1, 17, 0);
    vl::renderRetro30ArtPack(sentinel.data(), 0, 239, 1, 2, 17, 0);
    vl::renderRetro30ArtPack(sentinel.data(), 320, 0, 1, 1, 17, 0);
    vl::renderRetro30ArtPack(sentinel.data(), 0, 240, 1, 1, 17, 0);
    vl::renderRetro30ArtPack(sentinel.data(), 0, 0, 0, 1, 17, 0);
    vl::renderRetro30ArtPack(sentinel.data(), 0, 0, 320, 240, 17, sceneCount);
    const bool bounds = sentinel == before &&
        std::string(vl::retro30ArtPackName(sceneCount)) == "unknown" &&
        vl::retro30ArtPackTargetFps(sceneCount) == 0U;
    if (!bounds) ++failures;
    std::cout << "BOUNDS,result=" << (bounds ? "PASS" : "FAIL") << '\n';
    std::cout << "RETRO30_ART_CHECK " << (failures ? "FAIL" : "PASS")
              << " scenes=" << sceneCount << " failures=" << failures << '\n';
    return failures ? 1 : 0;
}
