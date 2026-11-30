#include "../../src/mask_kernels.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr int kWidth = 320;
constexpr int kHeight = 240;
constexpr size_t kPixels = static_cast<size_t>(kWidth) * kHeight;
constexpr size_t kPlaneBytes = kPixels / 8;
constexpr std::array<int, 8> kPhases = {0, 1, 2, 4, 8, 16, 25, 50};

int mod100(int value) {
    const int remainder = value % 100;
    return remainder < 0 ? remainder + 100 : remainder;
}

// Strictly positive half-cycle of cos(2*pi*phase/100); exact integer
// threshold. Both zero crossings are assigned false, preserving cosine's
// even symmetry for the exact sampled alias comparison.
bool cosPositive(int phase) {
    const int p = mod100(phase);
    return p < 25 || p > 75;
}

void setBit(std::vector<uint8_t>& plane, size_t pixel, bool value) {
    if (!value) return;
    plane[pixel >> 3] |= static_cast<uint8_t>(1U << (pixel & 7U));
}

bool getBit(const std::vector<uint8_t>& plane, size_t pixel) {
    return (plane[pixel >> 3] & static_cast<uint8_t>(1U << (pixel & 7U))) != 0;
}

std::vector<uint8_t> pgm(const std::vector<uint8_t>& values) {
    std::vector<uint8_t> bytes;
    const std::string header = "P5\n320 240\n255\n";
    bytes.insert(bytes.end(), header.begin(), header.end());
    for (uint8_t value : values) bytes.push_back(value ? 255 : 0);
    return bytes;
}

void writeBytes(const std::filesystem::path& path, const std::vector<uint8_t>& bytes) {
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!out) throw std::runtime_error("write failed: " + path.string());
}

uint8_t expand5(uint32_t value) { return static_cast<uint8_t>((value << 3) | (value >> 2)); }
uint8_t expand6(uint32_t value) { return static_cast<uint8_t>((value << 2) | (value >> 4)); }

void writePpm565(const std::filesystem::path& path, const std::vector<uint16_t>& pixels) {
    std::ofstream out(path, std::ios::binary);
    out << "P6\n320 240\n255\n";
    for (uint16_t pixel : pixels) {
        const uint8_t rgb[] = {
            expand5((pixel >> 11) & 31U),
            expand6((pixel >> 5) & 63U),
            expand5(pixel & 31U),
        };
        out.write(reinterpret_cast<const char*>(rgb), sizeof(rgb));
    }
    if (!out) throw std::runtime_error("write failed: " + path.string());
}

void writePpmRgb(const std::filesystem::path& path, const std::vector<uint8_t>& pixels) {
    std::ofstream out(path, std::ios::binary);
    out << "P6\n320 240\n255\n";
    out.write(reinterpret_cast<const char*>(pixels.data()), static_cast<std::streamsize>(pixels.size()));
    if (!out) throw std::runtime_error("write failed: " + path.string());
}

struct Planes {
    std::array<std::vector<uint8_t>, 4> storage;
    std::array<const uint8_t*, 4> read{};

    Planes() {
        for (auto& plane : storage) plane.assign(kPlaneBytes, 0);
        for (size_t i = 0; i < storage.size(); ++i) read[i] = storage[i].data();
    }
};

void fillPlanes(Planes& planes, int phase) {
    for (auto& plane : planes.storage) std::fill(plane.begin(), plane.end(), 0);
    for (int y = 0; y < kHeight; ++y) {
        for (int x = 0; x < kWidth; ++x) {
            const size_t i = static_cast<size_t>(y) * kWidth + x;
            // A is at (0.50, 0.00) cycles/pixel (the horizontal Nyquist line).
            const bool a = cosPositive(50 * x);
            // B is at (0.49, 0.01) cycles/pixel. Its fundamental difference
            // from A is (-0.01, +0.01), with a 70.71 px beat wavelength.
            const bool b = cosPositive(49 * x + y + phase);
            setBit(planes.storage[0], i, a);
            setBit(planes.storage[1], i, b);
            setBit(planes.storage[2], i, a && b);
            setBit(planes.storage[3], i, a != b);
        }
    }
}

