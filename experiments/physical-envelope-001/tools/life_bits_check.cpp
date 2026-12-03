#include "../src/life_bits.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {

enum class Pattern { Empty, Full, SingleCell, EdgePair, Random };

uint32_t nextRandom(uint32_t &state) {
    state ^= state << 13U;
    state ^= state >> 17U;
    state ^= state << 5U;
    return state;
}

const char *patternName(Pattern pattern) {
    switch (pattern) {
    case Pattern::Empty: return "empty";
    case Pattern::Full: return "full";
    case Pattern::SingleCell: return "single-cell";
    case Pattern::EdgePair: return "edge-pair";
    case Pattern::Random: return "random";
    }
    return "unknown";
}

void pack(const std::vector<uint8_t> &cells, int width, int height,
          std::vector<uint8_t> &packed) {
    const size_t row_bytes = static_cast<size_t>(width) / 8U;
    std::fill(packed.begin(), packed.end(), uint8_t{0});
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            if (cells[static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)]) {
                const size_t byte = static_cast<size_t>(y) * row_bytes + static_cast<size_t>(x / 8);
                packed[byte] |= static_cast<uint8_t>(1U << static_cast<unsigned>(x & 7));
            }
        }
    }
}

bool matchesBytes(const std::vector<uint8_t> &packed,
                  const std::vector<uint8_t> &cells, int width, int height) {
    const size_t row_bytes = static_cast<size_t>(width) / 8U;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const size_t byte = static_cast<size_t>(y) * row_bytes + static_cast<size_t>(x / 8);
            const uint8_t bit = static_cast<uint8_t>((packed[byte] >> static_cast<unsigned>(x & 7)) & 1U);
            if (bit != cells[static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)]) {
                return false;
            }
        }
    }
    return true;
}

void referenceStep(const std::vector<uint8_t> &src, std::vector<uint8_t> &dst,
                   int width, int height) {
    for (int y = 0; y < height; ++y) {
        const int up_y = (y == 0) ? height - 1 : y - 1;
        const int down_y = (y + 1 == height) ? 0 : y + 1;
        for (int x = 0; x < width; ++x) {
            const int left_x = (x == 0) ? width - 1 : x - 1;
            const int right_x = (x + 1 == width) ? 0 : x + 1;
            const size_t row = static_cast<size_t>(y) * static_cast<size_t>(width);
            const size_t up = static_cast<size_t>(up_y) * static_cast<size_t>(width);
            const size_t down = static_cast<size_t>(down_y) * static_cast<size_t>(width);
            const unsigned neighbors =
                src[up + static_cast<size_t>(left_x)] + src[up + static_cast<size_t>(x)] +
                src[up + static_cast<size_t>(right_x)] + src[row + static_cast<size_t>(left_x)] +
                src[row + static_cast<size_t>(right_x)] + src[down + static_cast<size_t>(left_x)] +
                src[down + static_cast<size_t>(x)] + src[down + static_cast<size_t>(right_x)];
            const uint8_t alive = src[row + static_cast<size_t>(x)];
            dst[row + static_cast<size_t>(x)] =
                static_cast<uint8_t>(neighbors == 3U || (alive != 0U && neighbors == 2U));
        }
    }
}

void initialize(std::vector<uint8_t> &cells, int width, int height,
                Pattern pattern, uint32_t seed) {
    uint32_t random = seed ? seed : 0x6d2b79f5U;
    switch (pattern) {
    case Pattern::Empty:
        std::fill(cells.begin(), cells.end(), uint8_t{0});
        break;
    case Pattern::Full:
        std::fill(cells.begin(), cells.end(), uint8_t{1});
        break;
    case Pattern::SingleCell:
        std::fill(cells.begin(), cells.end(), uint8_t{0});
        cells[0] = 1;
        break;
    case Pattern::EdgePair:
        std::fill(cells.begin(), cells.end(), uint8_t{0});
        cells[0] = 1;
        cells[static_cast<size_t>(width - 1)] = 1;
        cells[static_cast<size_t>(height - 1) * static_cast<size_t>(width)] = 1;
        cells[static_cast<size_t>(height) * static_cast<size_t>(width) - 1U] = 1;
        break;
    case Pattern::Random:
        for (uint8_t &cell : cells) cell = static_cast<uint8_t>(nextRandom(random) & 1U);
        break;
    }
}

