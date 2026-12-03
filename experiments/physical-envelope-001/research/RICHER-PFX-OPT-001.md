# Exact two-term PFX comparison kernels

Status: native O2/O3 correctness and Linux GNU UBSan pass. Physical timing of
these new paths is pending installation of the richer-effects comparison app.

`renderRetroParamLabRicherOptimized` is a runtime-selectable candidate beside
`renderRetroParamLab` (reference) and `renderRetroParamLabSpecializedBlend`
(the earlier blend-specialized implementation). It contains explicit two-term
kernels for two layers × detail 1 and one layer × detail 2. All other tuples use
the existing specialized renderer when its macro is enabled, otherwise the
reference renderer. Existing APIs and output are unchanged.

## Exact algebra

For one pixel, let `u=((x-160)*scale_q8)>>5` and
`v=((y-120)*scale_q8)>>5`. Let `p=(phase_q16>>6)+tick*speed`, with phase sums
performed as unsigned 32-bit arithmetic before the modulo-1024 sine lookup.

| Workload | First wave pair | Second wave pair |
| --- | --- | --- |
| 2 layers × detail 1 | `sin(u+v+p)`, `sin(2v-u+3p)` | `sin(3u+v+p+127)`, `sin(4v-u+3p+191)` |
| 1 layer × detail 2 | `sin(u+v+p)`, `sin(2v-u+3p)` | `sin(u+2v+p+71)`, `sin(2v-2u+3p+113)` |

The blend operator is selected once per tile as a template parameter. Each
row hoists its four vertical/time phase terms. Horizontal position advances
as unshifted Q5 integer coordinates, so the per-pixel multiplication is
replaced by addition without changing negative-coordinate rounding. The two
terms use the reference reciprocal 2048; the nested mean/index shifts reduce
exactly to an arithmetic shift of the term sum by six before palette lookup.
There are no new arrays, persistent caches, heap allocations, libm calls,
S3-only instructions, or precision reductions. The LUT, palette, and ordered
dither are the existing HQ ones. New code is original to this experiment.

## Correctness scope

`tools/richer_pfx_check.cpp` compares the candidate with the retained generic
renderer over:

- 224 complete native 320×240 frames: both shapes, all four operators, seven
  scale values (64, 65, 255, 256, 512, 1023, 1024), and ticks 0, 17,
  `0x20000000`, `0xffffffff` at phase 65535/speed 8/hue 255.
- 192 offset tiles with phase 0, 1, 63, 64, 65, 32767, 32768, 65535 and speed
  0, 1, 8, including negative screen coordinates and maximum tick rollover.
- Eleven 4/8/16-row tiling cases, each with the 37×9 offset tile and guard
  sentinels; these include parameter-clamped and fallback workloads.
- Null output and zero-width no-op behavior.

The target's GNU arithmetic-right-shift behavior is retained intentionally;
this matches the reference renderer. Normal render calls use native-screen
tiles. As with the reference API, arbitrary extreme integer coordinates that
overflow coordinate multiplication are outside the API's supported range.

Windows MinGW GNU O2/O3 and a macro-disabled O3 build pass. MinGW's local
toolchain has no `libubsan`, so the sanitizer run uses the installed Ubuntu
24.04 WSL GNU compiler. It passes with
`-fsanitize=undefined -fno-sanitize-recover=undefined`. The failed MinGW
sanitizer link was a missing runtime dependency, not a sanitizer finding.

Representative Windows O3 **host-only** measurements from 48 generated frames
in 16-row tiles were 347.875 µs generic versus 183.625 µs candidate (2×1), and
336.021 µs versus 185.667 µs (1×2). Host scheduling and architecture differ
from the ESP32. These values support native benchmarking of the candidate;
they do not establish any CYD frame rate.

## Reproduce native checks

From the repository root in PowerShell:

```powershell
$cxx = 'C:/Users/_/.codex/cm009-native-tools/w64devkit/bin/g++.exe'
& $cxx -std=c++17 -O3 -DVLAB_RETRO_PFX_SPECIALIZED_BLEND=1 `
  -Iexperiments/physical-envelope-001/src `
  experiments/physical-envelope-001/tools/richer_pfx_check.cpp `
  experiments/physical-envelope-001/src/retro_param_lab.cpp `
  experiments/physical-envelope-001/src/hq_tables.cpp `
  -o experiments/physical-envelope-001/.work/richer-pfx/check-o3.exe
