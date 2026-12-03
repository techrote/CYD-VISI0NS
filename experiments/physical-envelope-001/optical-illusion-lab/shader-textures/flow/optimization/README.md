# Exact flow-kernel optimization experiments

This directory contains isolated C++ variants of the current Flow shader. The
production `shader_flow.cpp/.h` and audition firmware were not changed. No CYD
hardware was accessed. Both candidates retain the original RGB565 output and
controls; they factor the axis-only sine terms into small per-rectangle caches.

Additional, separate candidates are documented in
[`full-sine-lut/README.md`](full-sine-lut/README.md) (exact direct 256-entry
sine lookup; best current exact-output host result) and
[`quality-candidates/README.md`](quality-candidates/README.md) (optional
visually different presets for Silk Flow and Braided Currents).

## Results

The candidates were compiled with Xtensa GCC 8.4.0 using GNU C++11,
`-Wall -Wextra -Werror`, and `-O2` / `-O3`. Reported object sizes include code
and read-only tables, but are not linked firmware flash sizes.

| Source | O2 object bytes | O3 object bytes | Maximum `renderRect` static stack | Host tiled ratio vs baseline: Silk | Host tiled ratio vs baseline: Braid |
|---|---:|---:|---:|---:|---:|
| Current kernel | 7,712 | 12,796 | 160 B | 1.000 | 1.000 |
| Full-width x-axis cache | 8,588 | 8,528 | 432 B | 0.929 | 0.792 |
| 64-column block cache | 8,572 | 8,544 | 208 B | 0.928 | 0.792 |

The static stack figures come from Xtensa `-fstack-usage` output and describe
the function's compile-time frame, not a live task watermark. Relative to the
current kernel, the full-width cache adds 272 B; the 64-column version adds
48 B. Both candidates pass `-Werror` at both optimization levels.

Host estimates use Clang `-O3` and the real firmware tile shape: 15 calls to
`renderRect(320×16)` per 320×240 frame. Controls are strength 220, hue 7,
speed 1, phase input 37. The median per-frame microseconds were:

| Candidate comparison run | Silk baseline → candidate | Silk ratio | Braid baseline → candidate | Braid ratio |
|---|---:|---:|---:|---:|
| Full-width cache | 1,372.8 → 1,275.5 µs | 0.929 | 1,116.0 → 883.9 µs | 0.792 |
| 64-column block cache | 1,468.6 → 1,363.1 µs | 0.928 | 1,150.3 → 911.1 µs | 0.792 |

Each host run uses 11 alternating-order rounds of six complete tiled frames,
after warm-up. The harness compares the output buffers byte-for-byte on every
round. These are host/source estimates only. The host timings do not predict
CYD frame time, and no physical speed improvement is claimed.

The full-width cache reuses each x-only sine across the whole rectangle and is
slightly faster in the observed host runs. The 64-column cache has nearly the
same host ratio with 224 B less static stack than that version, so it is the
preferred firmware audition candidate if the added 48 B stack frame is
acceptable. The exact effect on the display's ~87 ms Silk kernel time remains
to be measured on hardware.

## Exact-output evidence

`host_check.py` and `host_check_block.py` compile each candidate as C++11 and
compare all eight existing full-resolution RGB565 oracle cases byte-for-byte.
The two candidate C++ checker SHA-256 values match the existing Python oracle
for both effects at frames 0, 37, 91, and 257, including multiple strengths,
hues, and speeds. `host_cpp_bench.cpp` and `host_cpp_bench_block.cpp` also
compare baseline and candidate buffers for each 16-row-strip render cohort.

The optimization is exact because it caches only sine terms whose phase
depends on x alone (one cache value reused through the rectangle's rows). The
other axis-only term is calculated once per row. All domain-warp, carrier,
palette, strength, and RGB565 arithmetic is copied unchanged from the current
kernel.

## Reproduce

Run from this directory in PowerShell. The environment-specific tool paths
below identify the compilers used for this evidence.

```powershell
$xtensa = 'C:\Users\_\.platformio\packages\toolchain-xtensa-esp32\bin\xtensa-esp32-elf-g++.exe'
$clang = 'C:\Program Files\LLVM\bin\clang++.exe'

& $xtensa -std=gnu++11 -Wall -Wextra -Werror -O2 -c shader_flow_axis_cache.cpp -o axis_o2.o
& $xtensa -std=gnu++11 -Wall -Wextra -Werror -O3 -c shader_flow_axis_cache.cpp -o axis_o3.o
& $xtensa -std=gnu++11 -Wall -Wextra -Werror -O2 -fstack-usage -c shader_flow_axis_cache.cpp -o axis_stack_o2.o
& $xtensa -std=gnu++11 -Wall -Wextra -Werror -O3 -fstack-usage -c shader_flow_axis_cache.cpp -o axis_stack_o3.o
& $xtensa -std=gnu++11 -Wall -Wextra -Werror -O2 -c shader_flow_block_cache.cpp -o block_o2.o
& $xtensa -std=gnu++11 -Wall -Wextra -Werror -O3 -c shader_flow_block_cache.cpp -o block_o3.o
& $xtensa -std=gnu++11 -Wall -Wextra -Werror -O2 -fstack-usage -c shader_flow_block_cache.cpp -o block_stack_o2.o
& $xtensa -std=gnu++11 -Wall -Wextra -Werror -O3 -fstack-usage -c shader_flow_block_cache.cpp -o block_stack_o3.o

python host_check.py --compiler $clang
python host_check_block.py --compiler $clang
& $clang -std=c++17 -O3 -Wall -Wextra -Werror shader_flow_axis_cache.cpp host_cpp_bench.cpp ../shader_flow.cpp -o host_cpp_bench.exe
& $clang -std=c++17 -O3 -Wall -Wextra -Werror shader_flow_block_cache.cpp host_cpp_bench_block.cpp ../shader_flow.cpp -o host_cpp_bench_block.exe
.\host_cpp_bench.exe
.\host_cpp_bench_block.exe
```

The host benchmark harness uses C++17 only for the Windows standard-library
`chrono` implementation; the effect kernels themselves also compile warning-
clean as Xtensa GNU C++11 above.

## Files

- `shader_flow_axis_cache.cpp/.h`: full-width x-axis cache candidate.
- `shader_flow_block_cache.cpp/.h`: 64-column block-cache candidate.
- `host_check*.py`, `host_cpp_compare*.cpp`: oracle comparison harnesses.
- `host_cpp_bench*.cpp`: baseline comparison using the 16-row display tile
  schedule.
