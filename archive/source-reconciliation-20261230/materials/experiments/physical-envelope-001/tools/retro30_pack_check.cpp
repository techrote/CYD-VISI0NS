#include "../src/retro30_pack.h"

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

uint32_t hashPixels(const std::vector<uint16_t>& pixels) {
    uint32_t hash = 2166136261U;
    for (uint16_t p : pixels) {
        hash = (hash ^ static_cast<uint8_t>(p)) * 16777619U;
        hash = (hash ^ static_cast<uint8_t>(p >> 8)) * 16777619U;
    }
    return hash;
}

void writePpm(const std::filesystem::path& path,
              const std::vector<uint16_t>& pixels) {
    std::ofstream out(path, std::ios::binary);
    out << "P6\n" << kWidth << " " << kHeight << "\n255\n";
    for (uint16_t p : pixels) {
        const uint8_t r5 = static_cast<uint8_t>((p >> 11) & 31U);
        const uint8_t g6 = static_cast<uint8_t>((p >> 5) & 63U);
        const uint8_t b5 = static_cast<uint8_t>(p & 31U);
        const std::array<char, 3> rgb{{
            static_cast<char>((r5 * 255U) / 31U),
            static_cast<char>((g6 * 255U) / 63U),
            static_cast<char>((b5 * 255U) / 31U)}};
        out.write(rgb.data(), static_cast<std::streamsize>(rgb.size()));
    }
}
}  // namespace

int main(int argc, char** argv) {
    const std::filesystem::path output = argc > 1 ? argv[1] : "retro30-host-preview";
    std::filesystem::create_directories(output);
    std::vector<uint16_t> full(static_cast<size_t>(kWidth * kHeight));
    std::vector<uint16_t> replay(full.size());
    std::vector<uint16_t> tiled(full.size());
    std::vector<uint16_t> next(full.size());
    bool okay = true;
    std::cout << "scene,name,fnv32,changed_t17_t18,tile_match\n";
    for (unsigned scene = 0; scene < 16; ++scene) {
        vl::renderRetro30Pack(full.data(), 0, 0, kWidth, kHeight, 17, scene);
        vl::renderRetro30Pack(replay.data(), 0, 0, kWidth, kHeight, 17, scene);
        vl::renderRetro30Pack(next.data(), 0, 0, kWidth, kHeight, 18, scene);
        for (int y = 0; y < kHeight; y += kTileRows) {
            vl::renderRetro30Pack(tiled.data() + y * kWidth, 0, y, kWidth,
                                  kTileRows, 17, scene);
        }
        const bool deterministic = full == replay;
        const bool tileMatch = full == tiled;
        size_t changed = 0;
        for (size_t i = 0; i < full.size(); ++i) changed += full[i] != next[i];
        const uint32_t hash = hashPixels(full);
        std::cout << scene << ',' << vl::retro30PackName(scene) << ','
                  << std::hex << hash << std::dec << ',' << changed << ','
                  << (tileMatch ? 1 : 0) << '\n';
        if (!deterministic || !tileMatch || changed == 0U) okay = false;
        const std::string name = "retro30-" +
            (scene < 10U ? std::string("0") : std::string()) +
            std::to_string(scene) + ".ppm";
        writePpm(output / name, full);
    }
    return okay ? 0 : 1;
}