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
| Reconstruction | Q8 integer bilinear interpolation and independent double oracle | Clamped boundaries; supports degenerate 1×N/N×1 grids. INTERFERENCE and FRACTAL reconstruct compact state at full output resolution. |
| RGB565 decay | Three independent channel products and widened red/blue lanes | Exact `floor(channel*gain/256)` for every RGB565 color and gain 0–256. SPECTRAL and FRACTAL exercise the color kernels. |
| Color blending | Rounded per-channel RGB565 interpolation | Alpha 0–255, exact endpoints. No generic packed intermediate is added to the display path. |
| Diffusion | Scalar boundary oracle and contiguous row stencil | `(4C+N+S+E+W)/8`, zero exterior, disjoint input/output. |
| Cellular evolution | Scalar B3/S23, rolling column sums, native 32-cell bit-plane evaluation | Zero exterior; packed computation operates directly on 1-bit state. Conversion is outside the packed benchmark interval. |
| Particle updates | Array of structures and structure of arrays | Identical float operations and input resets; retained because the preferred layout is workload and compiler dependent. |
| Fractal iteration | Float Julia iteration, independent double oracle, LUT escape smoothing | Escape radius 2, bounded iteration count; log-log smoothing avoids per-pixel logarithms. |

The sine table occupies 2,048 bytes of read-only data. The first classic-target ELF placed it in `.flash.rodata`; it does not consume a 2 KiB mutable SRAM table. No lazy table initialization occurs during rendering, so simultaneous render readers cannot race a table constructor.

### Classic Xtensa code generation

The compiler-only receipt in [xtensa-codegen.json](../tests/kernels/evidence/xtensa-codegen.json) records GCC 8.4.0 `esp-2021r2-patch5`, `-O2`, `-fno-fast-math` and `-ffp-contract=off`, input hashes and the inspection command. These are assembly observations, **not cycle counts or physical timings**.

- Interpolated lookup emits integer loads, one integer multiply, shifts and sign handling, with no library call or 64-bit division in the loop.
- The branchless equivalent removes the interpolation's conditional branch in this compiler output. It is numerically identical for all 67,108,864 distinct interpolation inputs. It remains an experiment: the host benchmark favored the original lookup.
- The unrolled function has a substantially larger instruction footprint. Removing loop overhead is not automatically a useful exchange for flash instruction-cache pressure.
- Widened RGB565 lanes use two multiplies instead of three, but add masks and shifts. Static function instruction count increases from 25 to 29, so a target throughput gain cannot be inferred from multiply count alone.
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

These numbers are arena payloads, not total board RAM. Add each scene object's small allocation, the application, display strips, task stacks and driver/OS allocations. The only significant automatic render array is SPECTRAL's six row coefficients. Firmware heap/largest-block/stack telemetry supplies the physical accounting; native arena counts do not establish available internal SRAM on a board.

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

Compensation reduces RMS error in these cohorts. Its worst localized error in the Prism stress case increases from 68 to 82 compared with reconstruction without compensation; the improvement is not pointwise dominance. The error-location report below distinguishes localized source-center error from the field-wide RMS improvement. This scene is an explicitly approximate compact-grid rendering, not a claim of identity with native-resolution evaluation. [The recorded comparison](../tests/kernels/evidence/reconstruction-comparison.json) preserves all three experiments. The live independent reference is in `interferenceReferenceTests`.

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
| Bilinear reconstruction | Exact match with the double oracle over clamped and degenerate-grid cohorts. |
| Cellular/stencil alternatives | Exact output and multigeneration replay across ordinary boundaries and packed-word boundaries. |
| Fractal log-log LUT | Maximum 0.960832853 Q8 codes, or 0.00375325333 escape iterations, over 131,073 samples; limit 1.5 Q8 codes. |
| Float Julia versus double | 518,400 samples; 539 escape-iteration disagreements and 132 inside/outside disagreements at 96 iterations. Maximum iteration difference 46 near sensitive boundaries. |
| Phase rollover | Every preset initialized immediately before Q32 wrap; largest observed mean one-step change below one green-channel code with a monotone grayscale palette. Independent fractional-rate accumulators avoid division-induced wrap discontinuities. |

The Julia classification disagreement is approximately 0.0255% in the declared sample cohort. A small disagreement population does not bound every pixel's iteration error, and no bitwise float identity across host and ESP32 is asserted. Scenes retain exact fixed-seed replay within the tested build. Shader changes, compiler/precision changes and preset changes legitimately change the recorded frame hashes.

### Independent reaction-diffusion review

