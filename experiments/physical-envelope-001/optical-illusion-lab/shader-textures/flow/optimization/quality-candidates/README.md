# Optional reduced-cost flow presets

This is a separate experimental API. The current Silk Flow and Braided
Currents remain the high-quality visual reference. These candidates remove
carrier detail and use a 64-column x-axis sine cache; they preserve native
320×240 sampling, smooth integer phase motion, palette interpolation, and the
existing display tile format. They allocate no heap memory. Each
`renderRect` uses a compiler-reported 208-byte maximum static stack frame at
Xtensa O2/O3.

## Presets

| ID | API name | Source-level sine calls | Character |
|---:|---|---:|---|
| 0 | `kSilkWoven` | 6 | Keeps both domain folds and two carriers. Closest structural relative to the reference. |
| 1 | `kSilkSoft` | 5 | Broad curved silk ribbons with three carrier waves; best speed/texture compromise in host estimates. |
| 2 | `kSilkFast` | 4 | Two crossing silk carriers. More regular and visibly more repetitive. |
| 3 | `kBraidSoft` | 5 | Retains both crossed currents and a return band, drops one hue carrier. |
| 4 | `kBraidFast` | 4 | Keeps both crossed carriers; strongest speed reduction, with repetitive diagonal striping. |

Counts are per source pixel before reusing the two axis-only terms. They do not
predict exact Xtensa instructions or hardware frame rate.

## Host results

Target compilation used Xtensa GCC 8.4.0, GNU C++11, `-Wall -Wextra -Werror`:

| Profile | Object bytes |
|---|---:|
| O2 | 14,160 |
| O3 | 14,120 |

The object contains all five presets. It is a compile-only object size, not a
linked firmware size. `-fstack-usage` reports a maximum 208 B frame in both
builds. The local axis cache itself is 64 B.

Host timing used Clang O3 and the actual firmware schedule of fifteen
320×16-row `renderRect` calls per 320×240 frame. Controls were strength 220,
hue 7, speed 1, starting frame 37. Each comparison is 11 alternating-order
rounds of six complete frames. Timings are host-only and varied with host
scheduling; the per-comparison medians from the recorded run are:

| Preset | Reference median | Candidate median | Ratio |
|---|---:|---:|---:|
| Silk Woven | 1,428.0 µs/frame | 1,061.0 µs/frame | 0.743 |
| Silk Soft | 1,403.3 µs/frame | 928.4 µs/frame | 0.662 |
| Silk Fast | 1,455.7 µs/frame | 882.1 µs/frame | 0.606 |
| Braid Soft | 1,148.9 µs/frame | 769.4 µs/frame | 0.670 |
| Braid Fast | 1,132.4 µs/frame | 625.3 µs/frame | 0.552 |

The candidate renderer's tiled output is byte-identical to its full-frame
output for all five presets. Separately, the Python oracle checks smooth
phase wrap and distinct consecutive frames, while C++/Python comparison covers
20 complete frames across the five presets and varied phase/control settings.
These results do not establish 24 FPS on the CYD. No hardware cohort has been
run, and no candidate is marked visually accepted.

## Visual review

Previews are native RGB565-derived pixels without scaling, captions, overlays,
or labels. In comparison sheets, each column is a separate 320×240 frame. In
temporal sheets, columns are consecutive frame numbers 0, 1, 2, and 3 at
speed 1; the reference occupies the top half and the candidate the bottom
half.

Files in `previews/`:

- `silk_reference_woven_soft_fast_f037.png`
- `silk_woven_temporal_grid.png`
- `silk_soft_temporal_grid.png`
- `silk_fast_temporal_grid.png`
- `braid_reference_soft_fast_f037.png`
- `braid_soft_temporal_grid.png`
- `braid_fast_temporal_grid.png`

The native sheets show continuously changing fields across those adjacent
frames, without frozen output or whole-frame strobing in the software
sequence. The fast variants form more regular visible stripe families; Silk
Soft is my provisional balance of smooth motion, broad woven structure, and
host speed. Braid Soft retains a richer crossing texture than Braid Fast.
These are visual observations from generated frames only. They need owner
review on screen before any visual acceptance or promotion.

## Integration instructions

To audition as a separate optional scene:

1. Add `shader_flow_quality.cpp` and `.h` to the firmware source tree and
   PlatformIO source filter; leave the existing flow kernel registered as the
   reference scenes.
2. Include `shader_flow_quality.h` and add separate scene IDs/names for the
   chosen `Effect` values. Do not replace existing Silk/Braid IDs during the
   comparison.
3. In the adapter, pass the same `strength`, `speed`, and frame/phase as the
   reference. The Flow pack hue uses 0–63, so adapt the shared 0–255 control
   with `static_cast<uint8_t>(g_hue >> 2)` as the current adapter does.
4. For each 16-row display tile, call
   `cyd_shader_flow_quality::renderRect(effect, controls, phase, 0, y, 320, 16, dst)`.
   It writes the tile contiguously and does not scale or allocate.
5. Add the new source/header to the firmware's identity digest, build O2/O3,
   then compare matched CYD cohorts with `SET,CORES,1`/`2` held constant.
   Retain the original scenes as the visual control and report screen captures
   alongside kernel/frame p50/p95 and task stack high-water marks.

Do not infer the frame rate from host ratios. The reference firmware measures
about 87 ms kernel for Silk on the CYD; the quality candidates need physical
measurement before deciding whether any reach 24 FPS or avoid visible
regularity on the LCD.

## Reproduce checks and timing

Run in this directory in PowerShell. `quality_cpp_bench.cpp` uses C++17 only
for the Windows `chrono` library; target code is compiled as GNU C++11.

```powershell
$xtensa = 'C:\Users\_\.platformio\packages\toolchain-xtensa-esp32\bin\xtensa-esp32-elf-g++.exe'
$clang = 'C:\Program Files\LLVM\bin\clang++.exe'

python quality_check.py --compiler $clang
& $xtensa -std=gnu++11 -Wall -Wextra -Werror -O2 -c shader_flow_quality.cpp -o quality_o2.o
& $xtensa -std=gnu++11 -Wall -Wextra -Werror -O3 -c shader_flow_quality.cpp -o quality_o3.o
& $xtensa -std=gnu++11 -Wall -Wextra -Werror -O2 -fstack-usage -c shader_flow_quality.cpp -o quality_stack_o2.o
& $xtensa -std=gnu++11 -Wall -Wextra -Werror -O3 -fstack-usage -c shader_flow_quality.cpp -o quality_stack_o3.o
python quality_preview.py
& $clang -std=c++17 -O3 -Wall -Wextra -Werror shader_flow_quality.cpp quality_cpp_bench.cpp ../../shader_flow.cpp -o quality_cpp_bench.exe
.\quality_cpp_bench.exe
```
