// Independent reference uses the actual shared Amber implementation at build time.
#include "visions/scene.h"
namespace visions::population {
Scene* makeStormglassV2m();
Scene* makeDoubleIndexReferenceInternal(){return makeStormglassV2m();}
}
