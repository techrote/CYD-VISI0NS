// Independent kernel-scene gallery helper. The full app also supplies previews.
#include "visions/scene.h"
#include "visions/app.h"
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

int main(int argc, char** argv) {
  const bool hashes_only = argc == 2 && std::string(argv[1]) == "--hashes";
  if (argc != 2) { std::fprintf(stderr, "Usage: kernel-previews OUTPUT_DIRECTORY | --hashes\n"); return 2; }
  const std::filesystem::path output(argv[1]);
  if (!hashes_only) std::filesystem::create_directories(output);
  size_t count = 0; const auto* info = visions::kernelSceneInfo(count);
  visions::Palette palette; visions::makePalette(0, palette);
  const visions::RenderContext render{palette, {0.5f, 0.5f}};
  std::vector<uint16_t> frame(visions::kWidth * visions::kHeight);
  for (size_t index = 0; index < count; ++index) for (unsigned preset = 0; preset < 3; ++preset) {
    std::vector<uint8_t> memory(info[index].state_bytes);
    visions::Arena arena(memory.data(), memory.size());
    std::unique_ptr<visions::Scene> scene(visions::createKernelScene(index));
    if (!scene || !scene->init(arena, info[index].default_seed, preset)) return 1;
    for (unsigned tick = 0; tick <= 300; ++tick) {
      visions::FrameContext update; update.frame = tick; update.time_ms = tick * 1000u / 60u;
      scene->update(update);
      const bool still = tick == 60 || tick == 180 || tick == 300;
      const bool motion = preset == 0 && tick >= 60 && tick % 6 == 0;
      if (!still && !motion) continue;
      for (int y = 0; y < visions::kHeight; ++y)
        scene->renderSpan(0, y, visions::kWidth, frame.data() + y * visions::kWidth, render);
      if (hashes_only) {
        // Hash explicit RGB565 low/high bytes, independent of host endianness.
        uint64_t hash = 14695981039346656037ull;
        for (uint16_t color : frame) {
          const uint8_t bytes[] = {static_cast<uint8_t>(color), static_cast<uint8_t>(color >> 8)};
          hash = visions::hashBytes(bytes, sizeof(bytes), hash);
        }
        std::printf("{\"scene\":\"%s\",\"preset\":%u,\"update_calls\":%u,\"rgb565_le_fnv64\":\"%016llx\"}\n", info[index].id, preset, tick + 1, static_cast<unsigned long long>(hash));
        continue;
      }
      const auto path = output / (std::string(info[index].id) + "-p" + std::to_string(preset) + "-t" + std::to_string(tick) + ".ppm");
      FILE* file = std::fopen(path.string().c_str(), "wb");
      if (!file) return 1;
      std::fprintf(file, "P6\n320 240\n255\n");
      for (uint16_t c : frame) {
        const unsigned r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
        const unsigned char rgb[] = {static_cast<unsigned char>((r << 3) | (r >> 2)), static_cast<unsigned char>((g << 2) | (g >> 4)), static_cast<unsigned char>((b << 3) | (b >> 2))};
        if (std::fwrite(rgb, 1, 3, file) != 3) { std::fclose(file); return 1; }
      }
      std::fclose(file);
    }
  }
  return 0;
}
