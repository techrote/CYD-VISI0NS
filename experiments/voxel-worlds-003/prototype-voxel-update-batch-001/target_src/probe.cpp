// Incomplete compile/link retention probe. Never upload to a CYD.
#include "visions/app.h"
#include "../candidate/src/population/stormglass_lmn.h"
static_assert(sizeof(visions::FrameContext)==28,"classic ESP32 context ABI changed");
namespace {
volatile bool execute_probe=false;
using BatchMember=unsigned (visions::App::*)(unsigned);
BatchMember volatile retained_batch=&visions::App::stepBatch;
using Factory=visions::Scene* (*)();
Factory volatile factories[]={&visions::population::makeStormglassV2lProduction,
  &visions::population::makeStormglassV2m,&visions::population::makeStormglassV2nInterleaved};
}
void setup(){
  // Volatile dispatch retains the exact methods under O3/linker GC. The false
  // gate is never changed; there is no scene init, rendering, board or DMA work.
  if(execute_probe){
    visions::App app(nullptr,0);(app.*retained_batch)(4);
    visions::FrameContext frame{};
    for(auto& factory:factories){visions::Scene* volatile scene=factory();
      if(scene){scene->updateBatch(&frame,1);delete scene;}}
  }
}
void loop(){}
