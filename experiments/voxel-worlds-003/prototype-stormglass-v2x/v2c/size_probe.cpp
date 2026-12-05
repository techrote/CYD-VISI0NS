#include <cstddef>
#include <cstdio>

namespace visions { namespace population {
size_t stormglassV2cObjectBytes();
}}

int main() {
  std::printf("production scene object bytes=%zu\n",
              visions::population::stormglassV2cObjectBytes());
  return 0;
}
