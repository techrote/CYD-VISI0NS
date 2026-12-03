# Graphical computation laboratory

VISIONS-FOUNDATION-001 supplies five independent graphical systems and a portable comparison laboratory. The implementations use ordinary classic-ESP32 integer operations and single-precision arithmetic. No S3 vector instructions, PSRAM, audio engine or donor runtime is required.

## Contents

- **Research inheritance** — What the donor measurements establish, and why precision is selected per workload.
- **Implemented kernels** — Reference and competing implementations, numerical contracts and target code generation.
- **Five graphical systems** — Models, presets, parameters, memory and rendering choices.
- **Reconstruction experiments** — Measured visual error, rejected ordering and the selected interference reconstruction.
- **Numerical and lifecycle qualification** — Exact comparisons, bounded approximations, long trajectories and rollover checks.
- **Benchmarking** — Native and classic-target commands, recorded samples and interpretation limits.
- **Remaining opportunities** — Concrete experiments suggested by the implementation.

## Research inheritance

The [Diviner classic-CYD comparison](https://github.com/techrote/cyd-diviner/blob/771064d419c4391f8252a31107606f4a801e8186/evidence/S3-COMPARISON.md) measured a large interpolated oscillator at 318 µs in float and 109 µs in Q15. Its large modal workload favored float: 1,916 µs versus 3,713 µs in Q15. Those are historical donor workloads, not VISI0NS performance. They demonstrate why converting every mathematical system to fixed point would be an unsupported choice.

The [USBaudio DSP-PHY-001 campaign](https://github.com/techrote/USBaudio-ESP32S3/blob/12741dfa614b7adc75fc99dfcdf9fa002698ad8e/specimens/dsp/DSP-PHY-001/README.md) used ESP32-S3, IDF 5.5.6, GCC 14.2 and ESP-DSP 1.6.0 without concurrent USB/audio streaming. Its Q15 oscillator path was slower than its float path. Source inspection matters here: that Q15 variant uses 64-bit weighted interpolation and converts the result to float. VISI0NS computes a bounded **difference** between adjacent Q15 entries, so a 32-bit product is sufficient and the result can remain integer all the way to a palette index. This is an independent algorithmic adaptation, not a prediction of a target speed ratio.

The USBaudio trees at `768c0af7e81d6bbd490b41e8b4c214626e1087ec` and `12741dfa614b7adc75fc99dfcdf9fa002698ad8e` had no root license grant for the inspected DSP sources. No source code was imported. The inspected Diviner tree has an MIT license and its Visions implementation informed the rendering-model comparison; these five scenes and kernel implementations were written independently. No fonts, assets, audio or network code were copied. Exact research references are also in [PROVENANCE.md](PROVENANCE.md).

## Implemented kernels

| Operation | Implementations retained | Contract and use |
|---|---|---|
| Oscillator | Double oracle, float library sine, nearest Q15 table, interpolated Q15, branchless equivalent, four-sample unrolling, recursive float rotation | Unsigned Q32 phase wrapping; 1,024-entry read-only Q15 table. PLASMA, WARP and SPECTRAL exercise the lookup paths. |
| Spatial synthesis | Per-pixel float sine and separable axis tables plus diagonal lookup | Matched 320×8 three-wave field, at most one 8-bit intensity-code difference in the benchmark cohort. |
| Reconstruction | Q8 scalar bilinear interpolation, exact span-local column cache and independent double oracle | Clamped boundaries; supports degenerate 1×N/N×1 grids. INTERFERENCE and FRACTAL use the exact cache to reconstruct compact state at full output resolution. |
| RGB565 decay | Three independent channel products and widened red/blue lanes | Exact `floor(channel*gain/256)` for every RGB565 color and gain 0–256. SPECTRAL and FRACTAL exercise the color kernels. |
| Color blending | Rounded per-channel RGB565 interpolation and widened red/blue lane alternative | Alpha 0–255, exact endpoints and independent channel equality. The scalar path remains the scene baseline pending target measurement. |
| Display byte order | Shared scalar and alias-safe 32-bit pair routines from the display workstream | Matched 320×8 RGB565 strips. Both outputs are compared directly with an independent byte-order oracle outside timing. The adapter retains scalar conversion. |
| Diffusion | Scalar boundary oracle and contiguous row stencil | `(4C+N+S+E+W)/8`, zero exterior, disjoint input/output. |
| Cellular evolution | Scalar B3/S23, rolling column sums, native 32-cell bit-plane evaluation | Zero exterior; packed computation operates directly on 1-bit state. Conversion is outside the packed benchmark interval. |
| Particle updates | Array of structures and structure of arrays | Identical float operations and input resets; retained because the preferred layout is workload and compiler dependent. |
| Fractal iteration | Float Julia iteration, independent double oracle, LUT escape smoothing | Escape radius 2, bounded iteration count; log-log smoothing avoids per-pixel logarithms. |

The sine table occupies 2,048 bytes of read-only data. The [first classic-target ELF observation](../tests/kernels/evidence/xtensa-codegen-initial.json) placed it in `.flash.rodata`; it does not consume a 2 KiB mutable SRAM table. No lazy table initialization occurs during rendering, so simultaneous render readers cannot race a table constructor.

### Classic Xtensa code generation

The compiler-only receipt in [xtensa-codegen.json](../tests/kernels/evidence/xtensa-codegen.json) records GCC 8.4.0 `esp-2021r2-patch5`, `-O2`, `-fno-fast-math` and `-ffp-contract=off`, input hashes and the inspection command. These are assembly observations, **not cycle counts or physical timings**.

- Interpolated lookup emits integer loads, one integer multiply, shifts and sign handling, with no library call or 64-bit division in the loop.
- The branchless equivalent removes the interpolation's conditional branch in this compiler output. It is numerically identical for all 67,108,864 distinct interpolation inputs. It remains an experiment: the host benchmark favored the original lookup.
- The unrolled function has a substantially larger instruction footprint. Removing loop overhead is not automatically a useful exchange for flash instruction-cache pressure.
- Widened RGB565 lanes use two multiplies instead of three, but add masks and shifts. Static function instruction count increases from 25 to 29, so a target throughput gain cannot be inferred from multiply count alone.
- Rounded RGB565 blending replaces six ordinary products plus three multiply-high division sequences with four products and bounded shift/add division. Its entire function grows from 36 to 42 static instructions. It is retained as a competing implementation; this inspection does not select it over the scalar scene path.
- The fixed-grid reconstruction probe inlines the column cache and removes the generic scalar interpolation call from its pixel loop. Its 85-instruction body includes setup, bounds and cache-miss branches; comparing that entire body with the 16-instruction calling wrapper would omit the scalar callee's work. Neither count is a measured per-pixel cost.
- Both particle layouts emit two `mul.s` and two `add.s` operations per particle. The SoA form adds pointer-update work in this compiler output.
- Native packed Life uses ordinary shifts, XOR, AND and OR to count 32 neighborhoods in parallel. This is scalar bit-plane computation, not unavailable S3 SIMD.

## Five graphical systems

All scenes have three independent parameter presets, stable seeds, bounded arena allocation, no per-frame heap allocation and const rendering. The two normalized controls are always meaningful, but their interpretation belongs to each scene.

| Scene | Model and rendering | Presets | Controls | Actual arena bytes |
|---|---|---|---|---:|
| PLASMA | Four additive oscillators; separable axes, diagonal lookup and a mirrored radial-distance map; direct RGB565 spans | Silk chamber; Solar cells; Velvet interference | Spatial frequency; Contour depth | 39,520 |
| INTERFERENCE | Two, three or five coherent radial emitters; 81×61 signed field and full-resolution nonlinear presentation | Three sources; Prism choir; Double slit | Wavelength; Coherence | 54,351 |
| WARP | Nested phase modulation of two coordinate fields; no framebuffer | Liquid marble; Caustic lens; Woven space | Warp amplitude; Detail scale | 1,120 |
| SPECTRAL | Six separable standing-wave modes with independently evolving amplitudes; luminous nodal curves | Copper plate; Cathedral; Crossed membrane | Modal tension; Nodal width | 6,720 |
| FRACTAL | 160×120 Julia computation; three compact intensity images, bounded row work and temporal crossfade | Ember archipelago; Glass dendrites; Spiral garden | Magnification; Iteration depth | 57,600 |

These numbers are arena payloads, not total board RAM. Add each scene object's small allocation, the application, display strips, task stacks and driver/OS allocations. Automatic render state includes SPECTRAL's six row coefficients and the small span-local reconstruction caches. Firmware heap/largest-block/stack telemetry supplies the physical accounting; native arena counts do not establish available internal SRAM on a board.

Default seeds are PLASMA `0x504c4153`, INTERFERENCE `0x57415645`, WARP `0x57415250`, SPECTRAL `0x4d4f4445` and FRACTAL `0x4a554c49`. The complete application exposes these scenes through the same selector, presets, palettes, pause/reset and parameter controls as the population scenes.

FRACTAL computes 12 rows per update and completes a new 160×120 image every ten update calls. One previous completed image, one current completed image and one private work image prevent partially updated rows from reaching the renderer. The two completed images crossfade while the next image is computed. At 60 logical updates/s this gives six newly computed images/s, with independently controlled presentation; this is an algorithmic cadence, not a measured board frame rate. Initialization computes one complete image, so its work belongs to scene-transition timing. Parameters take effect when a new work image begins.

## Reconstruction experiments

INTERFERENCE initially applied contrast, clipping and absolute-value folding on the coarse grid and then interpolated that result. This destroyed nodal crossings between grid samples. A direct 320×240 double-precision field made the degradation measurable. The selected implementation instead retains the signed wave sum in the grid, reconstructs it first, and applies the nonlinear operations at output resolution. A small frequency-dependent inverse tent-filter compensation is computed once per update; it does not add a per-pixel transcendental operation or change the memory allocation.

The reference tests use the same sources, seed, phase schedule and controls. All values below are errors in 8-bit intensity before palette lookup. The default cohort uses both parameters 0.5; the stress cohort uses both 1.0.

| Preset / cohort | Original RMS | Reconstruct before nonlinear RMS | Selected compensated RMS | Selected maximum error |
|---|---:|---:|---:|---:|
| Three sources / default |5.901 |3.281 |1.912 |34 |
| Three sources / stress |19.406 |6.841 |4.366 |29 |
| Prism choir / default |17.240 |5.995 |3.512 |20 |
| Prism choir / stress |41.325 |13.148 |8.201 |82 |
| Double slit / default |9.560 |2.765 |1.662 |12 |
| Double slit / stress |26.145 |6.010 |4.112 |38 |

Compensation reduces RMS error in these cohorts. Its worst localized error in the Prism stress case increases from 68 to 82 compared with reconstruction without compensation; the improvement is not pointwise dominance. That maximum occurs at `(163,50)`, exactly at a source center, where the radial wave is poorly represented by the compact grid. Three sources/default also peaks at its source center `(163,62)`, while Three sources/stress peaks 54.9 pixels from its nearest source. A source-local correction therefore cannot be assumed to resolve every cohort's maximum. This scene is an explicitly approximate compact-grid rendering, not a claim of identity with native-resolution evaluation. [The recorded comparison](../tests/kernels/evidence/reconstruction-comparison.json) and [all-alternative review sheet](../tests/kernels/evidence/interference-alternatives.png) preserve all three experiments. The live independent reference is in `interferenceReferenceTests`.

The selected scalar arithmetic was then reorganized without changing its image: a span-local cache computes vertically interpolated column pairs once and reuses them across enlarged output pixels. Adjacent source cells reuse the previous right column. Multiplications retain their full precision until one final rounding step, so the result matches scalar bilinear interpolation exactly, including clamped edges. Both scalar and cached routines remain executable benchmark cases. [All 235 preview fingerprints match](../tests/kernels/evidence/cached-preview-equivalence.json) the pre-cache renderer; independent per-sample oracle tests establish exactness separately from those supplementary image hashes. The cache adds no persistent scene allocation and no shared mutable state.

### Bounded source correction versus a denser grid

The independent [local reconstruction experiment](../tests/kernels/compare_interference.cpp) implements seven additional candidates without changing the live scene: a three-pixel grid, and native-pixel source patches of radius 4, 8 or 12 pixels with hard or smooth boundaries. All original rendering alternatives remain available. Each patch precomputes Q7 distance maps to **every** source and updates the complete wave sum at its native output pixels. These are local evaluations of the integer/LUT algorithm; they still approximate the independent double reference. A feathered patch blends signed wave values **before** absolute-value folding and clipping, preserving subpixel nodal crossings.

The declared cohort is three presets × three frequency controls × three independently varied contrast controls × three update counts (60, 180, 600), using seed `0x57415645`: **81 complete 320×240 images per candidate**. The laboratory baseline agrees pixel for pixel with the actual scene in all 81 cohorts, giving 6,220,800 direct live-scene pixel comparisons. Optimized and ASan/UBSan/float-cast-overflow runs agree exactly on every quality record. [The summary](../tests/kernels/evidence/interference-local-summary.json), [raw chronological samples](../tests/kernels/evidence/interference-local-raw.jsonl), [full-image comparison](../tests/kernels/evidence/interference-local-comparison.png) and [enlarged source-centre samples](../tests/kernels/evidence/interference-local-source.png) retain the evidence.

| Candidate | Maximum array arena, bytes | Cohorts with lower RMS / equal / higher | Cohorts with lower maximum / equal / higher | Prism stress RMS / mean absolute / maximum |
|---|---:|---:|---:|---:|
| Selected 4-pixel grid |54,351 |0 /81 /0 |0 /81 /0 |8.201 /5.053 /82 |
| Radius-4 hard patch |59,621 |79 /2 /0 |73 /8 /0 |8.110 /5.006 /50 |
| Radius-4 feathered patch |59,621 |78 /3 /0 |73 /8 /0 |8.132 /5.024 /50 |
| Radius-8 hard patch |73,141 |80 /1 /0 |74 /7 /0 |8.034 /4.932 /50 |
| Radius-12 hard patch |94,981 |81 /0 /0 |76 /5 /0 |7.957 /4.849 /50 |
| Compensated 3-pixel grid |96,228 |81 /0 /0 |55 /8 /18 |5.333 /3.337 /68 |

Array accounting uses the application's actual `Arena` allocator, including alignment between grid and patch arrays. It excludes the small descriptors and scene object that an embedded adaptation would require. The host experiment allocates its vectors only during setup. The five-source radius-4 candidate adds **5,270 bytes** and evaluates 251 local pixels; its arrays fit within the existing 84,672-byte application maximum. The denser grid uses 108×81 samples and increases that maximum. Radius-12 and denser-grid choices therefore have a different admission cost even though both remain below 96 KiB of array storage.

The hard radius-4 patch removes the recorded Prism source-centre peak, moving the remaining maximum to `(72,58)`. It improves both RMS and mean absolute error in 79 cohorts; two clipped cohorts are unchanged. It does **not** dominate every pixel: 22 individual pixel comparisons across the complete 81-cohort experiment become worse, with at most two such pixels in one image. The denser grid improves RMS and mean absolute error in every cohort, but its maximum error rises in 18 cohorts, by as much as 14 intensity codes. That is a retained negative result against using density alone as an error guarantee.

Host timing uses four warmups and 31 observations, rotating candidate order and retaining every sample, median, p95 and maximum. Field update and full-resolution intensity reconstruction are timed separately. Phase/gain setup, initialization, palette mapping, hashes and LCD transfer are outside those intervals. The median of the 81 matched field-time ratios is **1.145** for radius-4 hard patches and **1.927** for the denser grid; the corresponding raster-time ratios are **1.005** and **1.031**. Other engineering ran concurrently, and small raster differences are inconclusive. In the historical Prism stress cohort specifically, field medians were 118,994 ns selected, 138,169 ns radius-4 hard and 228,578 ns denser; raster medians were 402,674, 405,850 and 424,426 ns. These are functioning host workload measurements, not target speed or FPS claims.

The radius-4 hard patch is a credible small optional correction, while a denser grid is a broader quality/memory tradeoff. Neither is selected automatically. Source-local correction does not remove remote reconstruction error; additional seeds, motion around the patch boundary, RGB565 palette consequences and actual classic-target cost remain promotion criteria. The frozen 23-case/14-gate physical kernel protocol is unchanged.

Reproduce the standalone experiment from the repository root:

```sh
g++ -std=c++17 -O2 -g -fno-fast-math -ffp-contract=off -Wall -Wextra -Wpedantic -Wshadow -Werror -Iinclude \
  tests/kernels/compare_interference.cpp src/kernel_scenes/*.cpp \
  src/kernels/math.cpp src/kernels/fractal.cpp src/kernels/sine_table.cpp -o compare-interference
./compare-interference interference-images > interference-raw.jsonl
```

Build the same sources with `-O1 -fsanitize=address,undefined,float-cast-overflow -fno-omit-frame-pointer -fno-sanitize-recover=all` for the sanitizer run, supplying `--no-timing` after its image directory. `tests/kernels/report_interference.py --raw interference-raw.jsonl --sanitized interference-sanitized.jsonl --images interference-images --output interference-report` validates numerical identity and every timing summary before generating the review artifacts. Local LeakSanitizer remains disabled under the process supervisor; integrated CI is the separate final-source gate.

### Extended seeds and motion: retain the current renderer

**The broader experiment finds material boundary regressions, so neither local correction is promoted.** A hard radius-4 patch worsens boundary-gradient RMS in **215 of 270 trajectories**. Feathering reduces that count to four, but can increase an individual pixel's absolute error by 22 intensity codes. Improved full-frame RMS is insufficient to choose either correction.

The extended cohort uses six additional seeds (`0`, `1`, `0x12345678`, `0x89abcdef`, `0xdeadbeef`, `0xffffffff`), all three presets, five parameter pairs (`0/0`, `.5/.5`, `1/1`, `1/0`, `0/1`), and three windows of 24 consecutive updates. The windows begin at update 180, around the first emitter's Q32 wrap, and at update 4,000,000,000. The last window uses the exact closed form of the constant-step unsigned phase accumulators; it does not claim to have executed four billion updates. This yields **270 trajectories, 6,480 independent reference images and 25,920 candidate images**. Ninety additional live-scene anchors match all 6,912,000 pixels, and 20,700 consecutive source-phase checks pass. The host reference caches unquantized distances; every seed/preset/parameter anchor also checks that cached double oracle against the original direct double oracle.

Optimized and ASan/UBSan/float-cast-overflow execution produce exactly identical complete motion observations. The original 81-cohort experiment and its artifacts remain intact; all 648 original candidate quality records are unchanged after adding the new test modes. [The extended summary](../tests/kernels/evidence/interference-motion-summary.json), [raw motion observations](../tests/kernels/evidence/interference-motion-raw.jsonl) and [sanitizer observations](../tests/kernels/evidence/interference-motion-sanitized.jsonl) bind the executed source snapshots. No new target timing was collected.

Three metrics examine different properties. **Spatial error** compares each intensity with its double reference. **Temporal error** compares each consecutive-frame intensity change with the reference change. **Boundary-gradient error** compares the intensity difference across horizontal/vertical pixel pairs that cross the hard radius-4 mask. That same set of pairs is used for every candidate, including the feathered patch and denser grid.

| Candidate | Spatial RMS better / equal / worse | Temporal RMS better / equal / worse | Boundary-gradient RMS better / equal / worse |
|---|---:|---:|---:|
| Radius-4 hard |269 /1 /0 |269 /1 /0 |48 /7 /215 |
| Radius-4 feathered |269 /1 /0 |269 /1 /0 |257 /9 /4 |
| Compensated 3-pixel grid |270 /0 /0 |264 /0 /6 |259 /6 /5 |

The following maxima are increases in **absolute error at the same pixel, time interval or boundary pair**, not differences between separate images' worst pixels. All values are 8-bit intensity codes before palette mapping.

| Candidate | Largest same-pixel spatial regression | Largest same-pixel temporal regression | Largest same-pair boundary regression |
|---|---:|---:|---:|
| Radius-4 hard |4 |4 |48 |
| Radius-4 feathered |22 |6 |14 |
| Compensated 3-pixel grid |88 |32 |38 |

For example, the hard patch's boundary error rises from 2 to 50 codes between `(109,182)` and `(110,182)` in Prism, seed 0, controls `1/1`, update 4,000,000,009. Feathering's worst spatial regression occurs at `(238,93)`, seed `0x89abcdef`, update 4,000,000,013: absolute error rises from 2 to 24 codes. A smoother mask therefore does not guarantee lower error after nonlinear folding. Native replay reproduces the signed errors for all nine worst metric/candidate combinations; [the annotated native RGB565 Ion samples](../tests/kernels/evidence/interference-motion-worst.png) show their locations.

Whole-image maxima tell a different story. Neither patch increases any sampled frame's maximum spatial or temporal error, because larger errors elsewhere can dominate that statistic. Nevertheless, an individual frame's maximum boundary error increases by as much as **20 codes for hard correction** and **8 for feathering**. The denser grid increases some frame maxima by 12 spatial codes and 14 temporal codes. These distinctions prevent a small RMS improvement from hiding a visible local seam.

Animated native crops retain the [hard boundary case](../tests/kernels/evidence/interference-motion-patch4-hard-boundary.gif), [feathered spatial case](../tests/kernels/evidence/interference-motion-patch4-feather-spatial.gif) and [denser-grid temporal case](../tests/kernels/evidence/interference-motion-grid3-compensated-temporal.gif). They use the project's actual quantized Ion palette and nearest-neighbor enlargement. Playback deliberately slows each logical update to 80 ms and gives the final sample a 600 ms pause before restarting the 24-frame window: each loop lasts 2,440 ms. These are visual inspection media, not presentation-rate measurements. After encoding, the reporter decodes every composited RGB frame and compares complete pixel bytes and the complete duration timeline with the native input images. Identical adjacent-frame coalescing is accepted only when the resulting RGB timeline is exact. The summary binds each input/decoded frame hash and duration, GIF length/hash, dimensions and infinite-loop setting. Rejection tests cover changed pixels, changed durations and loop settings. Physical LCD color, motion and touch acceptance remain NOT-RUN.

Run the additional experiment with `compare-interference motion-images --motion > motion.jsonl`; repeat with the sanitizer executable to obtain its independent JSON. The command contains no performance repetitions. Generate the validated summaries and native replays with:

```sh
python tests/kernels/report_interference_motion.py \
  --raw motion.jsonl --sanitized motion-sanitized.jsonl \
  --exe ./compare-interference --work motion-replays --output motion-report
```

An individual observation is reproducible through `compare-interference replay-images --motion-frame PRESET SEED FREQUENCY CONTRAST UPDATE`, which writes reference and all four candidate images at the specified update and the preceding update. The original `--no-timing` 81-cohort qualification and default timing mode are unchanged. Further correction work should explicitly constrain boundary and temporal error, alongside field cost and arena use, before requesting owner evaluation of a new renderer.

SPECTRAL's first presentation used a very narrow white-core threshold. Inspection showed isolated bright samples on otherwise smooth nodal lines. The selected continuous cubic white contribution broadens that highlight and removes the threshold discontinuity. FRACTAL's initial integer escape bands were replaced with an interpolated log-log correction and completed-image crossfading. Its auxiliary table contains 514 bytes; measured interpolation error is below 0.004 escape iterations in the sampled range.

## Numerical and lifecycle qualification

[test_kernels.cpp](../tests/kernels/test_kernels.cpp) contains independent numerical oracles and fixed-seed graphical replay. [Native evidence](../tests/kernels/evidence/native-checks.txt) records the executed results. Tests cover allocation rejection, invalid preset rejection, complete reinitialization after a different preset, arbitrary span partitioning, distinct preset images and unchanged state hashes across rendering. A deterministic fake clock separately checks callback lifetime, all case/gate counts, chronological observations, upper-median and nearest-rank percentile reporting, valid zero-duration quantization, backward-clock rejection and workspace failure.

| Check | Observed result / explicit scope |
|---|---|
| Interpolated Q15 sine | Max error 1.05173031 Q15 codes, RMS 0.39278988 across 262,144 phase samples; limit 1.1 codes. |
| Nearest sine alternative | Max error 201.009139 codes in the same cohort; preserved as a lower-quality alternative, not the selected visual default. |
| Branchless Q15 arithmetic | Exact equality over all 67,108,864 interval/fraction combinations; the six unused low phase bits cannot change either result. |
| Recursive rotation | Maximum sine error 1.37039228e−5 and norm error 2.62948169e−5 across 4,096 blocks of 320 samples; limits 3e−5 and 4e−5. Reset at block boundaries. |
| RGB565 scale | All 65,536 colors × 257 gains match the channel oracle exactly. |
| RGB565 blending | All 65,536 colors × 256 alpha values, with a full-color permuted partner, match the scalar channel oracle. This is a declared 16,777,216-pair cohort, not all possible color pairs. |
| Bilinear reconstruction | Scalar and cached paths match the double oracle over clamped, arbitrary-order, adjacent-column and degenerate-grid cohorts. |
| Cellular/stencil alternatives | Exact output and multigeneration replay across ordinary boundaries and packed-word boundaries. |
| Fractal log-log LUT | Maximum 0.960832853 Q8 codes, or 0.00375325333 escape iterations, over 131,073 samples; limit 1.5 Q8 codes. |
| Float Julia versus double | 518,400 samples; 539 escape-iteration disagreements and 132 inside/outside disagreements at 96 iterations. Maximum iteration difference 46 near sensitive boundaries. |
| Phase rollover | All 15 presets of the five kernel-owned scenes initialized immediately before Q32 wrap; largest observed mean one-step change below one green-channel code with a monotone grayscale palette. Independent fractional-rate accumulators avoid division-induced wrap discontinuities. This check does not cover every population scene. |

The Julia classification disagreement is approximately 0.0255% in the declared sample cohort. A small disagreement population does not bound every pixel's iteration error, and no bitwise float identity across host and ESP32 is asserted. Scenes retain exact fixed-seed replay within the tested build. Shader changes, compiler/precision changes and preset changes legitimately change the recorded frame hashes.

### Independent reaction-diffusion review

The kernel tests additionally review the population agent's Gray–Scott Q12 implementation against two independent oracles: an int64 implementation of its exact truncation contract, and a double implementation of the continuous arithmetic. Tests include periodic dimensions 1 and 2, concentration endpoints, feed/kill endpoints, and diffusion coefficients 0, 96, 128 and 256 in Q8.

The integer oracle agrees exactly. The one-step double comparison observed at most 3.03706684 Q12 concentration codes, below the explicit five-code bound. Three 5,000-step trajectories remain bounded and finite. However, their final RMS concentration disagreement with double is approximately 0.133, 0.100 and 0.086 for diffusion 96, 128 and 256. Pointwise final differences are much larger than one-step rounding error. This is recorded nonlinear trajectory divergence, **not numerical equivalence over time**. Similar mean concentrations or occupied areas do not make the two trajectories identical.

The population workstream subsequently compared Q12, truncating Q15, rounded Q15 and floating-point trajectories under the actual visual presets. It found numerical freezing in Q12 Fingerprint and selected rounded Q15 concentrations in the same 16-bit containers. The retained Q12 tests above continue to characterize that alternative; they are not the selected scene's precision contract. [Population morphology evidence](../tests/population/evidence/morphology-comparison.json), its independent integer oracle and the [specimen documentation](SPECIMENS.md) record the selected rounding semantics and long-run image consequences.

### Shared simulation/render worker integration

The independent [App integration test](../tests/compute_integration.cpp) compares a serial application with an application whose MORPHOGEN, RETICULUM and FLUID simulation jobs reuse the same persistent worker as rendering. The refreshed snapshot covers all **18 scenes and 54 default-model presets**, including nine parallel-update presets, plus all six alternate-model presets of FP32 MORPHOGEN and first-order FLUID. Three alternate FLUID presets also share computation; FP32 MORPHOGEN remains serial and is checked with the executor still installed. Dynamic controls, model switches, paused updates, odd/even/one-row strips, display rejection followed by scene replacement, reset, invalid admission, worker shutdown/restart and null-executor fallback are included. Callback instrumentation verifies exactly-once row visitation and synchronous completion. Full used-arena comparisons and exact complete-frame comparisons are separate from state hashes. Optimized, ASan/UBSan/float-cast-overflow and separate ThreadSanitizer executions each pass **3,312 state/arena comparisons, 540 exact frames and 84 lifecycle checks**, with 6,765 instrumented calls covering 352,995 rows. The [source-pinned receipt](../tests/kernels/evidence/compute-integration.json) retains commands and output identities; the [17-scene receipt](../tests/kernels/evidence/compute-integration-17.json) and [18-scene serial-FLUID receipt](../tests/kernels/evidence/compute-integration-18-serial-fluid.json) remain historical. The display workstream's primitive and actual-ESP32-adapter models separately qualify the underlying executor. Host throughput measurements live in `display_compute_benchmark`; they do not predict classic-target speedup.

The earlier [23-case source snapshot](../tests/kernels/evidence/native-qualification.json) passes 555 kernel checks under optimized native execution and ASan/UBSan/float-cast-overflow. A second optimized run writes all 24 reference/alternative images and passes 579 checks including those output checks. The subsequent [timing-array relocation snapshot](../tests/kernels/evidence/timing-arena-qualification.json) passes **565 checks** in both optimized and sanitizer execution, adding bounded arena-admission tests while preserving all 23 workload outputs and 14 gates. This container cannot run LeakSanitizer under its process supervisor; local execution uses `ASAN_OPTIONS=detect_leaks=0` and records that limitation. The repository CI is the separate integrated qualification gate. No native result establishes target timing, target heap stability or physical visual acceptance.

## Benchmarking

Build the native project and run:

```text
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
build/kernel_benchmark
```

The firmware serial command is `kernels 31`, accepting 3–101 repetitions. It temporarily releases the active scene, reclaims its arena, emits numerical checks and raw chronological samples, and reinitializes the selected scene from its seed afterward, then restores its controls and pause state. Its previous evolving state is not retained. The finite laboratory mode suspends scene updates and touch interaction while it runs. The integration review in [KERNELS-REVIEW.md](KERNELS-REVIEW.md) records the resolved bounded UART barrier, capture validation and remaining evidence distinctions. It does not flash or modify firmware. The runner's public API is [benchmark.h](../include/visions/kernels/benchmark.h): caller-owned arena, monotonic nanosecond callback, result/check callbacks and an optional yield callback.

The frozen suite contains **23 workload cases and 14 numerical gates**, four warmups and identical input resets. It includes scalar/cached reconstruction, scalar/pair byte swapping and scalar/lane color blending as matched 320×8 workloads. Actual aligned workspace allocation is **57,696 bytes**; reserve 65,536 bytes. The two 101-entry timing arrays now occupy 1,616 bytes of that reclaimed arena, admitted and zeroed before numerical gates and timing, instead of the caller's stack. Earlier receipts used a 56,080-byte arena plus those stack arrays. Hash inspection, resets, output, sorting and yields remain outside timed intervals. Clock callback cost and preemption remain inside. Ordinary call frames, sorting and nested callbacks still consume stack; target stack high-water telemetry must establish the physical margin.

The [23-case host receipt](../tests/kernels/evidence/host-benchmark-23.jsonl) is GCC 14.2.0 on the execution host, tied to the source snapshot above. Earlier 17- and 19-case receipts are retained separately. Selected observed medians are shown only to demonstrate functioning comparisons:

| Matched comparison | Host median reference / alternative |
|---|---:|
| Float sine / interpolated Q15, 320 outputs |2,475 /581 ns |
| Ordinary lookup / branchless equivalent |581 /661 ns |
| Ordinary lookup / four-sample unroll |581 /561 ns |
| Float direct field / separable lookup, 320×8 |24,496 /8,566 ns |
| Scalar Life / rolling columns / native packed state, 128×96 |153,628 /23,244 /4,228 ns |
| RGB565 scalar / separated lanes, 320×8 |5,551 /4,238 ns |
| Particle AoS / SoA, 512 particles |241 /350 ns |
| Scalar / cached bilinear reconstruction, 320×8 |15,719 /4,378 ns |
| Scalar / paired RGB565 byte swap, 320×8 |471 /441 ns |
| Scalar / widened-lane RGB565 blend, 320×8 |12,253 /10,309 ns |

These values are neither a controlled target experiment nor a forecast of CYD presentation FPS. Other engineering work ran on the host, and some observed tails greatly exceed the medians. The raw observations, p95 and maximum values are retained. Small differences such as lookup versus unrolling or the two byte swaps should not decide an embedded default from this host run. The branchless variant's different host result despite attractive Xtensa code generation, and the slower SoA particle update, are useful negative results. Each field benchmark includes its strip's axis preparation; an entire frame that reuses those axes is a different workload.

Classic-CYD physical kernel results remain **NOT-RUN**. The firmware runner makes matched measurement available immediately after the owner has installed and identified the candidate.

## Remaining opportunities

- Compare the retained oscillator, layout, decay and packed-state alternatives on the actual classic target under the same clock, compiler, display load and memory placement. Record useful additional visual computation as well as presentation rate.
- Resolve or explicitly accept the retained INTERFERENCE corrections' demonstrated local boundary and temporal regressions before considering promotion, then measure any qualified candidate on the classic target. The original 81-cohort result reduces the Prism peak within the application's arena maximum, but the additional 270 trajectories establish that neither patch nor denser grid dominates the selected renderer pointwise.
- Compare FRACTAL's 160×120 three-image temporal reconstruction with 80×60 faster computation and a native-resolution static view. Preserve motion cadence and image quality as separate quantities.
- Measure the retained Q12, truncating/rounded Q15 and floating-point Gray–Scott alternatives on the target, using the population workstream's actual morphology comparison as the quality constraint. The Q12 one-step bound is insufficient to choose long-run numerical quality.
- Measure code-cache effects of unrolling and concurrent rendering. Large instruction bodies and two-core access to flash-backed tables can change a microbenchmark's ordering.
- Promote native packed cellular state into additional visual specimens when the automaton's state model fits it. A pack/unpack wrapper around RGB565 would not provide the same computational benefit.
