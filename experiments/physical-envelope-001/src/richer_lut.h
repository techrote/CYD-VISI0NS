#pragma once

#include <atomic>
#include <cstddef>

namespace vl {
namespace hq { struct Polar; }

// A row-pointer keeps native two-dimensional array indexing well-defined.
// Only richer comparison builds use the indirection; other specimens keep
// their original immutable flash-table access and memory footprint.
#if defined(VLAB_RICHER_EFFECTS)
using RicherPolarRow = hq::Polar[160];
extern std::atomic<const RicherPolarRow*> g_richerPolarTable;
inline const RicherPolarRow* richerPolarTable() {
    return g_richerPolarTable.load(std::memory_order_relaxed);
}

// Allocate and copy the exact immutable table once, leaving selection intact.
// Call at startup before rendering. Failure leaves FLASH selected; failed
// initialization is not retried within this boot.
bool initializeRicherPolarLut();
// Caller must finish/drain rendering before changing modes. Selecting SRAM
// before initialization fails safely and retains the current table.
bool selectRicherPolarLut(bool internal_sram);
bool richerPolarLutEnabled();
std::size_t richerPolarLutMemoryBytes();  // 0 before/failure, 76800 after success
#endif
}  // namespace vl
