> Historical supporting note restored for context. Workstation and board identifiers are omitted. This is not a new hardware run.

# Worlds route and projection cost review

**Test the 192-byte phase tables on Crystal Floodlands and Spectral Dunes after choosing the production batching configuration.** They preserve both quantized sine expressions over the complete phase domain. On the Windows host they reduced two-worker projection-update medians by 2.84% in Crystal and 4.72% in Dunes. The Xtensa O3 object grew by 265 allocated bytes before linking. Device presentation time for these tables is unmeasured. The separate four-depth terrain bound slowed five of nine native update cohorts and should remain an isolated experiment. Phase results (original evidence not included in this branch) · Depth results (original evidence not included in this branch) · Xtensa sections (original evidence not included in this branch)

## Physical starting point

The existing lookup arm's first playback repeat, B1, used the classic ESP32-D0WD-V3 at 240 MHz, LCD SPI at 40 MHz, full 320×240 RGB565, HUD off, AUTO horizon, 16-row strips and the default seed/controls/palette for each preset. Each of the nine cohorts contains 96 software-present intervals. All cleared the 100 ms hard floor. Four cohort medians exceeded the 83.333 ms aim. The comparison below uses one repeat to identify its exact route window. Both LUT repeats have the same four misses. Recorded B1 cohorts (original evidence not included in this branch) · Full A/B/B/A (original evidence not included in this branch)

| Scene | B1 present p50 | Excess over 12 FPS median | B1 maximum | B1 simulation p50 | B1 raster p50 |
|---|---:|---:|---:|---:|---:|
| Crystal Floodlands | 96.056 ms | 12.722 ms | 98.014 ms | 61.654 ms | 12.344 ms |
| Spectral Dunes | 95.120 ms | 11.786 ms | 96.992 ms | 60.751 ms | 13.264 ms |
| Cloudfall Gorge | 90.944 ms | 7.611 ms | 92.078 ms | 56.626 ms | 6.443 ms |
| Obsidian Metropolis | 84.027 ms | 0.693 ms | 87.293 ms | 49.572 ms | 9.391 ms |

The device advanced the simulation 384 times in these 96 presents for each of the four scenes. Simulation, raster and display telemetry describe partly overlapping phases. The four-update schedule gives batching more leverage than a small arithmetic change. The recorded scalar Spectral Dunes maximum of 99.994 ms leaves 6 μs to the hard floor. Historical device summary (original evidence not included in this branch) · Independent batching experiment (original evidence not included in this branch)

## What the projection actually does

The native counter build traversed the recorded B1 route window for every preset, using the same seed, controls and endpoint. It counted 3,412 logical updates. Each row below is a mean per logical update. The baseline depth count adds actual scalar visits to the four visits omitted by each proven-safe skip. Each instrumented indexed image was compared directly with the original. Raw counts (original evidence not included in this branch) · Windows host aggregates (original evidence not included in this branch)

| Scene | Depth visits | Visible terrain spans | Distinct visible map cells | Spans ≤3 pixels | Four-depth visits skipped | Two-worker update p50 change with skipping |
|---|---:|---:|---:|---:|---:|---:|
| Cloudsea Archipelago | 53,440 | 3,881 | 1,103 | 42.4% | 48.8% | −2.40% |
| The Amber Rift | 18,335 | 6,617 | 1,241 | 38.0% | 1.9% | +7.64% |
| Lumenopolis | 12,818 | 7,127 | 867 | 48.3% | 9.7% | +5.59% |
| Crystal Floodlands | 49,142 | 14,024 | 3,713 | 70.9% | 47.5% | −1.18% |
| Basalt Cathedral | 16,634 | 6,009 | 1,628 | 64.6% | 22.3% | +2.64% |
| Mycelial Expanse | 49,605 | 9,731 | 2,694 | 59.5% | 46.7% | −0.95% |
| Cloudfall Gorge | 25,254 | 8,306 | 2,774 | 62.5% | 16.1% | +6.20% |
| Obsidian Metropolis | 40,650 | 10,976 | 2,720 | 68.5% | 48.1% | −5.29% |
| Spectral Dunes | 53,440 | 15,170 | 5,949 | 77.3% | 32.1% | +5.67% |

Crystal's 8,877 water spans and Spectral's 9,478 sand spans per update repeat a phase interpolation and signed division throughout the frame. More than seven in ten spans in both scenes occupy at most three pixels, so setup repeats frequently relative to the number of output bytes written. A simulated direct-mapped cell cache, reset each update and private to each worker, would hit only 28.7% of Crystal's visible spans and 19.0% of Spectral's at 64 entries per worker. Even 256 per worker yield 43.6% and 29.7%. These are measured tag hits under the specified hash, before charging tag checks, cache initialization, misses and data storage. Counter implementation (original evidence not included in this branch)

