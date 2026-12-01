#include "visual_noise.h"

#include <algorithm>
#include <chrono>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {
unsigned checks = 0, failures = 0;
void check(bool pass, const char* name) {
    ++checks;
    if (!pass) { ++failures; std::fprintf(stderr, "FAIL %s\n", name); }
}
uint32_t random32(uint32_t& state) {
    state ^= state << 13; state ^= state >> 17; state ^= state << 5; return state;
}
uint32_t checksum(const std::vector<uint16_t>& pixels) {
    uint32_t h = 2166136261u;
    for (const auto v : pixels) { h = (h ^ uint8_t(v)) * 16777619u; h = (h ^ uint8_t(v >> 8)) * 16777619u; }
    return h;
}
// Independent literal scalar oracle from the PR12 field definition. Keep its
// operation order (including signed truncation) apart from optimized helpers.
uint32_t hash(int x, int y) {
    uint32_t h = uint32_t(x) * 0x9e3779b1u ^ uint32_t(y) * 0x85ebca77u;
    h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; return h ^ (h >> 16);
}
int floor4096(int x) { return x >= 0 ? x / 4096 : -int((-int64_t(x) + 4095) / 4096); }
int smooth(int x) { return (x * x * (768 - 2 * x)) >> 16; }
int lerp(int a, int b, int f) { return a + (b - a) * f / 256; }
int legacyNoise(int x, int y) {
    const int ix = floor4096(x), iy = floor4096(y);
    const int fx = smooth((x - ix * 4096) >> 4), fy = smooth((y - iy * 4096) >> 4);
    const int a = lerp(int(hash(ix, iy) >> 16), int(hash(ix + 1, iy) >> 16), fx);
    const int b = lerp(int(hash(ix, iy + 1) >> 16), int(hash(ix + 1, iy + 1) >> 16), fx);
    return lerp(a, b, fy);
}
struct Legacy {
    void beginRow(int, int) {}
    int sample(unsigned, int x, int y) { return legacyNoise(x, y); }
};
struct Direct {
    void beginRow(int, int) {}
    int sample(unsigned, int x, int y) { return vl::valueNoiseQ12(x, y); }
};
struct Cached {
    vl::NoiseCellCache cells[5];
    void beginRow(int, int) {}
    int sample(unsigned stream, int x, int y) { return cells[stream].sample(x, y); }
};
struct RowCached {
    vl::NoiseRowCache rows[2];
    void beginRow(int y, int t) {
        rows[0].beginRow(y * 55 / 100 - t * 3 / 5);
        rows[1].beginRow(y * 55 / 100 + 5325 + t * 9 / 20);
    }
    int sample(unsigned stream, int x, int y) {
        return stream < 2 ? rows[stream].sample(x) : vl::valueNoiseQ12(x, y);
    }
};
struct WarpCached {
    vl::NoiseCellCache cells[2];
    void beginRow(int, int) {}
    int sample(unsigned stream, int x, int y) {
        return stream < 2 ? cells[stream].sample(x, y) : vl::valueNoiseQ12(x, y);
    }
};
struct Counted {
    int px[5] = {INT_MAX, INT_MAX, INT_MAX, INT_MAX, INT_MAX};
    int py[5] = {INT_MAX, INT_MAX, INT_MAX, INT_MAX, INT_MAX};
    unsigned calls = 0, hashes = 0, same_cell = 0, adjacent = 0;
    void beginRow(int, int) {}
    int sample(unsigned stream, int x, int y) {
        const int ix = floor4096(x), iy = floor4096(y);
        ++calls;
        if (ix == px[stream] && iy == py[stream]) ++same_cell;
        else if ((iy == py[stream] && (ix - 1 == px[stream] || ix + 1 == px[stream])) ||
                 (ix == px[stream] && (iy - 1 == py[stream] || iy + 1 == py[stream]))) {
            hashes += 2; ++adjacent;
        } else hashes += 4;
        px[stream] = ix; py[stream] = iy;
        return legacyNoise(x, y);
    }
};
struct RowCounted : Counted {
    void beginRow(int, int) {
        px[0] = px[1] = py[0] = py[1] = INT_MAX;
    }
    int sample(unsigned stream, int x, int y) {
        if (stream < 2) return Counted::sample(stream, x, y);
        ++calls; hashes += 4;
        return legacyNoise(x, y);
    }
};
template<class Noise> int field(Noise& n, int x, int y, int t) {
    const int wx = n.sample(0, x * 55 / 100 + t, y * 55 / 100 - t * 3 / 5) - 32768;
    const int wy = n.sample(1, x * 55 / 100 + 21299 - t * 7 / 10,
                             y * 55 / 100 + 5325 + t * 9 / 20) - 32768;
    x += wx * 13107 / 65536 + t * 3 / 10;
    y += wy * 13107 / 65536 - t * 9 / 50;
    const int a = n.sample(2, x, y);
    const int b = n.sample(3, x * 2 + x * 3 / 100 + 70042, y * 2 + y * 3 / 100 + 15155);
    const int c = n.sample(4, x * 4 + x * 11 / 100 + 21709, y * 4 + y * 11 / 100 + 122470);
    return (a * 55 + b * 30 + c * 15) / 100;
}
template<class Noise> void fill(std::vector<uint16_t>& out, int step, unsigned preset, uint32_t frame,
                                Noise& swirl, Noise& eddy) {
    const int zooms[] = {2, 4, 1}, zoom = zooms[preset];
    const int f = int(frame & 0xfffffu) * (preset == 1 ? 3 : 1) / (preset == 1 ? 4 : 1);
    const int cols = 320 / step + 1, rows = 240 / step + 1;
    for (int y = 0; y < rows; ++y) {
      swirl.beginRow(y * step * 4096 / (9 * zoom), f * 17);
      eddy.beginRow(y * step * 4096 / (4 * zoom) + 11878, f * 28);
      for (int x = 0; x < cols; ++x) {
        out[2 * (y * cols + x)] = uint16_t(field(swirl, x * step * 4096 / (9 * zoom),
                                               y * step * 4096 / (9 * zoom), f * 17));
        out[2 * (y * cols + x) + 1] = uint16_t(field(eddy, x * step * 4096 / (4 * zoom) + 31539,
                                                   y * step * 4096 / (4 * zoom) + 11878, f * 28));
      }
    }
}
template<class Noise> void fill(std::vector<uint16_t>& out, int step, unsigned preset, uint32_t frame) {
    Noise swirl, eddy;
    fill(out, step, preset, frame, swirl, eddy);
}

