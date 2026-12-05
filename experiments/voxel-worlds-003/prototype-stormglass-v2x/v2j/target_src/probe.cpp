// Build-only classic ESP32 probe. This is not a firmware application image.
#include "visions/scene.h"

namespace visions { namespace population { Scene* makeStormglassV2j(); }}

void setup() { delete visions::population::makeStormglassV2j(); }
void loop() {}

#include "../src/stormglass_v2j.cpp"
#include "../../../../../src/population/sine.cpp"
