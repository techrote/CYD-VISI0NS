# Reusing the graphical kernels

These original kernels are independent candidates for adoption by the Foundation
team. The lab's serial protocol, display class and `DemoState` allocator are not
required application architecture. The source freeze at commit
`c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13` and digest
`dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5` applies to
the original `lab_kernels` and `life_bits` work described here; it does not
identify all current firmware. The integrated compositing and mask kernels are
newer. Resolve the current image, whole-source digest and component hashes from
[`evidence/build-manifest.json`](evidence/build-manifest.json), and see
[`COMPOSITING.md`](COMPOSITING.md) and [`MASKS.md`](MASKS.md) for their separate
contracts and evidence.

## Contracts

| Implementation | Contract and intended use |
| --- | --- |
| `life_bits.cpp/.h` | One toroidal Conway Life step. LSB-first packed bytes, width positive and divisible by 32, height positive. Two non-overlapping buffers of width*height/8 bytes. No heap allocation or target intrinsics. Explicit little-endian word loads/stores avoid unaligned/aliasing assumptions. Returns false on checked invalid input without writing output; partial buffer overlap remains caller-prohibited. |
| `lifeByteStep`, `lifePackedStep` | Scalar byte and packed references. Same toroidal rules and seed in matched lab tests. Keep these or another oracle when changing the bit network. |
| `feedbackFastStep` | Rolling toroidal five-point stencil matching `feedbackStep`, including integer rounding, modulo behavior and phase. Distinct source/destination byte fields; positive dimensions. Degenerate widths 1/2/3 and heights 1/2 are tested. The iterative field starts with rings and adds sparse diagonal excitation. |
| `blendPacked565` | Integer lane-separated RGB565 blend matching `blend565`. Weight clamps to 0..16; 0 and 16 select endpoints. Provide valid source/output arrays for the pixel count. Preserve lane masks and rounding; replacing this with generic interpolation may change exact values. |
| `renderFast` | Matched scene renderer with optional wire-byte-order output. Coordinates address the logical 320x240 canvas; state fields are 160x120. Call `initTables()` before use. The generic plasma loop is slower than the specialized reference; do not assume every fast-named function wins. |
| `expandIndexed` | Expand one 8-bit index per pixel through the 256-entry palette. Full RGB565 traffic still goes to the display. |
| `expandPacked4` | Packed 4-bit state with interpolated palette work. It trades representation/quality and additional computation; it is not a matched depth-only comparison with the 8-bit expander. |
| `oscillatorQ15` | Interpolated lookup oscillator with explicit phase. The float comparator uses repeated scalar sine calls. Maximum native sampled error 3 LSB; target self-test 2 LSB for its bounded sample. Preserve phase and rounding when adapting to continuous streams. |

`setFastSimulation()` is a lab-global selector: choose it only while no worker
is using these routines. For application adoption, explicit dispatch or separate
objects can avoid that policy. Call initialization once before concurrency.

## State and DMA ownership

The useful MODE5 pattern is: prepare the first displayed state synchronously;
keep state **a immutable** while core0 computes **b**; render a into alternating
DMA tiles; wait for the worker before swapping a/b. The main task must not reset,
free or repurpose state until that join completes. `prepareStateForRender()` and
`commitPrefetchedState()` express sequence bookkeeping; they do not create tasks
or perform synchronization themselves. The lab's `main.cpp` supplies notifications
and joins. Native tests compare full canonical/prefetched state for 32 generations
through two resets, and target `VERIFY` compares final-tile sequences for 8 frames.

For wire output, use the correct `swap565_t` source type when calling LovyanGFX.
A pre-swapped palette alone does not establish the driver's asynchronous fast
path if source type still requests conversion. Fill only the tile no longer
owned by DMA, wait before resubmission/reuse and before `endWrite()`/release.
The two 16-row buffers reserve 20,480 B; smaller ROWS currently reduce used transfer
length, not reservation. Test a smaller reservation separately before claiming
the corresponding memory saving.

Do not place byte fields, palette storage or scalar-FPU buffers in an arbitrary
`MALLOC_CAP_32BIT` allocation. That capability view can include non-byte-addressable
IRAM on classic ESP32. The lab requests internal 8-bit storage; SPI buffers
explicitly require DMA capability. Heap capability totals overlap.

## Native reproduction

Under WSL, from this lab directory:

```sh
g++ -std=c++17 -O2 -DVLAB_HOST -fsanitize=address,undefined -fno-omit-frame-pointer src/lab_kernels.cpp src/life_bits.cpp tools/native_check.cpp -o /tmp/visions-native-check
/tmp/visions-native-check
g++ -std=c++17 -O3 -DVLAB_HOST -fsanitize=address,undefined -fno-omit-frame-pointer src/lab_kernels.cpp src/life_bits.cpp tools/native_check.cpp -o /tmp/visions-native-check-o3
/tmp/visions-native-check-o3
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer src/life_bits.cpp tools/life_bits_check.cpp -o /tmp/visions-life-check
/tmp/visions-life-check
```

The native checks exercise full-frame reference/fast/wire output across selected
phases, rolling feedback over multiple degenerate and normal geometries,
blend weights including clamping, oscillator error, state lifecycle and prefetch
sequence. The separate Life checker covers 79 deterministic cases, boundaries and
invalid inputs. They are correctness tests, not substitutes for target timings.

Keep local performance claims tied to complete COM28 receipts. ESP-DSP/MAC16,
handwritten assembly, instruction latency microbenchmarks, alternative cache
placement and additional DMA queue strategies discussed in research comments
are **NOT RUN** unless a new capture explicitly establishes otherwise.
