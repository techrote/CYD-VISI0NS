// Compile-time ABI extents only. These arrays are not linked or allocated.
#include "../candidate/amber003.cpp"
namespace visions { namespace population {
extern "C" {
unsigned char Amber003ObjectSizeProbe[sizeof(AmberShear003)];
unsigned char Amber003ProjectionJobSizeProbe[AmberShear003::projectionJobBytes()];
unsigned char Amber003ArenaSizeProbe[kArenaBytes];
}
}}
