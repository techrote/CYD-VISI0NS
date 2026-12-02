#ifndef CYD_VISI0NS_MATERIAL_NOISE_CACHE_H
#define CYD_VISI0NS_MATERIAL_NOISE_CACHE_H

#include <stdint.h>

namespace vl {

// Exact memo of the four lattice-corner hashes used by one value-noise call
// site. Field builders visit grid cells in row-major order, so consecutive
// samples from one call site usually stay in the same lattice cell or move one
// cell to the right. The cache then reuses or shifts the corners instead of
// re-hashing them. Corners are a pure function of (ix, iy) for a fixed call
// site (fixed salt), so the interpolated result is bit-identical to hashing
// every corner. A cache must not be shared between call sites with different
// salts or hash functions, and must start zero-initialised (valid == false).
template <typename T, typename Index>
struct NoiseCorners {
    Index ix;
    Index iy;
    T a, b, c, d;  // (ix, iy), (ix + 1, iy), (ix, iy + 1), (ix + 1, iy + 1)
    bool valid;
};

template <typename T, typename Index, typename HashFn>
inline void noiseCorners(NoiseCorners<T, Index>& cache, Index ix, Index iy, HashFn hash) {
    if (cache.valid && iy == cache.iy) {
        if (ix == cache.ix) return;
        if (ix == static_cast<Index>(cache.ix + 1)) {
            cache.a = cache.b;
            cache.c = cache.d;
            cache.b = hash(static_cast<Index>(ix + 1), iy);
            cache.d = hash(static_cast<Index>(ix + 1), static_cast<Index>(iy + 1));
            cache.ix = ix;
            return;
        }
    }
    cache.a = hash(ix, iy);
    cache.b = hash(static_cast<Index>(ix + 1), iy);
    cache.c = hash(ix, static_cast<Index>(iy + 1));
    cache.d = hash(static_cast<Index>(ix + 1), static_cast<Index>(iy + 1));
    cache.ix = ix;
    cache.iy = iy;
    cache.valid = true;
}

}  // namespace vl

#endif
