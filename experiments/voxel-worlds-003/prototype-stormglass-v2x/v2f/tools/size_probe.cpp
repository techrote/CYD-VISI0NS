#include "visions/scene.h"

#include <cstdio>

namespace visions { namespace population {
Scene* makeStormglassV2f();
size_t stormglassV2fObjectBytes();
}}

int main() {
  const size_t bytes = visions::population::stormglassV2fObjectBytes();
  std::printf("clean scene object bytes=%zu\n", bytes);
  return bytes < 2048u ? 0 : 1;
}