& experiments/physical-envelope-001/.work/richer-pfx/check-o3.exe
```

Use `-O2` for the O2 check. On Linux/WSL use GNU `g++` with the same source
files and `-O2 -fsanitize=undefined -fno-sanitize-recover=undefined`.

## 832-byte post-soak heap shift

Source review finds no heap calls in the PFX renderer, no growing buffers in
the phase/hue/speed setters, and fixed stack timing arrays in the benchmark
path. DMA tile buffers are allocated once. The new two-term kernels likewise
allocate no heap or persistent scratch.

LovyanGFX's ESP32 bus can lazily resize DMA descriptor storage
(`Bus_SPI::_alloc_dmadesc`) and its DMA queue. Serial and formatted I/O are
also outside the kernel and can use allocator-backed state. Neither source
observation establishes the cause or exact size of the earlier 832-byte
shift. It would be incorrect to call it a renderer leak or dismiss it as
proven harmless from these observations alone.

Recommended physical brackets are: heap snapshot after startup; after first
native transfer; after first GRAM capture; after each transport mode has been
used; after the first serial formatting/benchmark cycle; and then the same
transition/capture sequence repeated several times. Record free heap, largest
block, minimum heap, and integrity at each bracket. A repeatable one-time drop
can then be associated with an operation; repeated drops warrant allocation
tracing. The parent comparison firmware owns these probes and evidence.

## Integration

Call `renderRetroParamLabRicherOptimized` using the existing PFX parameter
struct and original native tile coordinates. Select it in the serial kernel
control without removing the reference or previous specialized alternatives.
No setup, reset hook, allocator, or additional source file is needed; compile
the existing `retro_param_lab.cpp` and `hq_tables.cpp`. Require on-board matched
frame hashes and p99/max/deadline measurements before claiming an improvement.

## Smoothness capture tool

`tools/richer_campaign.py` reuses the existing Capture transport and raw event
format, with a stricter startup guard that checks two read-only ID responses
for the exact packaged sketch MD5, classic ESP32 identity, application mission,
108-scene count, and mission MAC before issuing any control command. It opens
only COM28. Modem signals are set low before serial open. `--plan-only` validates
the plan without importing or opening a serial connection.

Select `--scenes new` for the new 36 effects, `claude` for retained HQ scenes
36–107, `all` for all 108, `pfx` for the tunable comparison field, or a comma
list of IDs. PFX supports `--kernels 0,1,2` and `--pfx 2,1,3` for
layers/detail/blend. `--cpu-only` selects isolated native tile generation;
without it the tool measures frame service with display transfer. Use
`--frames 600 --repeats 3` for longer samples and `--snapshots` to retain one
LCD GRAM frame for each scene/kernel combination. `--set` explicitly sets
phase, scale_q8, speed, hue, amount, or quality; the remaining controls start
from recorded defaults so runs do not inherit an earlier gallery's state.

The tool reconstructs nearest-rank p50/p95/p99, maximum duration, total time,
render p95, missed 30/24 fps deadlines, and consecutive missed 30 fps deadlines
from every raw sample; it rejects missing, duplicated, or reordered samples,
tick discontinuities, inconsistent summaries, and heap-integrity failures.
Each scene's declared target is also evaluated using exact integer deadline
comparisons. Native LCD snapshots are checked by the existing row/checksum
parser. Evidence is saved incrementally in raw serial, timestamped events,
receipt JSON, result CSV, sample CSV, and final summary JSON. A failed run keeps
its incomplete receipt and safely idles the renderer when identity has already
passed. A successful run leaves the 12-second gallery active.

The ten offline unit tests in `tools/test_richer_campaign.py` exercise valid
and wrapped ticks; truncation, corruption, duplicate summaries/fields,
incorrect statistics and deadline counts; target cohort classification; range
limits; and wrong-MAC/wrong-image read-only startup guards. Run:

```powershell
python -m unittest discover -s experiments/physical-envelope-001/tools -p test_richer_campaign.py
```

No physical measurements are performed by these offline tests.
