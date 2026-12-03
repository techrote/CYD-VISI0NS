#include "retro31_art_pack.h"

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
constexpr int kRows = 4;
using Frame = std::vector<uint16_t>;

void render(Frame* frame, unsigned scene, uint32_t tick) {
    frame->resize(static_cast<size_t>(kWidth) * kHeight);
    vl::renderRetro31ArtPack(frame->data(), 0, 0, kWidth, kHeight, tick, scene);
}

void renderRows4(Frame* frame, unsigned scene, uint32_t tick) {
    frame->assign(static_cast<size_t>(kWidth) * kHeight, 0U);
    for (int y = 0; y < kHeight; y += kRows)
        vl::renderRetro31ArtPack(frame->data() + static_cast<size_t>(y) * kWidth,
                                 0, y, kWidth, kRows, tick, scene);
}

uint32_t frameHash(const Frame& frame) {
    uint32_t hash = 2166136261U;
    for (const uint16_t pixel : frame) {
        hash = (hash ^ static_cast<uint8_t>(pixel)) * 16777619U;
        hash = (hash ^ static_cast<uint8_t>(pixel >> 8U)) * 16777619U;
    }
    return hash;
}

unsigned colorsIn(const Frame& frame) {
    std::array<uint8_t, 65536> seen{};
    unsigned count = 0;
    for (const uint16_t p : frame) {
        if (!seen[p]) { seen[p] = 1U; ++count; }
    }
    return count;
}

size_t changed(const Frame& a, const Frame& b) {
    size_t n = 0;
    for (size_t i = 0; i < a.size(); ++i) n += a[i] != b[i];
    return n;
}

struct Tile { int x, y, w, h; };

bool tileMatches(const Frame& full, unsigned scene, uint32_t tick, Tile tile) {
    Frame partial(static_cast<size_t>(tile.w) * tile.h, 0xa55aU);
    vl::renderRetro31ArtPack(partial.data(), tile.x, tile.y, tile.w, tile.h, tick, scene);
    for (int row = 0; row < tile.h; ++row) {
        for (int col = 0; col < tile.w; ++col) {
            if (partial[static_cast<size_t>(row) * tile.w + col] !=
                full[static_cast<size_t>(tile.y + row) * kWidth + tile.x + col]) return false;
        }
    }
    return true;
}

uint8_t expand5(unsigned v) { return static_cast<uint8_t>((v << 3U) | (v >> 2U)); }
uint8_t expand6(unsigned v) { return static_cast<uint8_t>((v << 2U) | (v >> 4U)); }

bool savePpm(const std::filesystem::path& file, const Frame& frame) {
    std::ofstream out(file, std::ios::binary);
    if (!out) return false;
    out << "P6\n" << kWidth << " " << kHeight << "\n255\n";
    for (const uint16_t p : frame) {
        const char rgb[3] = {
            static_cast<char>(expand5((p >> 11U) & 31U)),
            static_cast<char>(expand6((p >> 5U) & 63U)),
            static_cast<char>(expand5(p & 31U))
        };
        out.write(rgb, sizeof(rgb));
    }
    return static_cast<bool>(out);
}
}  // namespace