std::vector<uint16_t> makeBase() {
    std::vector<uint16_t> base(kPixels);
    for (int y = 0; y < kHeight; ++y) {
        for (int x = 0; x < kWidth; ++x) {
            const uint16_t r = static_cast<uint16_t>((x * 31) / (kWidth - 1));
            const uint16_t g = static_cast<uint16_t>((y * 63) / (kHeight - 1));
            const uint16_t b = static_cast<uint16_t>(((x + y) * 31) / (kWidth + kHeight - 2));
            base[static_cast<size_t>(y) * kWidth + x] = static_cast<uint16_t>((r << 11) | (g << 5) | b);
        }
    }
    return base;
}

void writeAnalogExamples(const std::filesystem::path& outdir) {
    std::vector<uint8_t> sum(kPixels * 3), product(kPixels * 3);
    for (int y = 0; y < kHeight; ++y) {
        for (int x = 0; x < kWidth; ++x) {
            const double phase_a = 2.0 * 3.14159265358979323846 * (0.50 * x);
            const double phase_b = 2.0 * 3.14159265358979323846 * (0.49 * x + 0.01 * y);
            const double ca = std::cos(phase_a);
            const double cb = std::cos(phase_b);
            const uint8_t sum_gray = static_cast<uint8_t>(std::lround(255.0 * (0.5 + 0.25 * (ca + cb))));
            const uint8_t product_gray = static_cast<uint8_t>(std::lround(255.0 * (0.5 + 0.5 * ca * cb)));
            const size_t i = (static_cast<size_t>(y) * kWidth + x) * 3U;
            sum[i] = sum[i + 1U] = sum[i + 2U] = sum_gray;
            product[i] = product[i + 1U] = product[i + 2U] = product_gray;
        }
    }
    writePpmRgb(outdir / "analog-sum.ppm", sum);
    writePpmRgb(outdir / "analog-product.ppm", product);
}

void writeSubNyquistExamples(const std::filesystem::path& outdir) {
    std::vector<uint8_t> a(kPixels), b(kPixels), bxor(kPixels);
    std::vector<uint8_t> product(kPixels * 3U);
    for (int y = 0; y < kHeight; ++y) {
        for (int x = 0; x < kWidth; ++x) {
            const size_t pixel = static_cast<size_t>(y) * kWidth + x;
            const bool positive_a = cosPositive(40 * x);       // kA=(0.40, 0)
            const bool positive_b = cosPositive(39 * x + y);  // kB=(0.39, 0.01)
            a[pixel] = static_cast<uint8_t>(positive_a);
            b[pixel] = static_cast<uint8_t>(positive_b);
            bxor[pixel] = static_cast<uint8_t>(positive_a != positive_b);

            const double phase_a = 2.0 * 3.14159265358979323846 * (0.40 * x);
            const double phase_b = 2.0 * 3.14159265358979323846 * (0.39 * x + 0.01 * y);
            const double value = 0.5 + 0.5 * std::cos(phase_a) * std::cos(phase_b);
            const uint8_t gray = static_cast<uint8_t>(std::lround(255.0 * value));
            const size_t rgb = pixel * 3U;
            product[rgb] = product[rgb + 1U] = product[rgb + 2U] = gray;
        }
    }
    writeBytes(outdir / "subnyquist-a.pgm", pgm(a));
    writeBytes(outdir / "subnyquist-b.pgm", pgm(b));
    writeBytes(outdir / "subnyquist-xor.pgm", pgm(bxor));
    writePpmRgb(outdir / "subnyquist-analog-product.ppm", product);
}
} // namespace