The camera traveled an accepted route with exactly one collision-function call on each sampled update, including Lumenopolis's bounded neighborhood check inside that call. Each Rift or expedition-path update evaluated six centerline cells, versus 12,818–53,440 terrain depth visits per update across the nine scenes. A 128-entry centerline bake could reduce initial terrain construction from 16,384 center evaluations to 128 in the Rift and six enhanced builders, then support exact wrapped Q8 interpolation while flying. That is chiefly a scene-entry experiment. Adjacent identical ray vectors averaged 0.059 pairs among 319 adjacent pairs per projection, with a maximum of four. Reusing neighboring entire columns would have little scope on these routes. [Current route and ray arithmetic](../../../../src/population/worlds.cpp) · Per-update observations (original evidence not included in this branch)

## Exact phase tables

The river map has 32 two-byte entries with ten low phase bits per entry. The sand map has 64 entries with nine low bits each. A positive-half bin contains either one quantized output or two adjacent outputs. Its entry stores a base magnitude, the distance to the single crossing and an orientation bit. Integer addition carries into the magnitude at that crossing. The phase's half-turn bit restores the sign. This retains the frozen sine interpolator's signed truncation, including descending slopes. Generator and independent C++ tests check every phase. Both target arms keep the physical 16-byte material-base LUT enabled. Generated tables and arithmetic (original evidence not included in this branch) · Generator (original evidence not included in this branch) · Target source diff (original evidence not included in this branch)

The lookup replaces the Spectral sand expression and the river expression in the 64-focal enhanced projection. Crystal is the only current 64-focal preset using the River material. Amber and Cloudfall retain their own scalar river arithmetic through the existing compile-time focal split. No per-frame allocation or table initialization is needed. Native and target scene arena use remains 101,376 B by construction, and this arena size was checked on host. Target source diff (original evidence not included in this branch) · [Existing material and focal dispatch](../../../../src/population/worlds.cpp)

| Windows x64 phase timing | Serial update p50 | Two-worker update p50 | Two-worker full visual step p50 | Two-worker update wins | Two-worker update p99, baseline → tables |
|---|---:|---:|---:|---:|---:|
| Crystal Floodlands | −3.67% | −2.84% | −0.82% | 5/6 | 274 → 280 µs |
| Spectral Dunes | −3.76% | −4.72% | −1.50% | 6/6 | 294 → 285 µs |

The six repeats used alternating order within each matched step, reversed scene/worker order across repetitions and the real two-thread native executor. The full visual step includes the logical update and a complete CPU RGB565 raster. Host display transfer is excluded. Untouched presets also showed timing movement across the shared binary, including a 3.25% two-worker update decrease in Amber and a 1.77% increase in Basalt. Code layout, host scheduling and sample drift limit attribution. Across all presets the run retained 40,944 paired timings, 1,728 additional exact frame/control/horizon checks, and 393,216 C++ sine/divisor comparisons. Each of the two divisors was exercised at all 65,536 phases with three different high words. All cohorts and tails (original evidence not included in this branch) · Raw paired samples (original evidence not included in this branch) · Complete phase oracle (original evidence not included in this branch)

| Compiler resource | Baseline | Phase tables | Difference |
|---|---:|---:|---:|
| MSVC host object code | 23,432 B | 23,545 B | +113 B |
| MSVC host object read-only data | 990 B | 1,182 B | +192 B |
| Xtensa O3 object code | 45,374 B | 45,411 B | +37 B |
| Xtensa O3 literal pools | 948 B | 984 B | +36 B |
| Xtensa O3 read-only data | 596 B | 788 B | +192 B |
| Xtensa O3 allocated sections, before linking | 46,982 B | 47,247 B | +265 B |
| Xtensa compiler frame for `Worlds::update` | 176 B | 192 B | +16 B |
| Xtensa compiler frame for projection worker | 144 B | 144 B | 0 B |

All 48 named allocated sections of the locally rebuilt baseline object match the corresponding section bytes from the actual physical material-LUT object. Neither variant adds writable static data in this translation unit. Per-function frame sizes come from GCC stack-usage files. Final image size, on-device task stack high-water and software-present timing require a complete linked candidate and hardware capture. MSVC object sizes (original evidence not included in this branch) · Xtensa object sizes, SHA-256 and compiler flags (original evidence not included in this branch) · Baseline stack (original evidence not included in this branch) · Candidate stack (original evidence not included in this branch)

