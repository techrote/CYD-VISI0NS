#pragma once

#include <cstdint>

namespace vl {

// PORTABLE: deterministic value noise with Q12 coordinates and 16-bit values.
// Preserves the physical oil specimen's hash, cubic fade, and signed
// truncation after each interpolation. All int32 coordinates are supported.
int valueNoiseReferenceQ12(int32_t x, int32_t y);
int valueNoiseQ12(int32_t x, int32_t y);

// Retain only the four corners of the current lattice cell. Same-cell samples
// require no hashes; horizontal/vertical neighbours reuse two corners.
// Caller-owned state: separate instances per concurrent worker/noise stream.
// No allocation, PSRAM, globals, S3 instructions or locks. Reset is optional.
class NoiseCellCache {
public:
    NoiseCellCache() = default;
    void reset() { cell_x_ = INT32_MAX; cell_y_ = INT32_MAX; }
    int sample(int32_t x, int32_t y);
private:
    int32_t cell_x_ = INT32_MAX;
    int32_t cell_y_ = INT32_MAX;
    uint16_t a_ = 0, b_ = 0, c_ = 0, d_ = 0;
};
static_assert(sizeof(NoiseCellCache) == 16, "four corners plus coordinates");

// Exact row specialization for regular-coordinate fields. Set y once per row;
// sample any x order. This hoists floor/fade(y) and removes vertical cases.
class NoiseRowCache {
public:
    explicit NoiseRowCache(int32_t y = 0) { beginRow(y); }
    void beginRow(int32_t y);
    int sample(int32_t x);
private:
    int32_t cell_x_ = INT32_MAX;
    int32_t cell_y_ = 0;
    int fraction_y_ = 0;
    uint16_t a_ = 0, b_ = 0, c_ = 0, d_ = 0;
};
static_assert(sizeof(NoiseRowCache) == 20, "row cache remains bounded");

} // namespace vl
