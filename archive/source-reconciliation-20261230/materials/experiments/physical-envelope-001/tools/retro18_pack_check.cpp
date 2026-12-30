#include "retro18_pack.h"

#include <algorithm>
#include <array>
#include <climits>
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

void render(Frame* frame, unsigned scene, uint32_t tick) {
    frame->resize(static_cast<size_t>(kWidth) * kHeight);
    vl::renderRetro18Pack(frame->data(), 0, 0, kWidth, kHeight, tick, scene);
}

void renderTiled(Frame* frame, unsigned scene, uint32_t tick) {
    frame->assign(static_cast<size_t>(kWidth) * kHeight, 0);
    for (int y = 0; y < kHeight; y += kTileRows) {
        vl::renderRetro18Pack(frame->data() + static_cast<size_t>(y) * kWidth,
                              0, y, kWidth, kTileRows, tick, scene);
    }
}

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

bool tileMatches(const Frame& full, const Frame& tile,
                 int x, int y, int w, int h) {
    if (tile.size() != static_cast<size_t>(w) * static_cast<size_t>(h)) return false;
    for (int row = 0; row < h; ++row) {
        for (int col = 0; col < w; ++col) {
            if (tile[static_cast<size_t>(row) * w + col] !=
                full[static_cast<size_t>(y + row) * kWidth + x + col]) return false;
        }
    }
    return true;
}
}  // namespace

int main(int argc, char** argv) {
    const std::filesystem::path output = argc > 1 ? argv[1] : ".work/retro18_pack_host";
    std::filesystem::create_directories(output);
    unsigned failures = 0;
    Frame first, replay, next, tiled;
    std::set<std::string> names;
    std::vector<Frame> uniqueFrames;
    for (unsigned scene = 0; scene < vl::kRetro18PackCount; ++scene) {
        render(&first, scene, 17);
        render(&replay, scene, 17);
        render(&next, scene, 18);
        renderTiled(&tiled, scene, 17);
        const char* name = vl::retro18PackName(scene);
        const uint32_t changes = countChanges(first, next);
        const unsigned colors = countColors(first);
        const bool same = first == replay;
        const bool tiles = first == tiled;
        const bool animated = changes > 0;
        const bool palette = colors >= 4;
        const bool target = vl::retro18PackTargetFps(scene) == 18U;
        const bool uniqueName = name && std::string(name) != "unknown" && names.insert(name).second;
        const bool uniqueImage = std::find(uniqueFrames.begin(), uniqueFrames.end(), first) == uniqueFrames.end();
        if (uniqueImage) uniqueFrames.push_back(first);

        Frame offsetTile(47U * 29U), bottomRightTile(23U * 13U), cornerPixel(1U);
        vl::renderRetro18Pack(offsetTile.data(), 13, 9, 47, 29, 17, scene);
        vl::renderRetro18Pack(bottomRightTile.data(), 297, 227, 23, 13, 17, scene);
        vl::renderRetro18Pack(cornerPixel.data(), 319, 239, 1, 1, 17, scene);
        const bool partialX = tileMatches(first, offsetTile, 13, 9, 47, 29);
        const bool bottomRight = tileMatches(first, bottomRightTile, 297, 227, 23, 13);
        const bool corner = tileMatches(first, cornerPixel, 319, 239, 1, 1);

        const bool okay = uniqueName && uniqueImage && same && tiles && partialX &&
                          bottomRight && corner && animated && palette && target;
        failures += okay ? 0U : 1U;
        std::string filename = "retro18-";
        if (scene < 10U) filename += '0';
        filename += std::to_string(scene) + "-" + (name ? name : "unknown") + ".ppm";
        const bool saved = writePpm(output / filename, first);
        failures += saved ? 0U : 1U;
        std::cout << "SCENE,id=" << scene << ",target_fps=" << vl::retro18PackTargetFps(scene)
                  << ",name=" << (name ? name : "unknown")
                  << ",hash=" << std::hex << hashFrame(first) << std::dec
                  << ",changed_tick_pixels=" << changes << ",colors=" << colors
                  << ",unique_name=" << uniqueName << ",unique_image=" << uniqueImage
                  << ",repeat=" << same << ",tiled=" << tiles << ",partial_x=" << partialX
                  << ",bottom_right=" << bottomRight << ",corner=" << corner << ",animated=" << animated
                  << ",preview=" << saved << ",result=" << (okay && saved ? "PASS" : "FAIL") << '\n';
    }

    // Invalid scene/tile requests must leave caller storage untouched.
    std::array<uint16_t, 16> sentinel{};
    sentinel.fill(0x5a3cU);
    vl::renderRetro18Pack(sentinel.data(), 0, 0, 4, 4, 19, vl::kRetro18PackCount);
    vl::renderRetro18Pack(sentinel.data(), -1, 0, 4, 4, 19, 0);
    vl::renderRetro18Pack(sentinel.data(), 319, 0, 4, 4, 19, 0);
    vl::renderRetro18Pack(sentinel.data(), 0, 0, 321, 1, 19, 0);
    vl::renderRetro18Pack(sentinel.data(), 0, 0, 1, 241, 19, 0);
    vl::renderRetro18Pack(sentinel.data(), INT_MAX, 0, 1, 1, 19, 0);
    vl::renderRetro18Pack(sentinel.data(), 0, INT_MIN, 1, 1, 19, 0);
    for (uint16_t pixel : sentinel) failures += pixel == 0x5a3cU ? 0U : 1U;

    std::cout << (failures ? "RETRO18_PACK_CHECK FAIL" : "RETRO18_PACK_CHECK PASS")
              << " scenes=" << vl::kRetro18PackCount << " failures=" << failures << '\n';
    return failures ? 1 : 0;
}
