#include "jungle_scene.h"
#include "visions/scene.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>

namespace {
using namespace visions;
using namespace visions::population::jungle_candidate;

bool savePpm(const std::filesystem::path& path, const std::vector<uint16_t>& pixels) {
  std::ofstream out(path, std::ios::binary);
  if (!out) return false;
  out << "P6\n320 240\n255\n";
  for (uint16_t c : pixels) {
    const uint8_t rgb[3] = {uint8_t(((c >> 11) & 31u) * 255u / 31u),
                            uint8_t(((c >> 5) & 63u) * 255u / 63u),
                            uint8_t((c & 31u) * 255u / 31u)};
    out.write(reinterpret_cast<const char*>(rgb), sizeof(rgb));
  }
  return bool(out);
}

void renderRows(Scene& scene, const RenderContext& rc, std::vector<uint16_t>& pixels) {
  for (int y = 0; y < kHeight; ++y)
    scene.renderSpan(0, y, kWidth, pixels.data() + size_t(y) * kWidth, rc);
}

uint64_t pixelHash(const std::vector<uint16_t>& pixels) {
  uint64_t h = 14695981039346656037ull;
  for (uint16_t p : pixels) {
    h ^= uint8_t(p); h *= 1099511628211ull;
    h ^= uint8_t(p >> 8); h *= 1099511628211ull;
  }
  return h;
}

struct Result {
  std::vector<uint64_t> micros;
  uint64_t initial_hash = 0;
  uint64_t hash = 0;
};

Result render(unsigned preset, float speed, float eye, int horizon,
              const std::filesystem::path& image_path) {
  Scene* scene = makeJungleScene();
  if (!scene) throw std::runtime_error("scene allocation failed");
  const size_t arena_words = (scene->info().state_bytes + sizeof(std::max_align_t) - 1u) / sizeof(std::max_align_t);
  std::vector<std::max_align_t> memory(arena_words);
  Arena arena(memory.data(), memory.size() * sizeof(std::max_align_t));
  if (!scene->init(arena, 0x4a554e47u, preset) || arena.failed())
    throw std::runtime_error("scene init/arena allocation failed");
  if (arena.used() != scene->info().state_bytes)
    throw std::runtime_error("scene arena use differs from the declared state budget");
  Palette palette{};
  RenderContext rc{palette, Parameters{speed, eye}, int16_t(horizon)};
  std::vector<uint16_t> pixels(size_t(kWidth) * size_t(kHeight));
  Result result;
  for (uint32_t i = 0; i < 210; ++i) {
    FrameContext fc{};
    fc.frame = i;
    fc.time_ms = i * 16u;
    fc.params = Parameters{speed, eye};
    fc.horizon_row = int16_t(horizon);
    const auto begin = std::chrono::steady_clock::now();
    scene->update(fc);
    renderRows(*scene, rc, pixels);
    if (i == 0) result.initial_hash = pixelHash(pixels);
    const auto end = std::chrono::steady_clock::now();
    if (i >= 10) result.micros.push_back(uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count()));
  }
  result.hash = pixelHash(pixels);
  if (!savePpm(image_path, pixels)) throw std::runtime_error("failed to write " + image_path.string());
  delete scene;
  return result;
}

void renderAnimation(const std::filesystem::path& out) {
  constexpr unsigned kWarmupUpdates = 160u;
  constexpr unsigned kSequenceFrames = 12u;
  constexpr unsigned kFrameDelayMs = 83u;
  const std::filesystem::path motion_dir = out / "motion";
  std::filesystem::create_directories(motion_dir);
  Scene* scene = makeJungleScene();
  if (!scene) throw std::runtime_error("animation scene allocation failed");
  const size_t arena_words = (scene->info().state_bytes + sizeof(std::max_align_t) - 1u) / sizeof(std::max_align_t);
  std::vector<std::max_align_t> memory(arena_words);
  Arena arena(memory.data(), memory.size() * sizeof(std::max_align_t));
  constexpr float speed = 0.52f, eye = 0.58f;
  constexpr int horizon = 60;
  if (!scene->init(arena, 0x4a554e47u, 0u) || arena.failed() || arena.used() != scene->info().state_bytes)
    throw std::runtime_error("animation scene init/arena allocation failed");
  Palette palette{};
  RenderContext rc{palette, Parameters{speed, eye}, int16_t(horizon)};
  std::vector<uint16_t> pixels(size_t(kWidth) * size_t(kHeight));
  FrameContext fc{};
  fc.params = Parameters{speed, eye};
  fc.horizon_row = int16_t(horizon);
  for (unsigned i = 0; i < kWarmupUpdates; ++i) {
    fc.frame = i;
    fc.time_ms = i * 16u;
    scene->update(fc);
  }
  uint64_t first_hash = 0, last_hash = 0;
  std::array<uint64_t, kSequenceFrames> hashes{};
  for (unsigned i = 0; i < kSequenceFrames; ++i) {
    if (i != 0u) {
      fc.frame = kWarmupUpdates - 1u + i;
      fc.time_ms = fc.frame * 16u;
      scene->update(fc);
    }
    renderRows(*scene, rc, pixels);
    hashes[i] = pixelHash(pixels);
    if (i == 0u) first_hash = hashes[i];
    last_hash = hashes[i];
    const auto path = motion_dir / ("frame-" + std::to_string(160u + i) + ".ppm");
    if (!savePpm(path, pixels)) throw std::runtime_error("failed to write motion frame " + path.string());
  }
  for (unsigned i = 1; i < kSequenceFrames; ++i)
    if (hashes[i] == hashes[i - 1u]) throw std::runtime_error("consecutive motion frames unexpectedly match");
  delete scene;
  std::cout << "animation frames=" << kSequenceFrames << " native=320x240 duration_ms=" << kFrameDelayMs
            << " first_hash=" << std::hex << first_hash << " last_hash=" << last_hash << std::dec
            << " ppm_dir=" << motion_dir.string() << "\n";
}