bool runCase(int width, int height, Pattern pattern, uint32_t seed, int steps) {
    const size_t cells_count = static_cast<size_t>(width) * static_cast<size_t>(height);
    const size_t bytes_count = cells_count / 8U;
    std::vector<uint8_t> current(cells_count), next(cells_count);
    std::vector<uint8_t> packed_current(bytes_count), packed_next(bytes_count, 0xA5U);
    initialize(current, width, height, pattern, seed);
    pack(current, width, height, packed_current);

    for (int step = 0; step < steps; ++step) {
        referenceStep(current, next, width, height);
        std::fill(packed_next.begin(), packed_next.end(), uint8_t{0xA5U});
        if (!vl::lifeBitsStep(packed_current.data(), packed_next.data(), width, height)) {
            std::fprintf(stderr, "kernel rejected valid case width=%d height=%d\n", width, height);
            return false;
        }
        if (!matchesBytes(packed_next, next, width, height)) {
            std::fprintf(stderr,
                         "mismatch: width=%d height=%d pattern=%s seed=%u step=%d\n",
                         width, height, patternName(pattern), seed, step);
            return false;
        }
        current.swap(next);
        packed_current.swap(packed_next);
    }
    return true;
}

bool checkRejections() {
    std::array<uint8_t, 16> src{};
    std::array<uint8_t, 16> dst{};
    dst.fill(0xA5U);
    const auto unchanged = [&dst]() {
        for (uint8_t value : dst) if (value != 0xA5U) return false;
        return true;
    };
    if (vl::lifeBitsStep(nullptr, dst.data(), 32, 1) || !unchanged()) return false;
    if (vl::lifeBitsStep(src.data(), nullptr, 32, 1) || !unchanged()) return false;
    if (vl::lifeBitsStep(src.data(), dst.data(), 0, 1) || !unchanged()) return false;
    if (vl::lifeBitsStep(src.data(), dst.data(), 31, 1) || !unchanged()) return false;
    if (vl::lifeBitsStep(src.data(), dst.data(), 32, 0) || !unchanged()) return false;
    if (vl::lifeBitsStep(src.data(), src.data(), 32, 1) || !unchanged()) return false;
    return true;
}

} // namespace

int main() {
    struct Case { int width; int height; };
    constexpr Case cases[] = {
        {32, 1}, {32, 2}, {32, 3}, {32, 17},
        {64, 1}, {64, 2}, {64, 7}, {96, 13},
        {128, 31}, {160, 120}, {256, 17},
    };
    constexpr Pattern patterns[] = {
        Pattern::Empty, Pattern::Full, Pattern::SingleCell,
        Pattern::EdgePair, Pattern::Random,
    };

    size_t completed = 0;
    for (const Case &test : cases) {
        for (size_t pattern = 0; pattern < sizeof(patterns) / sizeof(patterns[0]); ++pattern) {
            const uint32_t seed = 0x51a7e123U +
                static_cast<uint32_t>(test.width * 31 + test.height * 17) +
                static_cast<uint32_t>(pattern * 101U);
            if (!runCase(test.width, test.height, patterns[pattern], seed, 40)) return EXIT_FAILURE;
            ++completed;
        }
    }

    uint32_t seed = 0x56495331U;
    for (unsigned trial = 0; trial < 24U; ++trial) {
        const Case &test = cases[nextRandom(seed) % (sizeof(cases) / sizeof(cases[0]))];
        if (!runCase(test.width, test.height, Pattern::Random, nextRandom(seed), 64)) return EXIT_FAILURE;
        ++completed;
    }

    if (!checkRejections()) {
        std::fprintf(stderr, "invalid input was accepted or changed the destination\n");
        return EXIT_FAILURE;
    }
    std::printf("PASS: bit-parallel Life matched byte oracle for %zu deterministic cases; invalid inputs rejected\n",
                completed);
    return EXIT_SUCCESS;
}