int main(int argc, char** argv) {
    const std::filesystem::path outDir = argc > 1 ? argv[1] : ".work/retro31_art_pack_preview";
    const bool writePreviews = argc < 3 || std::string(argv[2]) != "--no-previews";
    std::filesystem::create_directories(outDir);
    constexpr Tile tiles[] = {
        {3, 5, 37, 19}, {111, 97, 67, 31}, {307, 219, 13, 21},
        {301, 233, 19, 7}, {319, 239, 1, 1}, {0, 0, 1, 1},
        {0, 239, 320, 1}, {319, 0, 1, 240}, {0, 0, 320, 4}
    };
    Frame first, replay, next, tiled;
    std::set<std::string> names;
    std::set<uint32_t> hashes;
    unsigned failures = 0;

    if (vl::retro31ArtPackCount() != vl::kRetro31ArtPackCount || vl::kRetro31ArtPackCount != 512U) {
        std::cerr << "COUNT_FAIL expected=512 actual=" << vl::retro31ArtPackCount() << '\n';
        return 1;
    }
    for (unsigned scene = 0; scene < vl::retro31ArtPackCount(); ++scene) {
        render(&first, scene, 17U);
        render(&replay, scene, 17U);
        render(&next, scene, 18U);
        renderRows4(&tiled, scene, 17U);
        const char* rawName = vl::retro31ArtPackName(scene);
        const std::string name = rawName ? rawName : "<null>";
        const bool uniqueName = names.insert(name).second && name != "unknown";
        const uint32_t hash = frameHash(first);
        const bool uniqueHash = hashes.insert(hash).second;
        const bool deterministic = first == replay;
        const bool animated = changed(first, next) > 0U;
        const unsigned paletteColors = colorsIn(first);
        const bool palette = paletteColors >= 4U;
        const bool row4 = first == tiled;
        bool partials = true;
        for (const Tile tile : tiles) partials = tileMatches(first, scene, 17U, tile) && partials;
        const bool metadata = vl::retro31ArtPackTargetFps(scene) == 31U;
        const std::string filename = "retro31-" + name + ".ppm";
        const bool saved = !writePreviews || savePpm(outDir / filename, first);
        const bool okay = uniqueName && uniqueHash && deterministic && animated && palette &&
                          row4 && partials && metadata && saved;
        failures += okay ? 0U : 1U;
        std::cout << "SCENE,id=" << scene << ",fps_target=31,name=" << name
                  << ",hash=" << std::hex << hash << std::dec
                  << ",changed_tick_pixels=" << changed(first, next)
                  << ",colors=" << paletteColors
                  << ",unique_name=" << uniqueName << ",unique_hash=" << uniqueHash
                  << ",deterministic=" << deterministic << ",row4=" << row4
                  << ",partial_edges=" << partials << ",metadata=" << metadata
                  << ",preview=" << (writePreviews ? (saved ? "saved" : "FAIL") : "skipped")
                  << ",result=" << (okay ? "PASS" : "FAIL") << '\n';
    }

    std::array<uint16_t, 32> guard{};
    guard.fill(0xa55aU);
    vl::renderRetro31ArtPack(guard.data(), 0, 0, 1, 1, 1U, vl::kRetro31ArtPackCount);
    vl::renderRetro31ArtPack(guard.data(), -1, 0, 1, 1, 1U, 0U);
    vl::renderRetro31ArtPack(guard.data(), 0, -1, 1, 1, 1U, 0U);
    vl::renderRetro31ArtPack(guard.data(), 320, 0, 1, 1, 1U, 0U);
    vl::renderRetro31ArtPack(guard.data(), 0, 240, 1, 1, 1U, 0U);
    vl::renderRetro31ArtPack(guard.data(), 0, 0, 0, 1, 1U, 0U);
    vl::renderRetro31ArtPack(guard.data(), 0, 0, 1, 0, 1U, 0U);
    vl::renderRetro31ArtPack(guard.data(), 0, 0, 321, 1, 1U, 0U);
    vl::renderRetro31ArtPack(guard.data(), 0, 0, 1, 241, 1U, 0U);
    vl::renderRetro31ArtPack(guard.data(), std::numeric_limits<int>::max(), 0, 1, 1, 1U, 0U);
    vl::renderRetro31ArtPack(guard.data(), 0, std::numeric_limits<int>::max(), 1, 1, 1U, 0U);
    vl::renderRetro31ArtPack(nullptr, 0, 0, 1, 1, 1U, 0U);
    const bool invalidSafe = std::all_of(guard.begin(), guard.end(),
        [](uint16_t p) { return p == 0xa55aU; });
    failures += invalidSafe ? 0U : 1U;
    std::cout << "INVALID_CALLS,result=" << (invalidSafe ? "PASS" : "FAIL") << '\n';
    std::cout << "TARGET_CAVEAT,design_target_fps=31,spi_hz=40000000,ideal_rgb565_frame_wire_us=30720,target_interval_us=32258,margin_before_driver_overhead_us=1538,physical_qualification=required\n";
    std::cout << (failures ? "RETRO31_ART_PACK FAIL" : "RETRO31_ART_PACK PASS")
              << " scenes=" << vl::retro31ArtPackCount() << " failures=" << failures << '\n';
    return failures ? 1 : 0;
}
