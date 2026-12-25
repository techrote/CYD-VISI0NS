// Minimal classic ESP32 build probe. Not a product application and never flashed.
#include "visions/scene.h"

namespace visions { namespace population { Scene* makeStormglassV2m(); }}

void setup() { delete visions::population::makeStormglassV2m(); }
void loop() {}

#include "../src/stormglass_v2m.cpp"
#include "../../../../../src/population/sine.cpp"