void correctness() {
    const int bounds[] = {INT_MIN, INT_MIN + 1, INT_MIN + 4095, -8193, -8192, -8191, -4097,
                          -4096, -4095, -17, -16, -15, -1, 0, 1, 15, 16, 17,
                          4095, 4096, 4097, 8191, 8192, 8193, INT_MAX - 4095, INT_MAX - 1, INT_MAX};
    vl::NoiseCellCache cache;
    for (const int x : bounds) for (const int y : bounds) {
        const int expected = legacyNoise(x, y);
        check(vl::valueNoiseReferenceQ12(x, y) == expected && vl::valueNoiseQ12(x, y) == expected &&
              cache.sample(x, y) == expected, "all signed coordinate extremes and discontinuous jumps");
    }
    bool random_ok = true, walks_ok = true;
    uint32_t rng = 23063;
    for (unsigned i = 0; i < 1000000; ++i) {
        // Signed mapping avoids implementation-defined uint32->int32 casts.
        const int x = int(random32(rng) & 0x7fffffffu) - 0x40000000;
        const int y = int(random32(rng) & 0x7fffffffu) - 0x40000000;
        const int expected = legacyNoise(x, y);
        random_ok &= vl::valueNoiseReferenceQ12(x, y) == expected &&
                     vl::valueNoiseQ12(x, y) == expected && cache.sample(x, y) == expected;
        if ((i & 1023u) == 0) cache.reset();
    }
    check(random_ok, "one million deterministic disjoint lattice coordinate pairs");
    for (const int dx : {-4096, -2048, -17, 0, 17, 2048, 4096})
        for (const int dy : {-4096, -2048, -17, 0, 17, 2048, 4096}) {
            int x = -127, y = 211;
            for (unsigned i = 0; i < 4096; ++i, x += dx, y += dy)
                walks_ok &= cache.sample(x, y) == legacyNoise(x, y);
        }
    check(walks_ok, "coherent walks exercise both signs and every neighbour reuse direction");
    bool row_ok = true;
    for (const int y : bounds) {
        vl::NoiseRowCache row(y);
        for (const int x : bounds) row_ok &= row.sample(x) == legacyNoise(x, y);
        for (int x = -32768; x < 32768; x += 17) row_ok &= row.sample(x) == legacyNoise(x, y);
        for (int x = 32768; x > -32768; x -= 17) row_ok &= row.sample(x) == legacyNoise(x, y);
    }
    check(row_ok, "row specialization exact for all extremes, both x directions and lattice crossings");
    for (const int step : {4, 8}) {
        const size_t count = size_t(320 / step + 1) * (240 / step + 1) * 2;
        std::vector<uint16_t> legacy(count), direct(count), cached(count);
        for (unsigned preset = 0; preset < 3; ++preset)
            for (const uint32_t frame : {0u, 1u, 17u, 137u, 2048u, 65535u, 1048575u, UINT32_MAX}) {
                fill<Legacy>(legacy, step, preset, frame); fill<Direct>(direct, step, preset, frame);
                fill<Cached>(cached, step, preset, frame);
                check(legacy == direct && legacy == cached, "full two-field oil graph exact over frame/phase extremes");
                fill<RowCached>(cached, step, preset, frame);
                check(legacy == cached, "row specialized warps retain full oil graph at phase extremes");
                fill<WarpCached>(cached, step, preset, frame);
                check(legacy == cached, "selective warp caches retain full oil graph at phase extremes");
            }
    }
}

