#include "visual_noise.h"

namespace vl {
namespace {
uint16_t lattice(int32_t x, int32_t y) {
    uint32_t h = uint32_t(x) * 0x9e3779b1u ^ uint32_t(y) * 0x85ebca77u;
    h ^= h >> 16; h *= 0x7feb352du;
    h ^= h >> 15; h *= 0x846ca68bu;
    return static_cast<uint16_t>((h ^ (h >> 16)) >> 16);
}
int floorQ12(int32_t x) {
    // Unsigned decomposition avoids int64 negation/division at INT32_MIN.
    // Signed interpolation division below must still truncate toward zero.
    return x >= 0 ? static_cast<int>(uint32_t(x) >> 12)
                  : -1 - static_cast<int>((~uint32_t(x)) >> 12);
}
int fade(int f) { return f * f * (768 - 2 * f) / 65536; }
int mix(int a, int b, int f) { return a + (b - a) * f / 256; }
int interpolate(int a, int b, int c, int d, int32_t x, int32_t y) {
    const int fx = fade(static_cast<int>((uint32_t(x) & 4095u) >> 4));
    const int fy = fade(static_cast<int>((uint32_t(y) & 4095u) >> 4));
    return mix(mix(a, b, fx), mix(c, d, fx), fy);
}
} // namespace

int valueNoiseReferenceQ12(int32_t x, int32_t y) {
    // Wider scalar calculation retained as a coordinate-decomposition oracle.
    const int ix = x >= 0 ? x / 4096 : -static_cast<int>((-int64_t(x) + 4095) / 4096);
    const int iy = y >= 0 ? y / 4096 : -static_cast<int>((-int64_t(y) + 4095) / 4096);
    const int qx = (x - ix * 4096) / 16, qy = (y - iy * 4096) / 16;
    const int fx = (qx * qx * (768 - 2 * qx)) >> 16;
    const int fy = (qy * qy * (768 - 2 * qy)) >> 16;
    const int a = mix(lattice(ix, iy), lattice(ix + 1, iy), fx);
    const int b = mix(lattice(ix, iy + 1), lattice(ix + 1, iy + 1), fx);
    return mix(a, b, fy);
}

int valueNoiseQ12(int32_t x, int32_t y) {
    const int ix = floorQ12(x), iy = floorQ12(y);
    return interpolate(lattice(ix, iy), lattice(ix + 1, iy),
                       lattice(ix, iy + 1), lattice(ix + 1, iy + 1), x, y);
}

int NoiseCellCache::sample(int32_t x, int32_t y) {
    const int ix = floorQ12(x), iy = floorQ12(y);
    if (ix != cell_x_ || iy != cell_y_) {
        // Increment only bounded new coordinates, never the cold sentinel.
        if (iy == cell_y_ && ix - 1 == cell_x_) {
            a_ = b_; c_ = d_;
            b_ = lattice(ix + 1, iy); d_ = lattice(ix + 1, iy + 1);
        } else if (iy == cell_y_ && ix + 1 == cell_x_) {
            b_ = a_; d_ = c_;
            a_ = lattice(ix, iy); c_ = lattice(ix, iy + 1);
        } else if (ix == cell_x_ && iy - 1 == cell_y_) {
            a_ = c_; b_ = d_;
            c_ = lattice(ix, iy + 1); d_ = lattice(ix + 1, iy + 1);
        } else if (ix == cell_x_ && iy + 1 == cell_y_) {
            c_ = a_; d_ = b_;
            a_ = lattice(ix, iy); b_ = lattice(ix + 1, iy);
        } else {
            a_ = lattice(ix, iy); b_ = lattice(ix + 1, iy);
            c_ = lattice(ix, iy + 1); d_ = lattice(ix + 1, iy + 1);
        }
        cell_x_ = ix; cell_y_ = iy;
    }
    return interpolate(a_, b_, c_, d_, x, y);
}

void NoiseRowCache::beginRow(int32_t y) {
    cell_x_ = INT32_MAX;
    cell_y_ = floorQ12(y);
    fraction_y_ = fade(static_cast<int>((uint32_t(y) & 4095u) >> 4));
}
int NoiseRowCache::sample(int32_t x) {
    const int ix = floorQ12(x);
    if (ix != cell_x_) {
        if (ix - 1 == cell_x_) {
            a_ = b_; c_ = d_;
            b_ = lattice(ix + 1, cell_y_); d_ = lattice(ix + 1, cell_y_ + 1);
        } else if (ix + 1 == cell_x_) {
            b_ = a_; d_ = c_;
            a_ = lattice(ix, cell_y_); c_ = lattice(ix, cell_y_ + 1);
        } else {
            a_ = lattice(ix, cell_y_); b_ = lattice(ix + 1, cell_y_);
            c_ = lattice(ix, cell_y_ + 1); d_ = lattice(ix + 1, cell_y_ + 1);
        }
        cell_x_ = ix;
    }
    const int fx = fade(static_cast<int>((uint32_t(x) & 4095u) >> 4));
    return mix(mix(a_, b_, fx), mix(c_, d_, fx), fraction_y_);
}
} // namespace vl