The kernel tests additionally review the population agent's Gray–Scott Q12 implementation against two independent oracles: an int64 implementation of its exact truncation contract, and a double implementation of the continuous arithmetic. Tests include periodic dimensions 1 and 2, concentration endpoints, feed/kill endpoints, and diffusion coefficients 0, 96, 128 and 256 in Q8.

The integer oracle agrees exactly. The one-step double comparison observed at most 3.03706684 Q12 concentration codes, below the explicit five-code bound. Three 5,000-step trajectories remain bounded and finite. However, their final RMS concentration disagreement with double is approximately 0.133, 0.100 and 0.086 for diffusion 96, 128 and 256. Pointwise final differences are much larger than one-step rounding error. This is recorded nonlinear trajectory divergence, **not numerical equivalence over time**. Similar mean concentrations or occupied areas do not make the two trajectories identical.

Local ASan, UBSan and float-cast-overflow execution supplements these tests. This container cannot run LeakSanitizer under its process supervisor; local execution uses `ASAN_OPTIONS=detect_leaks=0` and records that limitation. The repository CI is the separate integrated qualification gate. No native result establishes target timing, target heap stability or physical visual acceptance.

## Benchmarking

Build the native project and run:

```text
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
build/kernel_benchmark
```

The firmware serial command is `kernels 31`, accepting 3–101 repetitions. It temporarily releases the active scene, reclaims its arena, emits numerical checks and raw chronological samples, and reinitializes the selected scene from its seed afterward, then restores its controls and pause state. Its previous evolving state is not retained. The finite laboratory mode suspends scene updates and touch interaction while it runs; the integration review in [KERNELS-REVIEW.md](KERNELS-REVIEW.md) records the remaining timing/capture closure items. It does not flash or modify firmware. The runner's public API is [benchmark.h](../include/visions/kernels/benchmark.h): caller-owned arena, monotonic nanosecond callback, result/check callbacks and an optional yield callback.

The suite contains 17 workload cases, four warmups and identical input resets. Actual workspace allocation is 56,080 bytes; reserve 65,536 bytes. Hash inspection, resets, output and yields are outside timed intervals. Clock callback cost and preemption remain inside. Two 101-entry timing arrays and ordinary call frames are additional stack storage. Target stack high-water telemetry must establish its physical margin.

The [host receipt](../tests/kernels/evidence/host-benchmark.jsonl) is GCC 14.2.0 on the execution host. Selected observed medians are shown only to demonstrate functioning comparisons:

| Matched comparison | Host median reference / alternative |
|---|---:|
| Float sine / interpolated Q15, 320 outputs |2,374 /591 ns |
| Ordinary lookup / branchless equivalent |591 /671 ns |
| Ordinary lookup / four-sample unroll |591 /581 ns |
| Float direct field / separable lookup, 320×8 |24,456 /8,636 ns |
| Scalar Life / rolling columns / native packed state, 128×96 |164,389 /24,046 /4,208 ns |
| RGB565 scalar / separated lanes, 320×8 |5,551 /4,238 ns |
| Particle AoS / SoA, 512 particles |241 /350 ns |

These values are neither a controlled target experiment nor a forecast of CYD presentation FPS. Other engineering work ran on the host, and some observed tails greatly exceed the medians. The raw observations, p95 and maximum values are retained. Small differences such as lookup versus unrolling should not decide an embedded default from this host run. The branchless variant's different host result despite attractive Xtensa code generation is a useful negative result. Each field benchmark includes its strip's axis preparation; an entire frame that reuses those axes is a different workload.

Classic-CYD physical kernel results remain **NOT-RUN**. The firmware runner makes matched measurement available immediately after the owner has installed and identified the candidate.

## Remaining opportunities

- Compare the retained oscillator, layout, decay and packed-state alternatives on the actual classic target under the same clock, compiler, display load and memory placement. Record useful additional visual computation as well as presentation rate.
- Investigate a small native-resolution correction around INTERFERENCE source centers; use the recorded maximum-error coordinates and reference images to choose a correction region, then compare its cost with a denser simulation grid.
- Compare FRACTAL's 160×120 three-image temporal reconstruction with 80×60 faster computation and a native-resolution static view. Preserve motion cadence and image quality as separate quantities.
- Add a controlled Q16 or float Gray–Scott variant and compare morphology over long trajectories. The Q12 one-step bound is insufficient to choose long-run numerical quality.
- Measure code-cache effects of unrolling and concurrent rendering. Large instruction bodies and two-core access to flash-backed tables can change a microbenchmark's ordering.
- Promote native packed cellular state into additional visual specimens when the automaton's state model fits it. A pack/unpack wrapper around RGB565 would not provide the same computational benefit.
