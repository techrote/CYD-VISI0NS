#include "retro24_fields.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {
constexpr int kW = 320;
constexpr int kH = 240;

bool writePpm(const std::string& path, const std::vector<uint16_t>& pixels) {
    std::ofstream out(path.c_str(), std::ios::binary);
    if (!out) return false;
    out << "P6\n320 240\n255\n";
    for (uint16_t value : pixels) {
        const char rgb[3] = {
            static_cast<char>(((value >> 11) & 31U) * 255U / 31U),
            static_cast<char>(((value >> 5) & 63U) * 255U / 63U),
            static_cast<char>((value & 31U) * 255U / 31U)
        };
        out.write(rgb, sizeof(rgb));
    }
    return static_cast<bool>(out);
}

bool checkScene(unsigned scene, const std::string& preview_dir) {
    std::vector<uint16_t> full(kW * kH);
    std::vector<uint16_t> replay(kW * kH);
    std::vector<uint16_t> tiled(kW * kH);
    std::vector<uint16_t> tile(kW * 4);

    vl::renderRetro24Fields(full.data(), 0, 0, kW, kH, 17, scene);
    vl::renderRetro24Fields(replay.data(), 0, 0, kW, kH, 17, scene);
    if (full != replay) {
        std::fprintf(stderr, "%s repeatability failed\n", vl::retro24FieldsName(scene));
        return false;
    }

    for (int y = 0; y < kH; y += 4) {
        vl::renderRetro24Fields(tile.data(), 0, y, kW, 4, 17, scene);
        std::copy(tile.begin(), tile.end(), tiled.begin() + y * kW);
    }
    if (full != tiled) {
        std::fprintf(stderr, "%s row-4 tile equivalence failed\n", vl::retro24FieldsName(scene));
        return false;
    }

    unsigned colors = 0;
    uint32_t hash = 2166136261U;
    for (uint16_t pixel : full) {
        hash = (hash ^ static_cast<uint8_t>(pixel)) * 16777619U;
        hash = (hash ^ static_cast<uint8_t>(pixel >> 8)) * 16777619U;
    }
    std::vector<uint16_t> unique = full;
    std::sort(unique.begin(), unique.end());
    colors = static_cast<unsigned>(std::unique(unique.begin(), unique.end()) - unique.begin());
    if (colors < 8U) {
        std::fprintf(stderr, "%s low color count: %u\n", vl::retro24FieldsName(scene), colors);
        return false;
    }

    vl::renderRetro24Fields(replay.data(), 0, 0, kW, kH, 71, scene);
    if (full == replay) {
        std::fprintf(stderr, "%s static frame across tick change\n", vl::retro24FieldsName(scene));
        return false;
    }

    vl::renderRetro24Fields(replay.data(), 0, 0, kW, kH, 17 + 256, scene);
    if (full == replay) {
        std::fprintf(stderr, "%s slow phase did not extend the 8-bit loop\n",
                     vl::retro24FieldsName(scene));
        return false;
    }

    std::printf("RETRO24_CHECK,scene=%s,pixels=%d,colors=%u,hash=%08lx\n",
                vl::retro24FieldsName(scene), kW * kH, colors,
                static_cast<unsigned long>(hash));
    if (!preview_dir.empty()) {
        const std::string path = preview_dir + "/" + vl::retro24FieldsName(scene) + ".ppm";
        if (!writePpm(path, full)) {
            std::fprintf(stderr, "could not write %s\n", path.c_str());
            return false;
        }
    }
    return true;
}
} // namespace

int main(int argc, char** argv) {
    if (argc > 2) {
        std::fprintf(stderr, "usage: retro24_fields_check [preview_directory]\n");
        return 2;
    }
    const std::string preview_dir = argc == 2 ? argv[1] : "";
    if (!preview_dir.empty()) {
        std::error_code ec;
        std::filesystem::create_directories(preview_dir, ec);
        if (ec) {
            std::fprintf(stderr, "could not create preview directory: %s\n", ec.message().c_str());
            return 2;
        }
    }
    bool okay = true;
    for (unsigned scene = 0; scene < 8U; ++scene) {
        okay = checkScene(scene, preview_dir) && okay;
    }
    if (!okay) return 1;
    std::puts("RETRO24_CHECK PASS");
    return 0;
}

