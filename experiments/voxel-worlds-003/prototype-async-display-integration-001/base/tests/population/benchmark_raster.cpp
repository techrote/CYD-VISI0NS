#include "visions/app.h"
#include "visions/population/common.h"
#include "visions/population/reaction_diffusion.h"
#include "visions/population/morphogen_raster.h"
#include <array>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
using namespace visions;
using Raster = void (*)(const uint8_t*, const Palette&, int, int, int, uint16_t*);
volatile uint64_t sink = 0;
void frame(Raster raster, const uint8_t* field, const Palette& palette, int span, uint16_t* image) {
  for (int y = 0; y < kHeight; ++y) for (int x = 0; x < kWidth; x += span) {
    raster(field, palette, x, y, std::min(span, kWidth - x), image + y * kWidth + x);
  }
}
double sample(Raster raster, const uint8_t* field, const Palette& palette, int span, uint16_t* image) {
  constexpr int Repeats = 12;
  const auto start = std::chrono::steady_clock::now();
  for (int n = 0; n < Repeats; ++n) {
    frame(raster, field, palette, span, image);
    sink = sink ^ uint64_t(image[(n * 7919) % (kWidth * kHeight)]);
  }
  return std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start).count() / Repeats;
}
void emitTimes(const char* name, std::array<double, 9> times) {
  std::sort(times.begin(), times.end());
  std::cout << '"' << name << "\":{\"minimum_us\":" << times.front()
            << ",\"median_us\":" << times[4] << ",\"maximum_us\":" << times.back() << '}';
}
} // namespace
int main() {
  try {
    constexpr int W = 112, H = 84, N = W * H;
    constexpr uint32_t Seed = 0x4d4f5250u;
    const int feeds[3] = {143, 150, 220}, kills[3] = {246, 266, 250};
    std::cout << std::setprecision(10);
    std::cout << "{\"event\":\"method\",\"scope\":\"native-host diagnostic; no physical ESP32 timing\","
      "\"source_sha\":\"" << VISIONS_SOURCE_SHA << "\",\"kernel\":\"q15-rounded\","
      "\"simulation_width\":112,\"simulation_height\":84,\"seed\":" << Seed << ','
      << "\"warm_microsteps\":180,\"updates\":600,\"microsteps_per_update\":4,"
      "\"timing_groups\":9,\"frames_per_group\":12,\"order\":\"alternating reference/rolling\","
      "\"temporary_arena_bytes\":0,\"target_qualification\":\"NOT-RUN\"}\n";
    for (unsigned preset = 0; preset < 3; ++preset) {
      std::vector<uint16_t> u(N), v(N), nu(N), nv(N), reference(kWidth * kHeight), rolling(kWidth * kHeight);
      std::vector<uint8_t> field(N);
      population::seedMorphogenQ12(u.data(), v.data(), W, H, Seed, preset);
      for (int i = 0; i < N; ++i) { u[size_t(i)] = uint16_t(u[size_t(i)] * 8u); v[size_t(i)] = uint16_t(v[size_t(i)] * 8u); }
      for (int step = 0; step < 2580; ++step) {
        population::grayScottQ15Rounded(u.data(), v.data(), nu.data(), nv.data(), W, H, feeds[preset], kills[preset], preset == 2 ? 96 : 128);
        u.swap(nu); v.swap(nv);
      }
      for (int i = 0; i < N; ++i) field[size_t(i)] = uint8_t(std::min(255, int(v[size_t(i)]) * 255 / 13600));
      Palette palette{}; makePalette(2, palette);
      for (int span : {1, 8, 16, 64, 320}) {
        frame(population::morphogenRasterReference, field.data(), palette, span, reference.data());
        frame(population::morphogenRasterRolling, field.data(), palette, span, rolling.data());
        if (reference != rolling) throw std::runtime_error("Raster benchmark has unequal image quality");
        std::array<double, 9> reference_times{}, rolling_times{};
        for (size_t group = 0; group < reference_times.size(); ++group) {
          if (group & 1u) {
            rolling_times[group] = sample(population::morphogenRasterRolling, field.data(), palette, span, rolling.data());
            reference_times[group] = sample(population::morphogenRasterReference, field.data(), palette, span, reference.data());
          } else {
            reference_times[group] = sample(population::morphogenRasterReference, field.data(), palette, span, reference.data());
            rolling_times[group] = sample(population::morphogenRasterRolling, field.data(), palette, span, rolling.data());
          }
        }
        if (reference != rolling) throw std::runtime_error("Timed raster output changed");
        std::cout << "{\"event\":\"raster\",\"preset\":" << preset << ",\"span\":" << span
                  << ",\"frame_hash\":\"" << std::hex << hashBytes(reference.data(), reference.size() * sizeof(uint16_t))
                  << std::dec << "\",\"equivalent\":true,";
        emitTimes("reference", reference_times); std::cout << ','; emitTimes("rolling", rolling_times); std::cout << "}\n";
      }
    }
    return 0;
  } catch (const std::exception& error) { std::cerr << "FAIL: " << error.what() << '\n'; return 1; }
}