int main(int argc, char** argv) {
    try {
        const std::filesystem::path outdir = argc > 1 ? argv[1] : "generated";
        std::filesystem::create_directories(outdir);
        const std::vector<uint16_t> base = makeBase();
        std::array<std::vector<uint8_t>, 2> alias_checks;
        bool alias_equal = true;
        bool kernel_equal = true;
        std::ofstream metrics(outdir / "native-checks.csv");
        metrics << "phase_units,alias_pixel_differences,reference_fast_equal\n";

        for (int phase : kPhases) {
            Planes planes;
            fillPlanes(planes, phase);
            std::vector<uint8_t> a(kPixels), b(kPixels), band(kPixels), bxor(kPixels), bor(kPixels), anotb(kPixels);
            std::vector<uint8_t> balias(kPixels);
            for (int y = 0; y < kHeight; ++y) {
                for (int x = 0; x < kWidth; ++x) {
                    const size_t i = static_cast<size_t>(y) * kWidth + x;
                    a[i] = getBit(planes.storage[0], i);
                    b[i] = getBit(planes.storage[1], i);
                    const bool alias = cosPositive(51 * x - y - phase);
                    balias[i] = alias;
                    band[i] = static_cast<uint8_t>(a[i] && b[i]);
                    bxor[i] = static_cast<uint8_t>(a[i] != b[i]);
                    bor[i] = static_cast<uint8_t>(a[i] || b[i]);
                    anotb[i] = static_cast<uint8_t>(a[i] && !b[i]);
                }
            }
            size_t alias_diffs = 0;
            for (size_t i = 0; i < kPixels; ++i) alias_diffs += (b[i] != balias[i]);
            alias_equal &= alias_diffs == 0;

            const std::string suffix = phase < 10 ? "0" + std::to_string(phase) : std::to_string(phase);
            if (phase == 0) {
                writeBytes(outdir / "field-a.pgm", pgm(a));
                writeBytes(outdir / "field-b.pgm", pgm(b));
                writeBytes(outdir / "field-b-alias.pgm", pgm(balias));
                writeBytes(outdir / "logic-and.pgm", pgm(band));
                writeBytes(outdir / "logic-xor.pgm", pgm(bxor));
                writeBytes(outdir / "logic-or.pgm", pgm(bor));
                writeBytes(outdir / "logic-a-not-b.pgm", pgm(anotb));
            }

            std::vector<uint16_t> reference(kPixels), fast(kPixels);
            vl::applyMaskPlanesReference(base.data(), reference.data(), planes.read.data(), 0, kPixels, 4);
            vl::applyMaskPlanesFast(base.data(), fast.data(), planes.read.data(), 0, kPixels, 4);
            const bool same = reference == fast;
            kernel_equal &= same;
            writePpm565(outdir / ("shader-phase-" + suffix + ".ppm"), reference);
            metrics << phase << ',' << alias_diffs << ',' << (same ? "PASS" : "FAIL") << '\n';
        }
        writeAnalogExamples(outdir);
        writeSubNyquistExamples(outdir);
        metrics.close();
        std::ostringstream result;
        result << "scene=320x240 RGB565 host model; no target display capture\n"
               << "alias_B0_k=(0.49,0.01); alias_B1_k=(0.51,-0.01); exact_sample_equality=" << (alias_equal ? "PASS" : "FAIL") << '\n'
               << "mask_kernel_reference_fast=" << (kernel_equal ? "PASS" : "FAIL") << '\n'
               << "phase_units=0,1,2,4,8,16,25,50; binary threshold=cos-positive, quarter-cycle ties explicit\n"
               << "operations: AND=A&B, XOR=A^B, OR=A|B, A_NOT_B=A&~B\n"
               << "mask slots: A=invert, B=halfshade, A&B=blue tint, A^B=green xor\n"
               << "separate phase-average probe: sub-Nyquist A=(0.40,0), B=(0.39,0.01), same delta-k\n";
        if (!alias_equal || !kernel_equal) return 2;
        std::ofstream result_file(outdir / "native-result.txt");
        result_file << result.str();
        if (!result_file) throw std::runtime_error("write failed: native-result.txt");
        std::cout << result.str();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