void benchmark(int step, unsigned preset) {
    constexpr unsigned repeats = 41, backends = 5;
    using Fill = void (*)(std::vector<uint16_t>&, int, unsigned, uint32_t);
    const Fill functions[backends] = {fill<Legacy>, fill<Direct>, fill<Cached>, fill<WarpCached>, fill<RowCached>};
    const char* ids[backends] = {"oil_fields_legacy", "oil_fields_direct32", "oil_fields_cell_cache",
                                 "oil_fields_warp_cache", "oil_fields_row_cache"};
    const size_t bytes[backends] = {0, 0, 2 * sizeof(Cached), 2 * sizeof(WarpCached), 2 * sizeof(RowCached)};
    std::vector<uint16_t> pixels(size_t(320 / step + 1) * (240 / step + 1) * 2);
    std::vector<uint64_t> raw[backends];
    uint32_t hashes[backends] = {};
    for (unsigned i = 0; i < 5; ++i)
        for (unsigned mode = 0; mode < backends; ++mode) functions[mode](pixels, step, preset, 137);
    for (unsigned i = 0; i < repeats; ++i) {
        // Each repetition covers every backend; rotate who runs first so an
        // entire method is not measured in a different host-load time window.
        for (unsigned order = 0; order < backends; ++order) {
            const unsigned mode = (i + order) % backends;
            const auto start = std::chrono::steady_clock::now();
            functions[mode](pixels, step, preset, 137);
            const auto stop = std::chrono::steady_clock::now();
            raw[mode].push_back(uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(stop - start).count()));
            hashes[mode] = checksum(pixels);
        }
    }
    for (unsigned mode = 0; mode < backends; ++mode) {
        auto sorted = raw[mode]; std::sort(sorted.begin(), sorted.end());
        check(hashes[mode] == hashes[0], "all timed backends preserve output hash");
        std::printf("{\"kind\":\"visual_noise_benchmark\",\"scope\":\"HOST_NATIVE\",\"id\":\"%s\","
                    "\"step\":%d,\"preset\":%u,\"values\":%zu,\"cache_bytes\":%zu,\"iterations\":%u,"
                    "\"median_ns\":%llu,\"p95_ns\":%llu,\"maximum_ns\":%llu,\"output_hash\":\"%08x\",\"raw_ns\":[",
                    ids[mode], step, preset, pixels.size(), bytes[mode], repeats,
                    (unsigned long long)sorted[repeats / 2], (unsigned long long)sorted[size_t(std::ceil(repeats * .95)) - 1],
                    (unsigned long long)sorted.back(), hashes[mode]);
        for (size_t i = 0; i < raw[mode].size(); ++i)
            std::printf("%s%llu", i ? "," : "", (unsigned long long)raw[mode][i]);
        std::puts("]}");
    }
}
void counts(int step, unsigned preset) {
    Counted swirl, eddy;
    RowCounted selected_swirl, selected_eddy;
    std::vector<uint16_t> pixels(size_t(320 / step + 1) * (240 / step + 1) * 2);
    fill(pixels, step, preset, 137, swirl, eddy);
    fill(pixels, step, preset, 137, selected_swirl, selected_eddy);
    std::printf("{\"kind\":\"noise_hash_work\",\"step\":%d,\"preset\":%u,\"calls\":%u,"
                "\"scalar_hashes\":%u,\"cached_hashes\":%u,\"selected_row_hashes\":%u,\"same_cell\":%u,\"adjacent_cell\":%u}\n",
                step, preset, swirl.calls + eddy.calls, 4 * (swirl.calls + eddy.calls),
                swirl.hashes + eddy.hashes, selected_swirl.hashes + selected_eddy.hashes,
                swirl.same_cell + eddy.same_cell, swirl.adjacent + eddy.adjacent);
}
} // namespace

int main() {
    std::printf("{\"kind\":\"identity\",\"scope\":\"HOST_NATIVE\",\"compiler\":\"%s\","
                "\"clock\":\"steady_clock nanoseconds\",\"target_timing\":\"NOT-RUN\",\"warmups\":5,\"order\":\"rotate_backends_per_repetition\"}\n", __VERSION__);
    correctness();
    if (!failures) for (const int step : {4, 8}) for (unsigned preset = 0; preset < 3; ++preset) {
        benchmark(step, preset);
        counts(step, preset);
    }
    std::printf("{\"kind\":\"summary\",\"checks\":%u,\"failures\":%u,\"noise_cache_bytes\":%zu}\n",
                checks, failures, sizeof(vl::NoiseCellCache));
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
