#include "retro26_pack.h"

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
    vl::renderRetro26Pack(tile.data(), x, y, w, h, tick, scene);
    for (int row = 0; row < h; ++row) {
        const auto actual = tile.begin() + static_cast<size_t>(row) * w;
        const auto expected = full.begin() + static_cast<size_t>(y + row) * kWidth + x;
        if (!std::equal(actual, actual + w, expected)) return false;
    }
    return true;
}

uint8_t expand5(unsigned v) { return static_cast<uint8_t>((v << 3) | (v >> 2)); }
uint8_t expand6(unsigned v) { return static_cast<uint8_t>((v << 2) | (v >> 4)); }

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

}  // namespace

int main(int argc, char** argv) {
    const std::filesystem::path output = argc > 1 ? argv[1] : ".work/retro26_pack_preview";
    std::filesystem::create_directories(output);

    Frame full(kWidth * kHeight), replay(kWidth * kHeight), next(kWidth * kHeight);
    Frame tiled(kWidth * kHeight);
    std::set<uint32_t> hashes;
    std::set<std::string> names;
    unsigned failures = 0;

    for (unsigned scene = 0; scene < vl::kRetro26PackCount; ++scene) {
        const char* name = vl::retro26PackName(scene);
        vl::renderRetro26Pack(full.data(), 0, 0, kWidth, kHeight, 17, scene);
        vl::renderRetro26Pack(replay.data(), 0, 0, kWidth, kHeight, 17, scene);
        vl::renderRetro26Pack(next.data(), 0, 0, kWidth, kHeight, 18, scene);
        std::fill(tiled.begin(), tiled.end(), 0);
        for (int y = 0; y < kHeight; y += kTileRows)
            vl::renderRetro26Pack(tiled.data() + y * kWidth, 0, y, kWidth, kTileRows, 17, scene);

        const uint32_t hash = hashFrame(full);
        const uint32_t changed = countChanges(full, next);
        const unsigned colors = countColors(full);
        const bool uniqueHash = hashes.insert(hash).second;
        const bool partialA = regionMatches(full, scene, 17, 7, 13, 101, 57);
        const bool partialB = regionMatches(full, scene, 17, 313, 238, 7, 2);
        const bool partialC = regionMatches(full, scene, 17, 319, 237, 1, 3);
        const bool partialD = regionMatches(full, scene, 17, 123, 97, 1, 1);
        const bool partialTiles = partialA && partialB && partialC && partialD;
        const bool good = name && std::string(name) != "unknown" &&
            names.insert(name).second && vl::retro26PackTargetFps(scene) == 26 &&
            full == replay && full == tiled && partialTiles && changed != 0 && colors >= 4 &&
            uniqueHash && writePpm(output / (std::string(name) + ".ppm"), full);
        if (!good) ++failures;
        std::cout << "SCENE,id=" << scene << ",target_fps="
                  << static_cast<unsigned>(vl::retro26PackTargetFps(scene))
                  << ",name=" << (name ? name : "null") << ",hash=" << std::hex << hash
                  << std::dec << ",changed=" << changed << ",colors=" << colors
                  << ",repeat=" << (full == replay) << ",tiled=" << (full == tiled)
                  << ",partial_tiles=" << partialTiles << "[" << partialA << partialB
                  << partialC << partialD << "]"
                  << ",unique=" << uniqueHash << ",result="
                  << (good ? "PASS" : "FAIL") << '\n';
    }

    Frame sentinel(kWidth * kHeight, 0xa55aU);
    const Frame before = sentinel;
    vl::renderRetro26Pack(sentinel.data(), -1, 0, 1, 1, 17, 0);
    vl::renderRetro26Pack(sentinel.data(), 0, 0, 321, 1, 17, 0);
    vl::renderRetro26Pack(sentinel.data(), 0, 0, 320, 241, 17, 0);
    vl::renderRetro26Pack(sentinel.data(), 319, 0, 2, 1, 17, 0);
    vl::renderRetro26Pack(sentinel.data(), 0, 239, 1, 2, 17, 0);
    vl::renderRetro26Pack(sentinel.data(), 320, 0, 1, 1, 17, 0);
    vl::renderRetro26Pack(sentinel.data(), 0, 240, 1, 1, 17, 0);
    vl::renderRetro26Pack(sentinel.data(), 0, 0, 0, 1, 17, 0);
    vl::renderRetro26Pack(sentinel.data(), 0, 0, 320, 240, 17, 36);
    const bool bounds = sentinel == before &&
        std::string(vl::retro26PackName(36)) == "unknown" &&
        vl::retro26PackTargetFps(36) == 0;
    if (!bounds) ++failures;
    std::cout << "BOUNDS,result=" << (bounds ? "PASS" : "FAIL") << '\n';
    std::cout << (failures ? "RETRO26_CHECK FAIL" : "RETRO26_CHECK PASS")
              << " scenes=" << vl::kRetro26PackCount << " failures=" << failures << '\n';
    return failures ? 1 : 0;
}
