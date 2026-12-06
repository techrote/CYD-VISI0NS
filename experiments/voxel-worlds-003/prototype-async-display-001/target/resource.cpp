#include "../src/engine.cpp"
#include "session.h"
#include "finite.h"
namespace async_display_kernel::double_index {
struct ResourceProbe {static constexpr size_t control=sizeof(Engine::Impl),alignment=alignof(Engine::Impl);};
}
extern "C" {
extern const uint32_t AsyncDisplayResources[] __attribute__((used,section(".lab_sizes")))={
 sizeof(visions::async_display::Session),sizeof(visions::async_display::Start),sizeof(visions::async_display::Packet),
 sizeof(visions::async_display::Frame),sizeof(visions::async_display::FiniteResult),sizeof(visions::async_display::SinkBridge),
 async_display_kernel::double_index::ResourceProbe::control,async_display_kernel::double_index::ResourceProbe::alignment,
 async_display_kernel::double_index::platform::kProducerStackBytes,sizeof(StaticTask_t),101376,76800};
}
