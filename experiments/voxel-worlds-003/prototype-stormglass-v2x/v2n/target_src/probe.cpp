// Minimal classic ESP32 compile/link probe; never packaged or flashed.
#include "visions/scene.h"

namespace visions { namespace population { Scene* makeStormglassV2n(); }}

void setup() {
  delete visions::population::makeStormglassV2n();
}

void loop() {}

#include "../src/stormglass_v2n.cpp"
#include "../../../../../src/population/sine.cpp"
