#include "visions/app.h"
#include "visions/population/common.h"
#include "visions/population/reaction_diffusion.h"
#include "visions/population/cellular.h"
#include "visions/population/chemotaxis.h"
#include <array>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace visions;
void require(bool okay, const char* why) { if (!okay) throw std::runtime_error(why); }
void render(const Scene& scene, std::vector<uint16_t>& image, const RenderContext& context) {
  for (int y = 0; y < 240; ++y) scene.renderSpan(0, y, 320, image.data() + y * 320, context);
}
void writePpm(const std::string& path, const std::vector<uint16_t>& image) {
  std::ofstream out(path, std::ios::binary); require(bool(out), "Cannot open preview output");
  out << "P6\n320 240\n255\n";
  for (uint16_t c : image) {
    const char pixel[3] = {char(((c >> 11) & 31) * 255 / 31), char(((c >> 5) & 63) * 255 / 63), char((c & 31) * 255 / 31)};
    out.write(pixel, 3);
  }
}
void testChemistry() {
  constexpr int w = 13, h = 11, n = w * h;
  std::array<uint16_t, n> u{}, v{}, nu{}, nv{};
  u.fill(4096);
  population::grayScottQ12(u.data(), v.data(), nu.data(), nv.data(), w, h, 143, 254);
  for (int i = 0; i < n; ++i) require(nu[i] == 4096 && nv[i] == 0, "Homogeneous Gray-Scott equilibrium changed");
  uint32_t rng = 435324u;
  for (int i = 0; i < n; ++i) { u[i] = uint16_t(random32(rng) % 4097); v[i] = uint16_t(random32(rng) % 4097); }
  // General random concentrations exercise overflow limits, clamping and the
  // periodic boundary at a width not divisible by any SIMD/packed word size.
  for (int step = 0; step < 300; ++step) {
    population::grayScottQ12(u.data(), v.data(), nu.data(), nv.data(), w, h, 100 + step % 80, 220 + step % 60);
    for (int i = 0; i < n; ++i) require(nu[i] <= 4096 && nv[i] <= 4096, "Chemistry escaped declared Q12 bounds");
    u.swap(nu); v.swap(nv);
  }
}
void testHighPrecisionChemistry() {
  constexpr int width = 13, height = 11, size = width * height;
  std::array<uint16_t, size> u{}, v{}, next_u{}, next_v{};
  uint32_t rng = 0x513135u;
  for (bool rounding : {false, true}) for (int diffusion : {0, 96, 128, 256}) {
    for (int trial = 0; trial < 20; ++trial) {
      for (int i = 0; i < size; ++i) { u[i] = uint16_t(random32(rng) % 32769u); v[i] = uint16_t(random32(rng) % 32769u); }
      u[0] = v[0] = 32768; u[1] = v[1] = 0;
      const int feed = trial == 0 ? 4096 : int(random32(rng) % 4097u);
      const int kill = trial == 0 ? 4096 : int(random32(rng) % 4097u);
      if (rounding) population::grayScottQ15Rounded(u.data(), v.data(), next_u.data(), next_v.data(), width, height, feed, kill, diffusion);
      else population::grayScottQ15(u.data(), v.data(), next_u.data(), next_v.data(), width, height, feed, kill, diffusion);
      const auto divide = [rounding](int64_t value, int64_t denominator) {
        if (rounding) value += value < 0 ? -(denominator / 2) : denominator / 2;
        return value / denominator;
      };
      for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        int64_t lu = 0, lv = 0;
        for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
          const int weight = !dx && !dy ? -20 : (!dx || !dy ? 4 : 1);
          const int at = ((y + dy + height) % height) * width + (x + dx + width) % width;
          lu += int64_t(weight) * u[at]; lv += int64_t(weight) * v[at];
        }
        const int at = y * width + x; const int64_t a = u[at], b = v[at];
        const int64_t reaction = divide(divide(a * b, 32768) * b, 32768);
        const int64_t na = a + divide(divide(lu, 20) * diffusion, 256) - reaction + divide(feed * (32768 - a), 4096);
        const int64_t nb = b + divide(divide(lv, 20) * diffusion, 512) + reaction - divide((feed + kill) * b, 4096);
        const auto bounded = [](int64_t value) { return uint16_t(std::max(int64_t(0), std::min(int64_t(32768), value))); };
        require(next_u[at] == bounded(na) && next_v[at] == bounded(nb), "Q15 chemistry differs from independent int64 stencil oracle");
      }
    }
  }
}
void testPackedCellular() {
  const std::array<std::array<int, 2>, 5> dimensions{{{{1, 1}}, {{1, 7}}, {{7, 5}}, {{16, 9}}, {{160, 120}}}};
  for (const auto& d : dimensions) for (bool neural : {false, true}) for (unsigned threshold : {1u, 2u, 3u, 8u}) {
    const int w = d[0], h = d[1], n = w * h;
    const size_t bytes = size_t((n + 3) / 4);
    std::vector<uint8_t> byte_cells(size_t(n), 0), byte_next(size_t(n), 0);
    std::vector<uint8_t> packed(bytes + 1, 0), next(bytes + 1, 0);
    packed[bytes] = next[bytes] = 0xa5;
    uint32_t rng = uint32_t(n) ^ 0x43594du;
    for (int i = 0; i < n; ++i) {
      const unsigned state = random32(rng) & 3u;
      byte_cells[size_t(i)] = uint8_t(state);
      packed[size_t(i >> 2)] |= uint8_t(state << ((i & 3) * 2));
    }
    for (int step = 0; step < 40; ++step) {
      // Independent unpacked oracle: literal neighbourhood enumeration rather
      // than the packed implementation's precomputed neighbour addresses.
      for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        const unsigned state = byte_cells[size_t(y * w + x)];
        unsigned active = 0;
        for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
          if (!dx && !dy) continue;
          const int nx = (x + dx + w) % w, ny = (y + dy + h) % h;
          if (byte_cells[size_t(ny * w + nx)] == 1u) ++active;
        }
        unsigned value = 0;
        if (state == 0) value = neural ? unsigned(active == threshold) : unsigned(active >= threshold);
        else if (state == 1) value = 2;
        else if (state == 2) value = neural ? 0u : 3u;
        byte_next[size_t(y * w + x)] = uint8_t(value);
      }
      population::excitablePackedStep(packed.data(), next.data(), w, h, threshold, neural);
      for (int i = 0; i < n; ++i) require(((next[size_t(i >> 2)] >> ((i & 3) * 2)) & 3u) == byte_next[size_t(i)], "Packed excitable state diverged from byte oracle");
      require(next[bytes] == 0xa5 && packed[bytes] == 0xa5, "Packed automaton exceeded exact byte budget");
      packed.swap(next); byte_cells.swap(byte_next);
    }
  }
}
void testSineApproximation() {
  double maximum = 0;
  for (uint32_t phase = 0; phase < 65536u; ++phase) {
    const double reference = 32767.0 * std::sin(double(phase) * 6.2831853071795864769 / 65536.0);
    maximum = std::max(maximum, std::abs(double(population::sine(phase)) - reference));
  }
  require(maximum <= 4.0, "Population LUT exceeded four Q15 units of absolute error");
  std::cout << "Population sine: exhaustive 65536 phases, maximum absolute Q15 error=" << maximum << '\n';
}
void testTrailDiffusion() {
  for (const int width : {1, 3, 13, 160}) for (const int height : {1, 2, 17, 120}) {
    const size_t size = size_t(width * height);
    std::vector<uint8_t> input(size), next(size + 1);
    uint32_t rng = uint32_t(width * 7541 + height * 1233);
    for (auto& v : input) v = uint8_t(random32(rng));
    for (const uint8_t retention : {uint8_t(0), uint8_t(232), uint8_t(242), uint8_t(252), uint8_t(255)}) {
      next[size] = 0xa5;
      population::diffuseTrail8(input.data(), next.data(), width, height, retention);
      for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        uint64_t sum = 0;
        for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
          const int sx = (x + dx + width) % width, sy = (y + dy + height) % height;
          sum += input[size_t(sy * width + sx)];
        }
        require(next[size_t(y * width + x)] == sum * retention / (9u * 256u), "Trail diffusion differs from independent wide-accumulator oracle");
      }
      require(next[size] == 0xa5, "Trail diffusion exceeded payload");
    }
  }
}
void testScene(size_t index, unsigned preset, const std::string& gallery) {
  size_t count = 0;
  const SceneInfo& info = populationSceneInfo(count)[index];
  std::unique_ptr<Scene> scene(createPopulationScene(index));
  require(bool(scene), "Factory failed");
  std::vector<uint64_t> memory((info.state_bytes + 7u) / 8u + 2u, 0x123456789abcdef0ull);
  // Exercise both first-allocation and partial-admission failures. No failed
  // scene is rendered; its destructor must remain safe after any prefix of
  // successful Arena allocations.
  for (const size_t capacity : {size_t(0), info.state_bytes / 2u, info.state_bytes - 1u}) {
    Arena too_small(memory.data(), capacity);
    require(!scene->init(too_small, info.default_seed, preset), "Insufficient-capacity admission unexpectedly succeeded");
    require(too_small.failed(), "Rejected admission did not set Arena failure");
    scene.reset(createPopulationScene(index));
    require(bool(scene), "Factory failed after rejected admission");
  }
  Arena arena(memory.data(), info.state_bytes);
  require(scene->init(arena, info.default_seed, preset), "Declared scene resource budget insufficient");
  require(!arena.failed() && arena.used() <= info.state_bytes, "Arena admission failed");
  const size_t admitted = arena.used();
  Palette palette{}; makePalette(0, palette);
  RenderContext context{palette, {0.5f, 0.5f}};
  FrameContext f;
  std::vector<uint16_t> before(320 * 240), image(320 * 240), replay(320 * 240);
  render(*scene, before, context);
  for (uint32_t i = 0; i < 180; ++i) { f.frame = i; f.time_ms = i * 1000u / 60u; scene->update(f); }
  render(*scene, image, context);
  require(arena.used() == admitted, "Scene allocated from Arena after init");
  require(before != image, "Scene has no visible temporal change");
  const uint64_t state_hash = scene->stateHash();
  const uint64_t frame_hash = hashBytes(image.data(), image.size() * sizeof(uint16_t));
  // Arbitrary native-output spans must agree with a complete-row renderer,
  // and neither render order nor repeated presentation may mutate state.
  uint32_t random = 0x58455431u;
  std::array<uint16_t, 41> guarded{};
  for (int y = 239; y >= 0; --y) for (int x = 0; x < 320;) {
    const int run = std::min(320 - x, 1 + int(random32(random) % 37u));
    guarded.fill(0xa55a);
    scene->renderSpan(x, y, run, guarded.data() + 1, context);
    require(guarded[0] == 0xa55a && guarded[size_t(run + 1)] == 0xa55a, "renderSpan wrote beyond requested range");
    for (int k = 0; k < run; ++k) require(guarded[size_t(k + 1)] == image[size_t(y * 320 + x + k)], "Span partition changed image");
    x += run;
  }
  require(state_hash == scene->stateHash(), "Presentation mutated simulation state");
  require(memory[memory.size() - 1] == 0x123456789abcdef0ull, "Arena guard modified");
  if (!gallery.empty()) writePpm(gallery + "/" + info.id + "-" + std::to_string(preset) + ".ppm", image);
  scene.reset(); arena.reset(); scene.reset(createPopulationScene(index));
  require(scene->init(arena, info.default_seed, preset), "Replay init failed");
  for (uint32_t i = 0; i < 180; ++i) { f.frame = i; f.time_ms = i * 1000u / 60u; scene->update(f); }
  render(*scene, replay, context);
  require(replay == image && scene->stateHash() == state_hash, "Fixed-seed replay diverged");
  for (int corner = 0; corner < 4; ++corner) {
    f.params = {float(corner & 1), float((corner >> 1) & 1)};
    context.params = f.params;
    for (int i = 0; i < 8; ++i) { ++f.frame; scene->update(f); }
    render(*scene, replay, context);
  }
  std::cout << "{\"scene\":\"" << info.id << "\",\"preset\":" << preset << ",\"arena_bytes\":" << admitted
            << ",\"frame_hash\":\"" << std::hex << frame_hash << "\",\"state_hash\":\"" << state_hash << std::dec << "\",\"status\":\"PASS\"}\n";
}
} // namespace
int main(int argc, char** argv) {
  try {
    std::string gallery;
    if (argc == 3 && std::string(argv[1]) == "--gallery") gallery = argv[2];
    else if (argc != 1) throw std::runtime_error("Usage: population_tests [--gallery EXISTING_DIRECTORY]");
    testChemistry(); testHighPrecisionChemistry(); testPackedCellular(); testSineApproximation(); testTrailDiffusion();
    size_t count = 0; const SceneInfo* info = populationSceneInfo(count);
    require(count == 12, "Unexpected population count");
    std::set<std::string> ids;
    for (size_t i = 0; i < count; ++i) {
      require(ids.insert(info[i].id).second, "Duplicate scene ID");
      for (unsigned preset = 0; preset < 3; ++preset) testScene(i, preset, gallery);
    }
    require(createPopulationScene(count) == nullptr, "Out-of-range factory accepted");
    std::cout << "Population qualification: PASS (36 presets, replay, bounds, spans, admission, parameter corners, Q12 bounds, packed-byte oracle, trail-diffusion oracle, sine tolerance)\n";
    return 0;
  } catch (const std::exception& error) { std::cerr << "FAIL: " << error.what() << '\n'; return 1; }
}