## Conservative four-depth bound

The tested candidate bakes one upper height bound per 4×4 tile, covering the tile and its next neighbors in both positive coordinates. At each four-depth group it biases the tile origin independently for negative ray components. The guard `3 * max(abs(ray_x), abs(ray_y)) <= 4 * 256` guarantees all four sample locations lie inside that wrapped 8×8 footprint. The minimum possible value of `(eye - height) * focal` occurs at the footprint maximum. When the skyline is below the projected horizon in image-row coordinates, the positive limit makes the last depth easiest to see. With a nonpositive limit the first is easiest. Failure of the visibility predicate at that easiest depth proves all four visits invisible. Short end groups and out-of-halo rays use the scalar path. Bound table (original evidence not included in this branch) · Per-ray guard (original evidence not included in this branch) · Group test (original evidence not included in this branch)

The independent helper checked 120,677,760 signed visibility groups and 89,522,176 wrapped coordinate cases. Four native timing repeats contain 27,296 paired full steps. Obsidian's update improved in 4/4 two-worker repeats, but its pooled update p99 rose from 977 to 1,193 µs on the shared host. Across nine preset p50s the median change was **+2.64% slower** with two workers and **+4.59% slower** serial. The 1,024-byte per-scene height table also needs 65,536 height-byte reads once on load. A preset-specific Obsidian test remains plausible if a later qualified image still misses there. It would need to preserve the current scalar path for the five losing routes. Proof results (original evidence not included in this branch) · Timing and tails (original evidence not included in this branch)

## Independent skyline check

All three specializations of this World's column renderer start at ceiling 240. Every accepted top is strictly smaller. The flat, short-strata, long-strata and building/spire cases each fill every row in `[top, old_ceiling)` with an index clamped to 1…255. Their union is a single solid bottom-aligned run per column. Arena allocation zeros newly acquired image storage before the first projection, including after a preset rebuild. After the new run has been written, walking upward from `new_ceiling - 1` erases exactly the old terrain prefix until the first pre-existing zero. Column ownership stays disjoint and `forRows` joins before rendering, hashing or view changes. The argument covers abrupt horizon and camera jumps, all-sky and all-terrain columns and repeated preset initialization. A renderer that writes holes into projected terrain would need its own proof. Peer implementation and tests (original evidence not included in this branch) · [Original arena initialization](../../../../include/visions/scene.h)

## Reproduce and qualify

Run from this directory with a new output directory each time. Windows host runs used Visual Studio 2022 x64 MSVC 19.38.33145, Release. The target object check used the locally installed classic ESP32 Xtensa GCC 8.4.0, its recorded O3 flags and pyelftools. The build scripts verify the SHA-256 of the frozen firmware input archive and work in a temporary directory. They do not operate a device.

```powershell
python -B run.py --out repeat-depth --runs 4
python -B run.py --phase --out repeat-phase --runs 6
python -B target_object.py repeat-xtensa
python -B verify.py
```

Both experiments used the same baseline source. For every scene the native runner replays from initialization to B1's real ending step. Timing starts at `ending_step - recorded_updates + 1`. The first repeat compares all 101,376 arena bytes, both scene state hashes and every RGB565 byte after every step in both modes. Each repeat verifies the fixed endpoint at step 126 and the captured playback endpoint against the actual B1 device state and RGB565 FNV values. Additional scenarios cover zero and nondefault seeds, serial/worker alternation, palette changes, 13-pixel raster slices and abrupt view-only as well as ordinary updates at AUTO, 0, 32, 64, 144 and 239. The host replay reconstructs route steps and images. The prior device capture supplies the physical timing. Host runner (original evidence not included in this branch) · Recorded endpoints and inputs (original evidence not included in this branch) · Frozen firmware source (original evidence not included in this branch)

The next physical comparison should apply the phase switch alone on the chosen released-style batching baseline, with the same material lookup selection in both arms. Test Crystal and Dunes first, then all nine fixed and ordinary-playback cohorts. Retain the existing 30 warmups, 96 samples, two runs per arm, 240/40 MHz clocks, native RGB565, 16-row strips, route-step replay, stack high-water, heap and exact endpoints. Accept the floor only when every individual interval is at most 100,000 µs. Report the number of separate 96-sample scene medians at or below 83,333 µs and the observed tail, with the two repeats shown separately. The phase tables' observed host gains alone do not establish either device threshold. [Physical operator and comparison method](../../evidence/worlds-material-lut-target-capture-001/README.md)
