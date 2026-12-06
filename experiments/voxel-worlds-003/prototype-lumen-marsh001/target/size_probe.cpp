// ET_REL ABI extents only. These arrays are never linked or allocated.
#include "../src/lumen_marsh.cpp"
namespace visions { namespace population {
extern "C" {
unsigned char LumenObjectSizeProbe[sizeof(LumenMarsh)];
unsigned char LumenArenaSizeProbe[kArenaBytes];
unsigned char LumenSkySizeProbe[240];
unsigned char LumenReciprocalSizeProbe[sizeof(kReciprocal)];
unsigned char LumenPointerJobSizeProbe[sizeof(void*)];
}
}}
