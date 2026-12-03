#include "shader_flow_block_cache.h"

#include <cstdio>
#include <cstdlib>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

int main(int argc, char** argv) {
#ifdef _WIN32
  _setmode(_fileno(stdout), _O_BINARY);
#endif
  if (argc != 6) return 2;
  const int effect = std::atoi(argv[1]);
  const uint32_t frame = static_cast<uint32_t>(std::strtoul(argv[2], nullptr, 10));
  const cyd_shader_flow_block_cache::Controls controls = {
      static_cast<uint8_t>(std::atoi(argv[3])),
      static_cast<uint8_t>(std::atoi(argv[4])),
      static_cast<uint8_t>(std::atoi(argv[5]))};
  static uint16_t pixels[cyd_shader_flow_block_cache::kPixels];
  cyd_shader_flow_block_cache::renderFrame(
      static_cast<cyd_shader_flow_block_cache::Effect>(effect), controls, frame, pixels);
  return std::fwrite(pixels, sizeof(uint16_t),
                     cyd_shader_flow_block_cache::kPixels, stdout) ==
                 cyd_shader_flow_block_cache::kPixels
             ? 0
             : 3;
}

