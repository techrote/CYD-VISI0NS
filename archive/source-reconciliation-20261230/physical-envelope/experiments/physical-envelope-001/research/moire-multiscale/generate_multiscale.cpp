#include "../../src/mask_kernels.h"

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr int W = 320, H = 240;
constexpr size_t N = static_cast<size_t>(W) * H;
constexpr size_t PLANE_BYTES = N / 8;
constexpr int D = 1000;
constexpr std::array<int, 9> PHASES{0, 37, 125, 250, 333, 500, 667, 777, 900};

struct K { int x, y; const char* name; };
constexpr K BEAT_A{480, 0, "beat_a"};
constexpr K BEAT_B{470, 10, "beat_b"};
constexpr K BEAT_B_ALIAS{530, -10, "beat_b_alias"};
constexpr K HIGH_A{220, 90, "high_a"};
constexpr K HIGH_B{210, -70, "high_b"};
constexpr K HIGH_C{230, 50, "high_c"};
// Alias of the all-positive three-carrier fundamental: (0.66,0.07) ~ (0.34,-0.07).
constexpr K DIRECT_TARGET{340, -70, "direct_target"};

int mod(int value, int d = D) {
    const int r = value % d;
    return r < 0 ? r + d : r;
}

bool cos_positive(int phase) {
    const int p = mod(phase);
    // Exact rational threshold, both zero-crossings false.
    return p < D / 4 || p > 3 * D / 4;
}

bool field(K k, int x, int y, int phase) {
    return cos_positive(k.x * x + k.y * y + phase);
}

void put(std::vector<uint8_t>& plane, size_t i, bool value) {
    if (value) plane[i >> 3] |= static_cast<uint8_t>(1U << (i & 7U));
}

std::vector<uint8_t> gray(const std::vector<uint8_t>& binary) {
    std::vector<uint8_t> output(N);
    for (size_t i = 0; i < N; ++i) output[i] = binary[i] ? 255 : 0;
    return output;
}

void pgm(const std::filesystem::path& path, const std::vector<uint8_t>& values) {
    std::ofstream out(path, std::ios::binary);
    out << "P5\n" << W << ' ' << H << "\n255\n";
    out.write(reinterpret_cast<const char*>(values.data()), static_cast<std::streamsize>(values.size()));
    if (!out) throw std::runtime_error("PGM write failed: " + path.string());
}

uint8_t exp5(unsigned value) { return static_cast<uint8_t>((value << 3) | (value >> 2)); }
uint8_t exp6(unsigned value) { return static_cast<uint8_t>((value << 2) | (value >> 4)); }

void ppm565(const std::filesystem::path& path, const std::vector<uint16_t>& image) {
    std::ofstream out(path, std::ios::binary);
    out << "P6\n" << W << ' ' << H << "\n255\n";
    for (uint16_t p : image) {
        const uint8_t rgb[]{exp5((p >> 11) & 31U), exp6((p >> 5) & 63U), exp5(p & 31U)};
        out.write(reinterpret_cast<const char*>(rgb), 3);
    }
    if (!out) throw std::runtime_error("PPM write failed: " + path.string());
}

std::vector<uint16_t> base() {
    std::vector<uint16_t> result(N);
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        const unsigned r = static_cast<unsigned>((x * 31) / (W - 1));
        const unsigned g = static_cast<unsigned>((y * 63) / (H - 1));
        const unsigned b = static_cast<unsigned>(((x + y) * 31) / (W + H - 2));
        result[static_cast<size_t>(y) * W + x] = static_cast<uint16_t>((r << 11) | (g << 5) | b);
    }
    return result;
}

struct Case { const char* name; std::vector<uint8_t> bits; };

