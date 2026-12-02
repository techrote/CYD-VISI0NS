#include "../src/material_cockpit.h"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <vector>

int main(int argc, char** argv) {
  const unsigned long tick = argc > 1 ? std::strtoul(argv[1], nullptr, 10) : 17UL;
  const char* path = argc > 2 ? argv[2] : "cockpit-t017.ppm";
  std::vector<uint16_t> pixels(
      static_cast<size_t>(vl::kCockpitSceneWidth) * vl::kCockpitSceneHeight);
  vl::renderCockpitScene(pixels.data(), 0, 0, vl::kCockpitSceneWidth,
                         vl::kCockpitSceneHeight, static_cast<uint32_t>(tick));
  std::ofstream out(path, std::ios::binary);
  if (!out) return 2;
  out << "P6\n" << vl::kCockpitSceneWidth << " " << vl::kCockpitSceneHeight
      << "\n255\n";
  for (uint16_t value : pixels) {
    const unsigned red = (value >> 11) & 31u;
    const unsigned green = (value >> 5) & 63u;
    const unsigned blue = value & 31u;
    const char rgb[3] = {
        static_cast<char>((red << 3) | (red >> 2)),
        static_cast<char>((green << 2) | (green >> 4)),
        static_cast<char>((blue << 3) | (blue >> 2))};
    out.write(rgb, sizeof(rgb));
  }
  if (!out) return 3;
  std::cout << path << " tick=" << tick << " size=320x240\n";
  return 0;
}
