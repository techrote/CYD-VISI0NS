#include "richer_lut.h"
#if defined(VLAB_RICHER_EFFECTS)
#include "hq_kit.h"
#include <cstring>
#include <cstdlib>
#if defined(ARDUINO_ARCH_ESP32)
#include <esp_heap_caps.h>
#endif

namespace vl {
namespace {
// The classic ESP32's static DRAM linker window is smaller than total internal
// SRAM. Allocate once at startup from internal 8-bit heap, then retain the
// exact table for this boot. No allocation or release in any render/mode path.
RicherPolarRow* g_internalPolar = nullptr;
bool g_initAttempted = false;
constexpr std::size_t kTableBytes = sizeof(hq::kPolar);
static_assert(sizeof(hq::Polar) == 4, "polar entry must stay exactly four bytes");
static_assert(kTableBytes == 76800, "unexpected SRAM table budget");
static_assert(std::atomic<const RicherPolarRow*>::is_always_lock_free,
              "polar pointer selection must be one native atomic pointer");
}

std::atomic<const RicherPolarRow*> g_richerPolarTable{hq::kPolar};

bool initializeRicherPolarLut() {
    if (g_initAttempted) return g_internalPolar != nullptr;
    g_initAttempted = true;
    void* storage = nullptr;
#if defined(VLAB_RICHER_LUT_FORCE_ALLOC_FAILURE)
    // Native negative qualification build only: no allocation is attempted.
#elif defined(ARDUINO_ARCH_ESP32)
    storage = heap_caps_malloc(kTableBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
#else
    storage = std::malloc(kTableBytes);
#endif
    if (!storage) return false;
    // Publish retained storage only after the complete immutable copy exists.
    std::memcpy(storage, hq::kPolar, kTableBytes);
    g_internalPolar = static_cast<RicherPolarRow*>(storage);
    return true;
}

bool selectRicherPolarLut(bool internal_sram) {
    if (internal_sram && !g_internalPolar) return false;
    g_richerPolarTable.store(internal_sram ? g_internalPolar : hq::kPolar,
                            std::memory_order_relaxed);
    return true;
}

bool richerPolarLutEnabled() {
    return g_internalPolar && richerPolarTable() == g_internalPolar;
}

std::size_t richerPolarLutMemoryBytes() { return g_internalPolar ? kTableBytes : 0; }
}  // namespace vl
#endif
