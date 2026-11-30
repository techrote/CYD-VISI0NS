#include "life_bits.h"

#include <cstddef>
#include <limits>

namespace vl {
namespace {

// Decode/encode the packed byte format explicitly. This keeps bit order stable
// on both little- and big-endian hosts without requiring aligned word pointers.
inline uint32_t loadWord(const uint8_t *row, size_t word_index) {
    const size_t offset = word_index * 4U;
    return static_cast<uint32_t>(row[offset]) |
           (static_cast<uint32_t>(row[offset + 1U]) << 8U) |
           (static_cast<uint32_t>(row[offset + 2U]) << 16U) |
           (static_cast<uint32_t>(row[offset + 3U]) << 24U);
}

inline void storeWord(uint8_t *row, size_t word_index, uint32_t word) {
    const size_t offset = word_index * 4U;
    row[offset] = static_cast<uint8_t>(word);
    row[offset + 1U] = static_cast<uint8_t>(word >> 8U);
    row[offset + 2U] = static_cast<uint8_t>(word >> 16U);
    row[offset + 3U] = static_cast<uint8_t>(word >> 24U);
}

// Add one 32-cell neighbor mask to four bit planes. For every bit position,
// planes (ones, twos, fours, eights) hold the binary count accumulated so far.
inline void addNeighborMask(uint32_t value, uint32_t &ones, uint32_t &twos,
                            uint32_t &fours, uint32_t &eights) {
    const uint32_t carry_ones = ones & value;
    ones ^= value;

    const uint32_t carry_twos = twos & carry_ones;
    twos ^= carry_ones;

    const uint32_t carry_fours = fours & carry_twos;
    fours ^= carry_twos;

    eights ^= carry_fours;
}

inline uint32_t neighborWord(const uint8_t *row, size_t word_index,
                             size_t word_count, bool from_left) {
    const size_t adjacent = from_left
        ? (word_index == 0U ? word_count - 1U : word_index - 1U)
        : (word_index + 1U == word_count ? 0U : word_index + 1U);
    return loadWord(row, adjacent);
}

inline uint32_t shiftLeftNeighbor(uint32_t current, uint32_t previous) {
    // Output bit x receives the old cell at x-1. Previous word bit 31 wraps
    // around to bit 0 of the first word of the toroidal row.
    return (current << 1U) | (previous >> 31U);
}

inline uint32_t shiftRightNeighbor(uint32_t current, uint32_t next) {
    // Output bit x receives the old cell at x+1. Next word bit 0 wraps around
    // to bit 31 of the last word of the toroidal row.
    return (current >> 1U) | (next << 31U);
}

} // namespace

bool lifeBitsStep(const uint8_t *src, uint8_t *dst, int width, int height) {
    if (!src || !dst || src == dst || width <= 0 || height <= 0 || (width % 32) != 0) {
        return false;
    }

    const size_t row_bytes = static_cast<size_t>(width) / 8U;
    const size_t rows = static_cast<size_t>(height);
    if (rows > std::numeric_limits<size_t>::max() / row_bytes) return false;

    const size_t word_count = static_cast<size_t>(width) / 32U;
    for (size_t y = 0; y < rows; ++y) {
        const size_t up_y = (y == 0U) ? rows - 1U : y - 1U;
        const size_t down_y = (y + 1U == rows) ? 0U : y + 1U;
        const uint8_t *up = src + up_y * row_bytes;
        const uint8_t *middle = src + y * row_bytes;
        const uint8_t *down = src + down_y * row_bytes;
        uint8_t *out = dst + y * row_bytes;

        for (size_t word_index = 0; word_index < word_count; ++word_index) {
            const uint32_t up_previous = neighborWord(up, word_index, word_count, true);
            const uint32_t up_current = loadWord(up, word_index);
            const uint32_t up_next = neighborWord(up, word_index, word_count, false);
            const uint32_t middle_previous = neighborWord(middle, word_index, word_count, true);
            const uint32_t middle_current = loadWord(middle, word_index);
            const uint32_t middle_next = neighborWord(middle, word_index, word_count, false);
            const uint32_t down_previous = neighborWord(down, word_index, word_count, true);
            const uint32_t down_current = loadWord(down, word_index);
            const uint32_t down_next = neighborWord(down, word_index, word_count, false);

            uint32_t ones = 0U, twos = 0U, fours = 0U, eights = 0U;
            addNeighborMask(shiftLeftNeighbor(up_current, up_previous), ones, twos, fours, eights);
            addNeighborMask(up_current, ones, twos, fours, eights);
            addNeighborMask(shiftRightNeighbor(up_current, up_next), ones, twos, fours, eights);
            addNeighborMask(shiftLeftNeighbor(middle_current, middle_previous), ones, twos, fours, eights);
            addNeighborMask(shiftRightNeighbor(middle_current, middle_next), ones, twos, fours, eights);
            addNeighborMask(shiftLeftNeighbor(down_current, down_previous), ones, twos, fours, eights);
            addNeighborMask(down_current, ones, twos, fours, eights);
            addNeighborMask(shiftRightNeighbor(down_current, down_next), ones, twos, fours, eights);

            const uint32_t exactly_two = (~ones) & twos & (~fours) & (~eights);
            const uint32_t exactly_three = ones & twos & (~fours) & (~eights);
            storeWord(out, word_index, exactly_three | (middle_current & exactly_two));
        }
    }
    return true;
}

} // namespace vl
