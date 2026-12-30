#include "retro24_masks.h"

#include <climits>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <filesystem>
#include <string>
#include <vector>

static uint32_t hashRgb565(const std::vector<uint16_t>& pixels) {
    uint32_t hash = 2166136261U;
    for (uint16_t pixel : pixels) {
        hash = (hash ^ static_cast<uint8_t>(pixel)) * 16777619U;
        hash = (hash ^ static_cast<uint8_t>(pixel >> 8)) * 16777619U;
    }
    return hash;
}

static bool writePpm(const std::string& path, const std::vector<uint16_t>& pixels) {
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;
    out << "P6\n320 240\n255\n";
    for (uint16_t pixel : pixels) {
        const uint8_t rgb[3] = {
            static_cast<uint8_t>(((pixel >> 11) & 31U) * 255U / 31U),
            static_cast<uint8_t>(((pixel >> 5) & 63U) * 255U / 63U),
            static_cast<uint8_t>((pixel & 31U) * 255U / 31U)};
        out.write(reinterpret_cast<const char*>(rgb), sizeof(rgb));
    }
    return static_cast<bool>(out);
}

static bool checkGuardRails() {
    uint16_t sentinel[4] = {0x1357U, 0x2468U, 0x369aU, 0x48bcU};
    const uint16_t expected[4] = {0x1357U, 0x2468U, 0x369aU, 0x48bcU};
    vl::renderRetro24Masks(sentinel, 0, 0, 2, 2, 17, 8U);
    vl::renderRetro24Masks(sentinel, INT_MAX, 0, 2, 2, 17, 0U);
    vl::renderRetro24Masks(sentinel, 0, INT_MAX, 2, 2, 17, 0U);
    vl::renderRetro24Masks(sentinel, 0, 0, INT_MAX, 2, 17, 0U);
    vl::renderRetro24Masks(sentinel, 319, 0, 2, 2, 17, 0U);
    for (size_t i = 0; i < 4U; ++i)
        if (sentinel[i] != expected[i]) return false;
    return true;
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: retro24_masks_check output-directory\n");
        return 2;
    }
    const std::string prefix = argv[1];
    std::error_code directory_error;
    std::filesystem::create_directories(prefix, directory_error);
    if (directory_error) {
        std::fprintf(stderr, "could not create preview directory: %s\n",
                     directory_error.message().c_str());
        return 1;
    }
    if (!checkGuardRails()) {
        std::fprintf(stderr, "invalid scene/tile guard failed\n");
        return 1;
    }
    std::puts("RETRO24_GUARD_CHECK,PASS");
    std::vector<uint16_t> pixels(320U * 240U);
    int failures = 0;
    for (unsigned scene = 0; scene < 8; ++scene) {
        for (int y = 0; y < 240; y += 4)
            vl::renderRetro24Masks(pixels.data() + y * 320, 0, y, 320, 4, 17, scene);
        const uint32_t hash17 = hashRgb565(pixels);
        std::vector<uint16_t> whole(320U * 240U);
        vl::renderRetro24Masks(whole.data(), 0, 0, 320, 240, 17, scene);
        std::vector<uint16_t> split(320U * 240U);
        std::vector<uint16_t> half(160U * 4U);
        for (int y = 0; y < 240; y += 4) {
            vl::renderRetro24Masks(half.data(), 0, y, 160, 4, 17, scene);
            for (int row = 0; row < 4; ++row)
                for (int col = 0; col < 160; ++col)
                    split[(y + row) * 320 + col] = half[row * 160 + col];
            vl::renderRetro24Masks(half.data(), 160, y, 160, 4, 17, scene);
            for (int row = 0; row < 4; ++row)
                for (int col = 0; col < 160; ++col)
                    split[(y + row) * 320 + 160 + col] = half[row * 160 + col];
        }
        const bool tiled_ok = whole == pixels && split == pixels;
        const std::string path = prefix + "/retro24-mask-" + std::to_string(scene) + ".ppm";
        if (!writePpm(path, pixels)) {
            std::fprintf(stderr, "write failed: %s\n", path.c_str());
            ++failures;
            continue;
        }
        std::vector<uint16_t> replay(320U * 240U);
        for (int y = 0; y < 240; y += 4)
            vl::renderRetro24Masks(replay.data() + y * 320, 0, y, 320, 4, 17, scene);
        if (hashRgb565(replay) != hash17 || !tiled_ok) ++failures;
        for (int y = 0; y < 240; y += 4)
            vl::renderRetro24Masks(replay.data() + y * 320, 0, y, 320, 4, 97, scene);
        size_t changed = 0;
        for (size_t i = 0; i < pixels.size(); ++i)
            if (pixels[i] != replay[i]) ++changed;
        std::printf("RETRO24_CHECK,scene=%u,name=%s,tick17=%08x,changed_17_to_97=%zu,tile_consistent=%u\n",
                    scene, vl::retro24MasksName(scene), hash17, changed, tiled_ok ? 1U : 0U);
        if (changed < pixels.size() / 4U) ++failures;
    }
    std::printf("RETRO24_CHECK_RESULT,%s\n", failures ? "FAIL" : "PASS");
    return failures ? 1 : 0;
}
