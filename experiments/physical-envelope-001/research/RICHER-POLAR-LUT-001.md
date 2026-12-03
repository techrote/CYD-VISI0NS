# Exact SRAM polar lookup option

The richer comparison firmware can select its polar lookup source at runtime.
The immutable original `hq::kPolar[120][160]` stays in flash; one startup
76,800-byte internal-SRAM allocation holds an exact byte copy when initialized. The change affects
the existing `hq::polarAt` and `hq::polarRow` helpers, so the new effects and all
three preserved HQ packs share one selection. Other build configurations keep
their original direct flash access and add no allocation.

The motivation is physical candidate-001 evidence that several polar scenes
missed the frame budget while most other new scenes stayed near the display
wire-time floor. Flash/cache pressure is a hypothesis to test with matched
FLASH/SRAM runs; the native checks establish output identity, not speed.

## Interface and lifecycle

`src/richer_lut.h` exposes the richer-only API:

```cpp
bool initializeRicherPolarLut();   // copy once; selection stays unchanged
bool selectRicherPolarLut(bool internal_sram);
bool richerPolarLutEnabled();
std::size_t richerPolarLutMemoryBytes();  // 0 before/failure, 76800 after success
```

Selection initially points to the original flash table. Startup should call
initialize then select(true) when the SRAM experiment is desired. The target
requests `heap_caps_malloc(76800, MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)`;
the native host uses malloc. Calling select(true) before successful
initialization returns false and leaves the pointer intact. A failed allocation
leaves FLASH available and is not retried during the same boot. Repeated
initialization returns the retained success/failure state. Selecting false
restores the immutable flash source but retains the storage for later mode
changes. No allocation or release occurs in rendering or mode selection.

The selected source is a native atomic row pointer with relaxed load/store.
The pointer is lock-free by static assertion, and pixel lookup is inlined.
The caller must drain the renderer and complete DMA before changing modes.
Initialization belongs to startup before rendering, rather than a concurrent
copy job. No table entry changes after initialization. The row-pointer type
retains defined two-dimensional C++ indexing instead of flattening a row
subobject beyond its bounds.

The source is byte-identical and does not change field resolution, precision,
palette, geometry, temporal phase or scene parameters. After successful
initialization, FLASH mode still retains the allocated table; this is an
output-preserving compute/memory tradeoff. The mode switch does not recover heap.

## Static-storage negative result

The first implementation used a fixed 76,800-byte BSS array. The classic
ESP32 target link exceeded the static DRAM region by 1,640 bytes, recorded in
`.work/richer/candidate002-o3.log`. Total free internal SRAM and the static
linker window are different limits. Candidate 003 replaces that BSS array with
one explicit internal-heap allocation before the display buffers are created.
The failed static attempt is a measured build failure, not evidence that the
runtime allocation or target frame rate succeeds.

## Native equivalence checks

`tools/richer_lut_check.cpp` checks:

- Safe FLASH boot state and rejected pre-initialization SRAM selection.
- Copy identity across all 76,800 table bytes and idempotent initialization.
- Exact `polarAt` and `polarRow` results for all 76,800 screen pixels.
- All 108 lineup scenes at ticks 17 and 120, comparing FLASH with SRAM.
- Exact 4/8/16-row tiling against the FLASH full-frame result.
- All 108 tick-17 frames against the retained candidate-001 raw host references.
- Restoring FLASH mode after the comparison.
- A forced allocation-failure build: zero bytes reported, FLASH fallback
  remains usable, repeated initialization does not retry, and SRAM selection
  remains unavailable.

Native O2, O3 and UBSan allocation-lifecycle checks pass; a separate
`VLAB_RICHER_LUT_FORCE_ALLOC_FAILURE=1` build passes the failure behavior.
Logs are retained at `.work/richer-lut-host-heap-{o2,o3,ubsan,failure}.log`
for the parent candidate package. The earlier static-array logs remain separate
at `.work/richer-lut-host-{o2,o3,ubsan}.log`. Compiler is Clang 22.1.7 using its Windows GNU-target g++
driver. Each run reports 76,800 point checks, 76,800 row checks, 216 full-frame
FLASH/SRAM checks, 648 native tile comparisons and 108 preserved references.

For a native compiler, compile the checker with `-std=c++17 -O3
-DVLAB_RICHER_EFFECTS=1` and link `richer_lut.cpp`, `richer_dispatch.cpp`, both
richer packs, all three HQ packs, and `hq_tables.cpp`. Pass the retained
`evidence/richer-effects-001/lineup-host` directory to check candidate-001
references. Physical time, heap, largest block, and visual readback belong to
the matched COM28 campaign and remain distinct from these host checks.
