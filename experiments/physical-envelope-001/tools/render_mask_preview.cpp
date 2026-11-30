#include "../src/lab_kernels.h"
#include "../src/mask_kernels.h"

#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

const int kLayers[] = {1, 2, 4, 8};
const size_t kPixels = 320U * 240U;
const uint32_t kFrame = 17U;

bool writeRgb565LittleEndian(const std::string &path,
                             const std::vector<uint16_t> &pixels) {
    std::ofstream output(path.c_str(), std::ios::binary);
    if (!output) {
        std::cerr << "FAIL,open," << path << '\n';
        return false;
    }
    for (size_t i = 0; i < pixels.size(); ++i) {
        const uint16_t pixel = pixels[i];
        output.put(static_cast<char>(pixel & 0xffU));
        output.put(static_cast<char>(pixel >> 8));
    }
    if (!output) {
        std::cerr << "FAIL,write," << path << '\n';
        return false;
    }
    return true;
}

bool renderLayerCount(int layers, const std::string &output_directory) {
    // This host-only reference intentionally holds one complete RGB565 frame
    // and one full packed mask per active layer. Firmware instead renders tiles.
    std::vector<std::vector<uint8_t> > mask_storage(static_cast<size_t>(layers));
    uint8_t *mask_planes[vl::kMaskMaxLayers] = {0};
    const uint8_t *mask_read[vl::kMaskMaxLayers] = {0};
    for (int layer = 0; layer < layers; ++layer) {
        mask_storage[static_cast<size_t>(layer)].resize(vl::kMaskFrameBytes);
        mask_planes[layer] = mask_storage[static_cast<size_t>(layer)].data();
        mask_read[layer] = mask_planes[layer];
    }

    std::vector<uint16_t> frame(kPixels);
    vl::initTables();
    vl::renderFast(frame.data(), 0, 0, 320, 240, vl::Scene::Plasma,
                   nullptr, kFrame, false);
    vl::fillMaskPlanes(mask_planes, layers, kFrame);
    vl::applyMaskPlanesReference(frame.data(), frame.data(), mask_read,
                                 0, kPixels, layers);

    const std::string path = output_directory + "/native-mask-preview-" +
                             std::to_string(layers) + ".rgb565le";
    if (!writeRgb565LittleEndian(path, frame)) return false;
    std::cout << "PASS,native-mask-preview,layers=" << layers
              << ",frame=" << kFrame << ",pixels=" << frame.size()
              << ",bytes=153600,path=" << path << '\n';
    return true;
}

} // namespace

int main(int argc, char **argv) {
    if (argc != 2) {
        std::cerr << "usage: render_mask_preview OUTPUT_DIRECTORY\n";
        return 2;
    }
    for (size_t i = 0; i < sizeof(kLayers) / sizeof(kLayers[0]); ++i) {
        if (!renderLayerCount(kLayers[i], argv[1])) return 1;
    }
    return 0;
}