void make_case(const std::filesystem::path& out, int phase) {
    std::array<std::vector<uint8_t>, 4> carriers;
    for (auto& p : carriers) p.assign(N, 0);
    std::array<std::vector<uint8_t>, 9> logic;
    for (auto& p : logic) p.assign(N, 0);

    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        const size_t i = static_cast<size_t>(y) * W + x;
        const bool a = field(BEAT_A, x, y, 0);
        const bool b = field(BEAT_B, x, y, phase);
        const bool b_alias = field(BEAT_B_ALIAS, x, y, -phase);
        if (b != b_alias) throw std::runtime_error("sampled rational alias differs");
        const bool p = field(HIGH_A, x, y, phase);
        const bool q = field(HIGH_B, x, y, phase * 3);
        const bool r = field(HIGH_C, x, y, phase * 7);
        carriers[0][i] = static_cast<uint8_t>(a);
        carriers[1][i] = static_cast<uint8_t>(b);
        carriers[2][i] = static_cast<uint8_t>(p);
        carriers[3][i] = static_cast<uint8_t>(b_alias);
        const bool ab = a && b, axb = a != b;
        const bool parity3 = p != q != r;
        const bool and3 = p && q && r;
        const bool or3 = p || q || r;
        const bool xor_and = (p != q) && r;
        const bool and_xor = (p && q) != r;
        const bool xor_or = p != (q && r);
        // Direct thresholded reference for the all-positive fundamental. The
        // combined carrier phase is phase + 3*phase + 7*phase; conjugating the
        // real sampled alias negates that phase.
        const bool direct_target = field(DIRECT_TARGET, x, y, -phase * 11);
        for (size_t j = 0; j < logic.size(); ++j) {
            bool value = false;
            switch (j) {
            case 0: value = ab; break;
            case 1: value = axb; break;
            case 2: value = parity3; break;
            case 3: value = and3; break;
            case 4: value = or3; break;
            case 5: value = xor_and; break;
            case 6: value = and_xor; break;
            case 7: value = xor_or; break;
            case 8: value = direct_target; break;
            }
            logic[j][i] = static_cast<uint8_t>(value);
        }
    }

    static constexpr std::array<const char*, 4> carrier_names{"beat-a", "beat-b", "high-a", "beat-b-alias"};
    for (size_t i = 0; i < carriers.size(); ++i)
        pgm(out / (std::string("carrier-") + carrier_names[i] + "-phase-" + std::to_string(phase) + ".pgm"), gray(carriers[i]));
    static constexpr std::array<const char*, 9> names{"beat-and", "beat-xor", "parity3", "and3", "or3", "combo-xor", "combo-and-xor", "combo-xor-or", "direct-target"};
    std::array<const uint8_t*, 4> shader_read{};
    std::array<std::vector<uint8_t>, 4> shader_storage;
    // Four actual ordered modifier planes: A; B; A XOR C; A XOR B XOR C.
    for (auto& p : shader_storage) p.assign(PLANE_BYTES, 0);
    shader_read.fill(nullptr);
    for (size_t i = 0; i < N; ++i) {
        const int x = static_cast<int>(i % W), y = static_cast<int>(i / W);
        const bool a = field(BEAT_A, x, y, 0), b = field(BEAT_B, x, y, phase);
        const bool c = field(HIGH_C, x, y, phase * 7);
        const std::array<bool, 4> enables{a, b, a != c, (a != b) != c};
        for (size_t layer = 0; layer < 4; ++layer) put(shader_storage[layer], i, enables[layer]);
    }
    for (size_t layer = 0; layer < shader_storage.size(); ++layer) shader_read[layer] = shader_storage[layer].data();

    for (size_t j = 0; j < logic.size(); ++j)
        pgm(out / (std::string(names[j]) + "-phase-" + std::to_string(phase) + ".pgm"), gray(logic[j]));
    const double occupancy = static_cast<double>(std::count(logic[1].begin(), logic[1].end(), uint8_t{1})) / N;
    if (occupancy < 0.20 || occupancy > 0.80)
        throw std::runtime_error("unexpected sparse logical raster; check image bit packing");
    const auto original = base();
    std::vector<uint16_t> reference(N), fast(N);
    vl::applyMaskPlanesReference(original.data(), reference.data(), shader_read.data(), 0, N, 4);
    vl::applyMaskPlanesFast(original.data(), fast.data(), shader_read.data(), 0, N, 4);
    if (reference != fast) throw std::runtime_error("mask reference/fast mismatch");
    ppm565(out / (std::string("shader-4phase-") + std::to_string(phase) + ".ppm"), reference);
}
} // namespace

int main(int argc, char** argv) {
    try {
        if (argc != 2) throw std::runtime_error("usage: generate_multiscale OUTPUT_DIR");
        const std::filesystem::path out(argv[1]);
        std::filesystem::create_directories(out);
        for (int phase : PHASES) make_case(out, phase);
        std::ofstream meta(out / "native-checks.csv");
        meta << "phase,mask_layers,kernel_parity,alias_parity\n";
        for (int phase : PHASES) meta << phase << ",4,reference-fast-output-equal,all-pixel-alias-equal\n";
        std::cout << "PASS phases=" << PHASES.size() << " source=exact-rational-threshold reference-fast=equal target=NOT-RUN\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
