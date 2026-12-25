// Separate noninstallable compile-time accounting; never linked into resident app.
#include "overlay/src/platform/esp32/async_admission/driver.cpp"
using namespace visions::async_admission;
namespace di=async_probe_kernel::double_index;
extern "C" {
__attribute__((used,section(".lab_probe_sizes"))) extern const uint32_t admission_sizes[]={
  sizeof(di::Engine),sizeof(ConcreteDriver),di::ResourceProbe::control,di::ResourceProbe::alignment,
  di::platform::kProducerStackBytes,sizeof(StaticTask_t),sizeof(Saved),sizeof(Result),sizeof(Hooks),sizeof(EngineInfo),
  sizeof(async_probe_kernel::FrameContext),sizeof(async_probe_kernel::Palette),kPrimaryBytes,kBackBytes
};
}