uint64_t percentile(std::vector<uint64_t> values, unsigned numerator, unsigned denominator) {
  std::sort(values.begin(), values.end());
  const size_t index = std::min(values.size() - 1u, (values.size() * numerator + denominator - 1u) / denominator - 1u);
  return values[index];
}
}

int main(int argc, char** argv) {
  try {
    const std::filesystem::path out = argc > 1 ? argv[1] : "jungle-previews";
    std::filesystem::create_directories(out);
    std::cout << "candidate=VERDANT SINK native=320x240 arena=101376 max_depth=56 depth_step=2 tree_sprites=80\n";
    std::cout << "work_bounds insertion_shifts_le=" << 80u * 24u
              << " sprite_pixel_writes_le=" << 24u * 11974u << "\n";
    uint64_t mosslight_hash = 0;
    std::array<uint64_t, 3> palette_hashes{};
    for (unsigned preset = 0; preset < 3; ++preset) {
      const std::string name = preset == 0 ? "mosslight" : preset == 1 ? "amberbreak" : "deep-cyan";
      const auto path = out / (name + ".ppm");
      const Result result = render(preset, 0.52f, 0.58f, 60, path);
      palette_hashes[preset] = result.hash;
      if (preset == 0) mosslight_hash = result.hash;
      if (result.initial_hash == result.hash) throw std::runtime_error(name + " did not animate over the sampled route");
      std::cout << name << " samples=" << result.micros.size()
                << " host_median_us=" << percentile(result.micros, 50, 100)
                << " host_p95_us=" << percentile(result.micros, 95, 100)
                << " host_max_us=" << *std::max_element(result.micros.begin(), result.micros.end())
                << " animated=" << (result.initial_hash != result.hash)
                << " frame_hash=" << std::hex << result.hash << std::dec
                << " ppm=" << path.string() << "\n";
    }
    const Result low = render(0, 0.52f, 0.18f, 72, out / "camera-low.ppm");
    const Result mid = render(0, 0.52f, 0.55f, 72, out / "camera-mid.ppm");
    const Result high = render(0, 0.52f, 0.92f, 72, out / "camera-high.ppm");
    const Result horizon32 = render(0, 0.52f, 0.58f, 32, out / "horizon-row-32.ppm");
    const Result horizon60 = render(0, 0.52f, 0.58f, 60, out / "horizon-row-60.ppm");
    const Result horizon112 = render(0, 0.52f, 0.58f, 112, out / "horizon-row-112.ppm");
    const Result repeat = render(0, 0.52f, 0.58f, 60, out / "mosslight-repeat.ppm");
    if (palette_hashes[0] == palette_hashes[1] || palette_hashes[1] == palette_hashes[2] || palette_hashes[0] == palette_hashes[2])
      throw std::runtime_error("palette variants did not produce distinct native frames");
    if (low.hash == mid.hash || mid.hash == high.hash || horizon32.hash == horizon60.hash ||
        horizon60.hash == horizon112.hash || repeat.hash != mosslight_hash)
      throw std::runtime_error("camera/framing variation or deterministic replay failed");
    std::cout << "eye_compare row=72 low_hash=" << std::hex << low.hash
              << " mid_hash=" << mid.hash << " high_hash=" << high.hash << std::dec
              << " changed=" << (low.hash != high.hash) << "\n"
              << "horizon_compare eye=0.58 row32=" << std::hex << horizon32.hash
              << " row60=" << horizon60.hash << " row112=" << horizon112.hash << std::dec
              << " changed=" << (horizon32.hash != horizon112.hash)
              << " (higher horizon row is a steeper downward framing)\n"
              << "determinism mosslight=" << std::boolalpha
              << (repeat.hash == mosslight_hash) << " repeat_hash=" << std::hex
              << repeat.hash << std::dec << "\n";
    renderAnimation(out);
    return 0;
  } catch (const std::exception& e) {
    std::cerr << "jungle preview failed: " << e.what() << "\n";
    return 1;
  }
}
