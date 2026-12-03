#include "mask_kernels.h"

namespace vl {
namespace {

constexpr int kMaskWidth = 320;
constexpr int kMaskHeight = 240;
constexpr int kMaskRowBytes = kMaskWidth / 8;
constexpr int kMaskWordsPerRow = kMaskRowBytes / 4;

const uint16_t kTints565[kMaskMaxLayers] = {
    0xf800U, 0x07e0U, 0x001fU, 0xffe0U,
    0xf81fU, 0x07ffU, 0xffffU, 0x8410U
};

inline bool supportedLayerCount(int layers) {
    return layers == 1 || layers == 2 || layers == 4 || layers == 8;
}

inline uint32_t rotateLeft32(uint32_t value, uint32_t amount) {
    const uint32_t shift = amount & 31U;
    if (shift == 0U) return value;
    return (value << shift) | (value >> (32U - shift));
}

inline uint32_t patternWord(unsigned layer, uint32_t row, uint32_t frame) {
    const uint32_t broad = rotateLeft32(0x00ff00ffU, row + frame * 3U);
    const uint32_t fine = rotateLeft32(0x11111111U, row * 3U + frame * 5U + 1U);
    const uint32_t medium = rotateLeft32(0x0f0f0f0fU, row * 5U + frame * 7U + 2U);
    const uint32_t blocks = rotateLeft32(0x0000ffffU, row * 7U + frame * 11U + 3U);
    const uint32_t checker = ((row + frame) & 1U) ? 0x55555555U : 0xaaaaaaaaU;

    switch (layer) {
    case 0: return broad;                  // broad diagonal bands
    case 1: return fine;                   // narrow diagonal stripes
    case 2: return medium;                 // crossing interference bands
    case 3: return blocks;                 // moving block/checker bands
    case 4: return broad ^ fine;           // dense diagonal interference
    case 5: return broad & medium;         // intersecting transparent windows
    case 6: return fine | blocks;          // mixed-frequency cutout pattern
    case 7: return medium ^ checker;       // interference against checker phase
    default: return 0U;
    }
}

inline void storeLittleEndian32(uint8_t *destination, uint32_t value) {
    destination[0] = static_cast<uint8_t>(value);
    destination[1] = static_cast<uint8_t>(value >> 8);
    destination[2] = static_cast<uint8_t>(value >> 16);
    destination[3] = static_cast<uint8_t>(value >> 24);
}

inline uint16_t blendTintReference(uint16_t pixel, unsigned layer) {
    const uint16_t tint = kTints565[layer];
    const uint32_t red = (((pixel >> 11) & 31U) + ((tint >> 11) & 31U)) >> 1;
    const uint32_t green = (((pixel >> 5) & 63U) + ((tint >> 5) & 63U)) >> 1;
    const uint32_t blue = ((pixel & 31U) + (tint & 31U)) >> 1;
    return static_cast<uint16_t>((red << 11) | (green << 5) | blue);
}

inline uint16_t halfShadeReference(uint16_t pixel) {
    const uint32_t red = ((pixel >> 11) & 31U) >> 1;
    const uint32_t green = ((pixel >> 5) & 63U) >> 1;
    const uint32_t blue = (pixel & 31U) >> 1;
    return static_cast<uint16_t>((red << 11) | (green << 5) | blue);
}

inline uint16_t applyReferenceOperation(uint16_t pixel, unsigned layer) {
    switch (layer & 3U) {
    case 0:
        return static_cast<uint16_t>(pixel ^ 0xffffU);
    case 1:
        return halfShadeReference(pixel);
    case 2:
        return blendTintReference(pixel, layer);
    default:
        return static_cast<uint16_t>(pixel ^ 0x07e0U);
    }
}

inline uint16_t blendTintPacked(uint16_t pixel, unsigned layer) {
    const uint32_t tint = kTints565[layer];
    const uint32_t rb = (((static_cast<uint32_t>(pixel) & 0xf81fU) +
                          (tint & 0xf81fU)) >> 1) & 0xf81fU;
    const uint32_t green = (((static_cast<uint32_t>(pixel) & 0x07e0U) +
                             (tint & 0x07e0U)) >> 1) & 0x07e0U;
    return static_cast<uint16_t>(rb | green);
}

inline uint16_t applyFastOperation(uint16_t pixel, unsigned layer) {
    switch (layer & 3U) {
    case 0:
        return static_cast<uint16_t>(pixel ^ 0xffffU);
    case 1:
        return static_cast<uint16_t>((pixel & 0xf7deU) >> 1);
    case 2:
        return blendTintPacked(pixel, layer);
    default:
        return static_cast<uint16_t>(pixel ^ 0x07e0U);
    }
}

bool validApplyArguments(const uint16_t *base, uint16_t *dst,
                         const uint8_t *const *planes, size_t bit_offset,
                         size_t pixels, int layers) {
    if (pixels == 0) return false;
    if (base == nullptr || dst == nullptr || planes == nullptr ||
        !supportedLayerCount(layers) || pixels > static_cast<size_t>(-1) - bit_offset) {
        return false;
    }
    for (int layer = 0; layer < layers; ++layer) {
        if (planes[layer] == nullptr) return false;
    }
    return true;
}

inline uint8_t loadMaskByte(const uint8_t *plane, size_t bit_offset,
                           size_t block_pixels) {
    const size_t byte_index = bit_offset >> 3;
    const unsigned bit_in_byte = static_cast<unsigned>(bit_offset & 7U);
    uint16_t window = plane[byte_index];
    if (bit_in_byte + block_pixels > 8U) {
        window = static_cast<uint16_t>(window |
                    (static_cast<uint16_t>(plane[byte_index + 1U]) << 8));
    }
    return static_cast<uint8_t>(window >> bit_in_byte);
}

} // namespace

void fillMaskPlanes(uint8_t *const planes[], int layers, uint32_t frame) {
    if (planes == nullptr || !supportedLayerCount(layers)) return;
    for (int layer = 0; layer < layers; ++layer) {
        if (planes[layer] == nullptr) return;
        for (int previous = 0; previous < layer; ++previous) {
            if (planes[previous] == planes[layer]) return;
        }
    }

    for (int layer = 0; layer < layers; ++layer) {
        uint8_t *const plane = planes[layer];
        for (uint32_t row = 0; row < static_cast<uint32_t>(kMaskHeight); ++row) {
            uint8_t *const row_bytes = plane + static_cast<size_t>(row) * kMaskRowBytes;
            const uint32_t pattern = patternWord(static_cast<unsigned>(layer), row, frame);
            for (uint32_t word = 0; word < static_cast<uint32_t>(kMaskWordsPerRow); ++word) {
                storeLittleEndian32(row_bytes + static_cast<size_t>(word) * 4U, pattern);
            }
        }
    }
}

void applyMaskPlanesReference(const uint16_t *base, uint16_t *dst,
                              const uint8_t *const *planes,
                              size_t bit_offset, size_t pixels, int layers) {
    if (!validApplyArguments(base, dst, planes, bit_offset, pixels, layers)) return;
    for (size_t pixel_index = 0; pixel_index < pixels; ++pixel_index) {
        const size_t absolute_bit = bit_offset + pixel_index;
        const uint8_t bit_mask = static_cast<uint8_t>(1U << (absolute_bit & 7U));
        uint16_t pixel = base[pixel_index];
        for (int layer = 0; layer < layers; ++layer) {
            if ((planes[layer][absolute_bit >> 3] & bit_mask) != 0U) {
                pixel = applyReferenceOperation(pixel, static_cast<unsigned>(layer));
            }
        }
        dst[pixel_index] = pixel;
    }
}

void applyMaskPlanesFast(const uint16_t *base, uint16_t *dst,
                         const uint8_t *const *planes,
                         size_t bit_offset, size_t pixels, int layers) {
    if (!validApplyArguments(base, dst, planes, bit_offset, pixels, layers)) return;
    size_t offset = 0;
    while (offset < pixels) {
        const size_t count = (pixels - offset) < 8U ? pixels - offset : 8U;
        const size_t first_bit = bit_offset + offset;
        uint8_t mask_bytes[kMaskMaxLayers] = {0};
        uint8_t any_mask = 0;
        for (int layer = 0; layer < layers; ++layer) {
            mask_bytes[layer] = loadMaskByte(planes[layer], first_bit, count);
            any_mask = static_cast<uint8_t>(any_mask | mask_bytes[layer]);
        }

        if (any_mask == 0U) {
            if (dst != base) {
                for (size_t bit = 0; bit < count; ++bit) dst[offset + bit] = base[offset + bit];
            }
            offset += count;
            continue;
        }

        for (size_t bit = 0; bit < count; ++bit) {
            const uint8_t pixel_mask = static_cast<uint8_t>(1U << bit);
            uint16_t pixel = base[offset + bit];
            for (int layer = 0; layer < layers; ++layer) {
                if ((mask_bytes[layer] & pixel_mask) != 0U) {
                    pixel = applyFastOperation(pixel, static_cast<unsigned>(layer));
                }
            }
            dst[offset + bit] = pixel;
        }
        offset += count;
    }
}

} // namespace vl
