# Numerical synthesis: DSP ideas for the classic CYD

**Disposition: Draft/HOLD. Changed-source physical CYD execution: NOT-RUN.**

The delivered numerical work concentrates on the existing oil field generator. It reuses coherent lattice values, moves row-invariant work out of the sample loop, and retains the original integer interpolation rules. The selected helper is portable C++ with caller-owned state. It introduces no S3 instructions, ESP-DSP dependency, PSRAM requirement, framebuffer, or communication service.

This document separates three kinds of evidence: immutable historical donor measurements, reproducible tests of the new implementation, and source-derived resource arithmetic. Native timings must remain labelled HOST_NATIVE. Build success and native output equality do not establish classic-ESP32 timing, LCD cadence, or physical image quality.

## Source identities and intake

| Inspected source | Immutable revision | Scope used here |
| --- | --- | --- |
| CYD physical oil/reference PR #12 | [20dc3aafe921455482ca889df9d8e634eac41312](https://github.com/techrote/CYD-VISI0NS/tree/20dc3aafe921455482ca889df9d8e634eac41312/experiments/physical-envelope-001) | Original integer noise, two fields, reconstruction and frame controls |
| USBaudio accepted DSP-03 / RAG-S3-ACCEL | [768c0af7e81d6bbd490b41e8b4c214626e1087ec](https://github.com/techrote/USBaudio-ESP32S3/tree/768c0af7e81d6bbd490b41e8b4c214626e1087ec/specimens/dsp/DSP-03-rag-s3-accel-001) | Portable numerical alternatives, exact contracts and explicit S3 backend |
| USBaudio physical DSP PR #28 | [12741dfa614b7adc75fc99dfcdf9fa002698ad8e](https://github.com/techrote/USBaudio-ESP32S3/tree/12741dfa614b7adc75fc99dfcdf9fa002698ad8e/specimens/dsp/DSP-PHY-001) | Actual isolated S3 measurements and memory sweep |
| USBaudio synthesis population PR #26 | [31fe3e363f74536eadfc3a37e0c258432a4447b0](https://github.com/techrote/USBaudio-ESP32S3/tree/31fe3e363f74536eadfc3a37e0c258432a4447b0) | Sine table/error comparisons and modal layout comparisons |
| USBaudio effects population PR #27 | [4ea56d24711af23c35d9e064c6f7fa0971b1a235](https://github.com/techrote/USBaudio-ESP32S3/tree/4ea56d24711af23c35d9e064c6f7fa0971b1a235) | Bounded storage, interpolation quality and control-rate ideas |
| Read-only Diviner evidence | [771064d419c4391f8252a31107606f4a801e8186](https://github.com/techrote/cyd-diviner/tree/771064d419c4391f8252a31107606f4a801e8186) | Independently recorded classic/S3 configured-system comparisons |

These are intake snapshots, not a claim that a moving branch will retain this head. No donor repository or separately owned VIBEWARE source is changed. The new helpers are an adaptation of the CYD's existing integer field, informed by donor computational ideas; no vendor assembly is copied.

DSP-03's accepted project specifies IDF 5.4.2. The physically executed DSP-PHY build instead used IDF 5.5.6, Xtensa GCC 14.2.0 and ESP-DSP 1.6.0 at `3a8bade3e4f702770cc8e9ff22329c803acea51b`. Its source manifest binds byte-identical copies of the accepted numerical kernels. The board was an S3 rev 0.2, configured at 240 MHz, with 4 MiB flash and 2 MiB PSRAM; the benchmark task ran on CPU0 without USB/audio streaming. The retained target run contains 83 checks with zero failures, 162 benchmark configurations, 101 repetitions per case, 16,362 paired observations and 38 quality rows. This is isolated S3 evidence, not a streaming budget. [DSP-PHY identity and results](https://github.com/techrote/USBaudio-ESP32S3/blob/12741dfa614b7adc75fc99dfcdf9fa002698ad8e/specimens/dsp/DSP-PHY-001/README.md)

## What the donor evidence actually supports

The following are historical S3 medians in microseconds. Most rows use 512 frames/elements; the last row explicitly uses 8,192 elements. They are reproduced to identify useful computational ideas, never to predict a CYD speedup.

| Matched donor alternatives | Historical S3 medians, µs | Consequence for this implementation |
| --- | ---: | --- |
| Scalar / unrolled float dot | 18 / 11 | Hoist repeated work; benchmark loop shape |
| Scalar / AES3 float dot | 18 / 4 | Explicit S3 backend only |
| Float / Q15 oscillator | 56 / 103 | Do not assume integer conversion is faster |
| Direct / table phase modulation | 862 / 772 | Bound lookup error and account for table cost |
| Scalar / AES3 biquad DF2 | 69 / 37 | Backend-specific evidence, not a portable ratio |
| 32-mode AoS / SoA | 1,482 / 1,473 | Layout alone can have little effect |
| Scalar / unrolled 64-tap FIR | 1,134 / 675 | Useful work sharing depends on the actual loop |
| Scalar / AES3 512-point FFT including stated setup | 355 / 244 | Include required copy and permutation work |
| Internal / PSRAM scalar dot, 8,192 elements | 274 / 4,404 | Working set and placement can dominate arithmetic |

All table values come from the [selected physical measurements](https://github.com/techrote/USBaudio-ESP32S3/blob/12741dfa614b7adc75fc99dfcdf9fa002698ad8e/specimens/dsp/DSP-PHY-001/evidence/selected-measurements.json). The FFT alternatives include input copy, with bit reversal additionally named for the vendor path. The 8,192-element PSRAM result is not a universal PSRAM multiplier: smaller warm-buffer rows in the same capture behave differently.

The read-only Diviner comparison gives a useful counterexample to universal precision advice. Its classic-CYD large oscillator records 318 µs float versus 109 µs Q15, while the large modal case records 1,916 µs float versus 3,713 µs Q15. The different implementations and workloads matter. That comparison also explicitly separates the classic image's background audio/instrumentation and 40 MHz flash from the standalone S3 image and 80 MHz flash; its cross-board ratios do not isolate the ISA. CYD source is `a4549f87cef05d19d9acf96d59ae95a2435ebb67`; S3 source is `174a79670d4b0da656ebd615f0cd1620aa0ddbb1`. [Diviner physical comparison](https://github.com/techrote/cyd-diviner/blob/771064d419c4391f8252a31107606f4a801e8186/evidence/S3-COMPARISON.md)

Population branches add quality discipline, not fresh S3 timing. SYN-02A's 256-entry sine lookup misses its 5e-6 maximum-error gate at 7.53193845e-5; 1,024 entries reach 4.74664034e-6, while 4,096 entries reach 3.48249741e-7 with greater storage. SYN-03A's local 64-mode layout comparison preserves output with 1,280 bytes in either layout, but its native AoS/SoA timing is not the physical 32-mode S3 experiment above. [Sine study](https://github.com/techrote/USBaudio-ESP32S3/blob/31fe3e363f74536eadfc3a37e0c258432a4447b0/specimens/synth/SYN-02A-phase-garden/evidence/native-comparison.json), [modal study](https://github.com/techrote/USBaudio-ESP32S3/blob/31fe3e363f74536eadfc3a37e0c258432a4447b0/specimens/synth/SYN-03A-modal-glass/evidence/native-comparison.json)

FX-06 shows why an expensive approximation can be desirable: cubic interpolation reduces the stated fractional-delay errors but costs more host time than linear interpolation. Its bounded history and table also keep memory explicit. FX-08 separates static-exact control reuse from a measured slow-modulation approximation. These ideas motivate separating Exact, Fast and Rich visual modes, with explicit animation/error checks instead of hiding approximations under an equality label. [Effects computational results](https://github.com/techrote/USBaudio-ESP32S3/blob/4ea56d24711af23c35d9e064c6f7fa0971b1a235/research/usb-fx-population-001/COMPUTATIONAL-RESULTS.md)

## Implemented transfer and architectural category

| Technique | Category | Delivered role and limit |
| --- | --- | --- |
| Q12 coordinate decomposition with unsigned fractional extraction | PORTABLE | Exact original signed cell/fraction convention without depending on negative right shift |
| Shared lattice corners across adjacent coordinates | PORTABLE | Bounded cache avoids repeated integer hashes |
| Row-invariant y cell and fade | PORTABLE | Specialized cache removes redundant per-sample work |
| Incremental field reconstruction and integer color tables | PORTABLE | Integrated by the oil visual lane; exact mode preserves original truncation |
| Two 16-bit continuous fields at selected spatial resolution | PORTABLE | Fast trades spatial fidelity for state and computation; Rich spends work on appearance |
| Disjoint field-row jobs and immutable raster phase | PORTABLE scheduling design | Integrated classic FreeRTOS execution still needs target measurement |
| Xtensa GCC code generation and linked memory placement | CLASSIC-ESP32 evaluation | Build/disassembly evidence only; no new ISA-specific helper is asserted |
| ESP-DSP `_aes3` functions | S3-SPECIFIC donor reference | Not called, required, or credited as CYD acceleration |

The existing oil source already used integer noise and a cosine table. Replacing every operation with Q15 or introducing another sine table would miss the current bottleneck. At the original four-pixel grid there are 81 × 61 samples per field, two fields and five noise evaluations per field sample: **49,410 noise evaluations and 197,640 uncached lattice hashes per frame**, by source arithmetic. Adjacent low-frequency warp coordinates share cells. The three higher-frequency FBM calls are less coherent and gain less from a general cache.

The numerical API is in [visual_noise.h](src/visual_noise.h) and [visual_noise.cpp](src/visual_noise.cpp):

- `valueNoiseReferenceQ12` provides a straightforward reference path.
- `valueNoiseQ12` uses bounded 32-bit intermediates and explicit signed coordinate decomposition.
- `NoiseCellCache` retains four lattice corners, handles cardinal movement by reusing two corners, and refills after discontinuities.
- `NoiseRowCache` prepares the y cell/fade once per row and retains horizontal corners.

The integrated field path uses the specialized row cache for the two low-frequency warp noises in each field. Four caches serve the two fields, **80 bytes of worker-local cache objects** on the represented layout. The remaining three FBM noises per field use the direct helper. There is no global mutable noise cache, allocation in a sample, lock, or dependency on the other core's cache contents.

## Exactness, bounded arithmetic and rejected shortcuts

Original interpolation semantics matter. The fade uses the original quantized fractional input, and interpolation retains C++ signed division toward zero. Replacing negative signed division with an arithmetic right shift would change output. Rearranging nested interpolations or blending only after color quantization can also change RGB565 values even when a continuous mathematical expression appears equivalent.

The floor decomposition covers the full `int32_t` input domain, including INT32_MIN. It derives the negative integer cell from the complemented unsigned representation, avoiding negation overflow. Fraction extraction uses the low 12 unsigned bits before reducing to the original fractional precision. The returned lattice value fits 16 bits, and interpolation differences/products fit the stated 32-bit bounds. This is a contract for this bounded field, not a general replacement for arbitrary fixed-point multiplication.

The benchmark retains five implementations: literal legacy, direct 32-bit, all-stream cell cache, warp-only cell cache and row-specialized cache. Early native experiments found that the all-stream cache could be slower on fine eddies despite doing fewer hashes. The higher-frequency coordinates incurred cache checks and refills without sufficient reuse. This negative result determined the narrower production integration. Its raw exploratory files were lost with the executor replacement; no numeric speedup from those lost files is promoted as final evidence. The executable retains the rejected alternative so the comparison can be rerun on a recorded host and target.

Additional decisions:

- **Blanket Q15 conversion rejected.** Both donor bodies contain counterexamples; the present field is already integer.
- **Generic SoA conversion not promoted.** Oil field arrays already have the relevant contiguous access. Modal donor timings do not justify an unrelated visual-state rewrite.
- **Approximate trig not needed for the exact noise path.** Existing color-table work is preserved and measured separately.
- **Hash-count reduction is not a timing result.** Cache branch cost, integer arithmetic, locality and code footprint still matter.
- **No speculative IRAM relocation or display overclock.** Placement and frequency changes need their own target receipts.
- **No generic packed-color wrapper.** The physical output remains native RGB565; packing that leaves 153,600 transmitted bytes unchanged cannot by itself shorten the full-screen wire payload.

## Compact benchmark and verification corpus

[visual_noise_check.cpp](tools/visual_noise_check.cpp) uses an independent literal version of the PR #12 scalar formula, rather than validating an optimized function against itself. The corpus covers a million deterministic random coordinate pairs, signed extrema and lattice boundaries, cache reset/jumps, walks in both directions, full two-field graphs for all three presets at steps four and eight, and multiple ticks through UINT32_MAX. Its current expected successful summary is **906 aggregate checks, zero failures**. Individual checks may cover whole vectors or sweeps; 906 is not the sample count.

The timed workload is both complete fields at tick 137, with allocation and hashing outside the timing window. Five warmups precede 41 repetitions; all five backends run in every repetition, with rotating order. Raw timing arrays preserve repetition identity, so paired ratios can be computed without independently sorting away the pairing. Output hashes and per-mode cache bytes accompany the timings. Hash-work counts are separate source-work evidence.

From this experiment directory:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Isrc \
  src/visual_noise.cpp tools/visual_noise_check.cpp -o visual-noise-check
./visual-noise-check > visual-noise-O2.jsonl

g++ -std=c++17 -O3 -Wall -Wextra -Werror -Isrc \
  src/visual_noise.cpp tools/visual_noise_check.cpp -o visual-noise-check-O3
./visual-noise-check-O3 > visual-noise-O3.jsonl
```

Retain compiler version, host architecture, command flags, source hashes and full raw logs with each execution. The executable emits HOST_NATIVE and target_timing NOT-RUN. It does not emit classic cycles or whole-frame FPS. Run sanitizer correctness separately from performance; instrumentation changes the workload. Earlier local sanitizer execution required disabling leak detection because LeakSanitizer could not finalize under ptrace. That environmental workaround is not a leak-check pass and must not replace a hosted sanitizer gate.

This source's integration tests, scalar oracle, matched benchmarks and reference hashes are reproducible after the executor loss. Final qualification must cite the delivery's actual retained hosted run and artifacts. Do not reconstruct missing observations from remembered medians or attach earlier local success to a changed source revision.

## Memory result and legacy-report compatibility

| Representation | Field-array bytes | Meaning |
| --- | ---: | --- |
| Reference / Exact / Rich, step four | 81 × 61 × 2 × 2 = 19,764 | Two 16-bit continuous fields |
| Fast, step eight | 41 × 31 × 2 × 2 = 5,084 | Two lower-resolution fields, intentional approximation |
| Full RGB565 frame, for comparison | 320 × 240 × 2 = 153,600 | Wire payload / framebuffer arithmetic, not an allocated oil surface |
| Four specialized row cache objects | 4 × 20 = 80 | Per active worker, separate from its reserved stack |

Fast reduces active field arrays by **14,680 bytes, about 74.3%**. These are exact array-size derivations, not measured free-heap gains. Model-size changes allocate replacement storage before releasing the old model; transient capacity, allocator metadata, worker stacks, shared tables, application state and DMA buffers are additional. [Oil API and ownership contract](src/oil_flow.h)

`oilFlowStateBytes()` includes pointer-bearing object sizes and a const cosine LUT. A 64-bit native build and 32-bit classic target can legitimately report different totals. Native output equality cannot prove memory-layout equality. The legacy [flow_report.py](tools/flow_report.py) therefore keeps old `allocation=none` captures on their strict static-size comparison, while `model-transition-only,layout=dynamic_fields_v1` records carry explicit native pointer/size_t and grid metadata. New native and target totals are reported separately. Every target FLOWCHECK must still agree with its target FLOW_HEAP timing record; dynamic state must still have capacity for the reference fields.

The native legacy checker now prints the allocation policy it actually uses. [Reporting regression tests](tools/test_flow_validation.py) cover historical static acceptance, malformed or duplicate dynamic metadata, native/target architecture-size differences, target inconsistency and insufficient field capacity. No historical capture, firmware identity or success classification is rewritten.

The oil rendering owner must check that the requested tick/preset/variant is prepared after a model transition. A failed allocation preserves the previous valid model; it must not permit stale pixels to be timed or hashed as the newly requested frame. Pipeline guards and allocation-failure validation belong to the integration lane.

## How to judge the new source physically

The numerical helper is only part of a frame. Owner qualification should compare Reference, Exact, Fast and Rich at the same explicit ticks and preset, retain output checks for Reference/Exact, and report field generation, composition/reconstruction, conversion where separate, DMA preparation/transfer waits and whole-frame completion intervals. Heap/largest-block values need the same mode identity.

Reference/Exact is an equality comparison. Fast deliberately changes spatial sampling, so evaluate movement coherence and visible field loss as well as per-channel or field error. Rich deliberately changes appearance; its purpose is additional visual structure within a useful cadence. A native benchmark of field generation alone cannot rank those complete scenes on the CYD.

For a fully changing scene, making generation free leaves the display submission/drain cost. Making transfer free leaves field generation and raster/composition cost. The physical evaluator must measure those phases to distinguish the two bounds. Historical approximately 30 ms full-screen transfer behavior belongs to its original firmware/configuration, and does not qualify a newly linked image.

## S3 boundary and reusable findings

The independent CYD remains the complete instrument. A future optional S3 could send parameters or asynchronously assist with coarse fields. The step-four pair is 19,764 bytes versus 153,600 bytes for a full RGB565 frame, before protocol overhead; this is a data-volume observation, not proof that offload is useful. Versioned state, output identity and a local fallback would be necessary, with measured input transfer, queue, remote computation, return transfer and local consumption costs. No distributed system is implemented here.

The reusable DSP lesson is selective reuse: a representation must fit the arithmetic, access coherence and error contract. A small cache can help coherent streams and hurt discontinuous ones; reduced storage can improve capability without increasing throughput; a table can be faster while failing a quality gate. Those findings remain useful to the donor programme without creating a cross-repository build dependency or changing its audio specimens.
