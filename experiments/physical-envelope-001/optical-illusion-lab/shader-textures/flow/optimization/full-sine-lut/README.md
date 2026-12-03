# Full 256-entry sine table

This exact-output variant replaces the quarter-wave lookup's quadrant, offset,
and sign handling with one direct 256-entry signed-byte lookup. The silk and
braided pixel formulas, palette, controls, and RGB565 arithmetic are unchanged.
The table is generated exactly from the production kernel's 65-entry quarter
table.

## Results

Both builds use Xtensa GCC 8.4.0, GNU C++11, `-Wall -Wextra -Werror`, and the
indicated optimization level. Object sizes include code and read-only tables;
they are not linked firmware sizes.

| Profile | Quarter-wave object | Full-table object | Full-table max `renderRect` stack |
|---|---:|---:|---:|
| O2 | 7,712 B | 4,020 B | 144 B |
| O3 | 12,796 B | 5,160 B | 128 B |

The sine table grows from 65 to 256 bytes (191 B more read-only data). The
whole object is smaller because the direct index removes the per-sample
quadrant/sign code. Xtensa `-fstack-usage` reports a maximum 144 B O2 frame and
128 B O3 frame; the existing quarter-wave kernel reports 160 B in both builds.

Host Clang O3 timings use the actual display schedule: fifteen 320×16
`renderRect` calls per 320×240 frame. Each reported median is over 11
alternating-order rounds of six full frames at strength 220, hue 7, speed 1,
starting phase 37. The harness confirms byte-identical output after every
tiled cohort.

| Effect | Quarter-wave median | Full-table median | Ratio |
|---|---:|---:|---:|
| Silk Flow | 1,396.0 µs/frame | 641.6 µs/frame | 0.460 |
| Braided Currents | 1,152.8 µs/frame | 543.0 µs/frame | 0.471 |

These are host/source estimates, not ESP32 frame-time claims. The much faster
host direct lookup is a strong candidate for an immediate matched CYD
comparison, but flash-cache behavior and actual display timing remain
unmeasured.

## Exact-output check

`full_sine_check.py` builds the target kernel with host Clang C++11 at O3 and
compares eight complete RGB565 frames with the independent quarter-wave Python
oracle: both effects at frames 0, 37, 91, and 257 with varied strength, hue,
and speed. All bytes match. The tiled benchmark also compares each
`renderRect`-assembled candidate frame with the reference frame.

## Integration

To test in the lab firmware, keep the existing production kernel's public API
and replace only its `kQuarterSine[65]` plus `sin8()` implementation with the
generated `kFullSine[256]` table and `return kFullSine[phase]`. This preserves
all scene IDs, controls, frame timing, and exact output. Copy
`full_sine_table.h` alongside `shader_flow.cpp` and include it from that
translation unit. Keep the existing effect files and byte-swap/DMA path.

For a complete isolated build instead, add `shader_flow_full_sine.cpp/.h` to
the firmware source list and adapt only the scene dispatcher to its namespace.
Do not enable it as the default until matched hardware cohorts verify frame
time, DMA interaction, and sustained stability. The current image stays the
visual reference.

## Reproduce

From this directory in PowerShell:

```powershell
$xtensa = 'C:\Users\_\.platformio\packages\toolchain-xtensa-esp32\bin\xtensa-esp32-elf-g++.exe'
$clang = 'C:\Program Files\LLVM\bin\clang++.exe'

python gen_full_sine.py
python full_sine_check.py --compiler $clang
& $xtensa -std=gnu++11 -Wall -Wextra -Werror -O2 -c shader_flow_full_sine.cpp -o full_sine_o2.o
& $xtensa -std=gnu++11 -Wall -Wextra -Werror -O3 -c shader_flow_full_sine.cpp -o full_sine_o3.o
& $xtensa -std=gnu++11 -Wall -Wextra -Werror -O2 -fstack-usage -c shader_flow_full_sine.cpp -o full_sine_stack_o2.o
& $xtensa -std=gnu++11 -Wall -Wextra -Werror -O3 -fstack-usage -c shader_flow_full_sine.cpp -o full_sine_stack_o3.o
& $clang -std=c++17 -O3 -Wall -Wextra -Werror shader_flow_full_sine.cpp full_sine_cpp_bench.cpp ../../shader_flow.cpp -o full_sine_cpp_bench.exe
.\full_sine_cpp_bench.exe
```

The host harness uses C++17 only for Windows `chrono`; both production
translation units compile as target GNU C++11 above.
