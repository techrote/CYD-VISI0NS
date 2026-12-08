# Voxel rendering and optimisation reference

[Machine-readable retrieval index](index.json) provides topic tags, questions,
guide paths and the exact measured source/image checkpoint for other agents.

This is the reusable guide to the CYD voxel investigation. It joins the
rendering recipes, actual classic ESP32 gains, failed hypotheses, resource
contracts, source provenance and pending experiments. Read the named evidence
before moving a result to another image, scene, camera or workload.

| Need | Reference |
|---|---|
| Reimplement the worlds, camera, materials and composition | [Rendering recipes](RENDERING.md) |
| Choose exact arithmetic and per-pixel kernels | [Kernel recipes and domains](KERNELS.md) |
| Reuse exact Radiance ray/depth caches and mapped interpolation | [Radiance exact recipe and physical limits](RADIANCE-EXACT-001.md) |
| Budget SPI, strips, DMA, workers and byte order | [Pipeline recipes](PIPELINE.md) |
| Review PR28 / PR30–36 physical baseline and exact batch projection | [Eight-pack baseline and recipe](PR-PACKS-001.md) |
| Inspect measured samples and current comparisons | [Kernel baseline](../../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/PHYSICAL-RESULTS-001.md), [DMA ABBA report](../../experiments/voxel-worlds-003/evidence/dma-prepare-physical-001/PERFORMANCE-RESULTS-001.md), [batching report](../../experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001/PHYSICAL-RESULTS-001.md) |
| Reproduce capture and strict analysis | [Kernel rig](../../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/README.md), [DMA rig](../../experiments/voxel-worlds-003/evidence/dma-prepare-physical-001/README.md), [fixed/ordinary batching rig](../../experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001/README.md) |
| Resume installation and hardware work | [Current board record](../CURRENT-STATE.md), [durable loader handover](../../experiments/voxel-worlds-003/serial-ota-prototype/LUNA-HANDOVER.md) |
| Inspect uninstalled overlap and grain candidates | [Producer/front ownership and admission](PIPELINE.md#experimental-producerfront-split-overlap-requires-another-ownership-proof), [periodic grain selectors](KERNELS.md#periodic-grain-selectors-short-local-luts-and-boolean-masks) |
| Select the next experiment | [Current handover](../../experiments/voxel-worlds-003/serial-ota-prototype/LUNA-HANDOVER.md), [finite overlap boundaries](../../experiments/voxel-worlds-003/prototype-async-display-001/DESIGN.md) |
| Browse source and native visuals | [Prototype index](../../experiments/voxel-worlds-003/prototype-stormglass-v2x/INDEX.md), [exact oracle gallery](../../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/host-oracles-001/README.md) |

## What has actually improved

The first measured comparison image is clean source `9d3ce64…`, tree `5411fd31…f32c45`,
app `86e07ef4…6dc72`, 777,472 bytes. It runs at 240 MHz CPU / 40 MHz LCD without
PSRAM. The resident installation captured first-frame self-test PASS and VALID
selection. Two matrices cover **60 cohorts / 5,760 timed frames**. Every
interval passes the 12 FPS floor; no sample reaches 28 FPS. Every final
software frame/state hash matches the exact native oracle.

| Approach | Result and scope | Adoption status |
|---|---|---|
| Lantern conservative depth bound plus visibility/reciprocal traversal | Same-image update 15.557→11.262 ms on one core, 8.069→5.802 ms with worker; complete-frame medians 52.014→48.000 and 44.998→42.829 ms | Measured; retain bounded traversal |
| Lantern visibility-only path | One-core update 15.838 ms versus direct 15.557 ms; no benefit with worker in complete-frame timing | Negative evidence; do not select from operation counts alone |
| Breakwater interleaved update worker | Update 18.737→9.088 ms; complete frame 55.115→45.786 ms | Measured; historical Breakwater audition used interleaved |
| Breakwater grouped-four | Update 9.099 ms / frame 45.791 ms with worker | Effectively tied; no demonstrated extra gain |
| Free-peer byte-order preparation before prior DMA wait | Same-image 24-cohort / 2,304-frame ABBA: complete interval P50 improves 2.053–3.058 ms (3.60–7.27%); P95/max improve in all six groups; final native output unchanged | Measured on `a367498a…08bde`; keep live off/on control |
| Amber sky/shade/specialized arithmetic + worker | Exact host/object proof and 48 physical ABBA cohorts/4,608 presents | Cache-only loses; math fixed intervals5.37–5.38% lower; combined math/worker20.14–21.26% lower, ordinary18.37→23.08 FPS |
| Batched voxel updates | 72 physical ABBA cohorts / 6,912 presents; N=4 complete medians31.56/53.00/38.65% lower; ordinary average FPS18.74→25.00 /8.55→18.22 /14.25→23.40 | Measured on `ee50fd49…5845d`; live default-off control, all supplied contexts retained; N=1 no meaningful gain |

The newer DMA comparison image is clean source `49c83777…`, tree
`ada9e830…028b86`, application `a367498a…08bde`, 778,800 bytes and 42,820 bytes
of linked static RAM. Its resident installation captured first-frame self-test
PASS and selected/running VALID at `0x190000`. It includes default-off
`prepare 0/1`; this image's [same-image ABBA campaign](../../experiments/voxel-worlds-003/evidence/dma-prepare-physical-001/README.md)
passed 24 cohorts / 2,304 timed frames with separate image-bound native references and preserves the earlier baseline.
The [results record](../../experiments/voxel-worlds-003/evidence/dma-prepare-physical-001/PERFORMANCE-RESULTS-001.md)
records all six comparisons, tails, phase costs, memory/stack observations, source provenance and remaining qualification.

The preceding batching image is clean source `6802b113…`, full tree
`141fe681bd9f6e523c5728072998ceb5fb9de5349d63db30d355851fdf41145b`, app
`ee50fd49109900ae4a37311a1b57811aaf4f702e4519f55538edd73f2ed5845d`,
791,568 B, static RAM 42,876 B. Its historical installation was selected/running VALID at `0x10000`,
first-frame self-test PASS. Its [complete report](../../experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001/PHYSICAL-RESULTS-001.md)
separates equal supplied contexts from ordinary scheduling. Every final pair
matches native. All 3,456 batch-on intervals pass 12 FPS; no sample reaches28 FPS.
Ordinary batched cases have zero measured simulation drops/clamp, with
different actual camera endpoints from the slower controls. Keep optical
cadence, owner motion acceptance and long endurance as separate gates.

The latest full Amber timing image is clean D37 (historical installation), tree 501, app 1abe1bbb (full hashes in the
[complete report](../../experiments/voxel-worlds-003/evidence/amber003-physical-001/PHYSICAL-RESULTS-001.md)),
803,856 B BIN and 42,876 B static RAM, selected/running 0x190000 VALID after
retained first-frame PASS. Fixed24 plus ordinary24 cohorts retain4,608
measured intervals and 48 native-verified final software pairs. Ordinary cap-0 averages are 18.371 reference,
18.217 cache,19.366 math and 23.080 worker; all ordinary drops/clamps are zero.
All initial intervals pass 12 FPS; none 24/28. The [completed follow-up](../../experiments/voxel-worlds-003/evidence/amber003-followup-001/README.md) adds 48 cohorts / 4,608 intervals across all three presets at N1/N4: isolated cache→math improves complete P50 5.38–5.58%, and same-alias compute 0→1 improves 15.46–16.69%. Every repeat pair improves P50/P95/P99/maximum, with all 48 final native pairs exact. These figures use different controlled baselines; do not multiply them into the earlier combined percentages. Async allocation/overlap remains an independent pending gate.

The [current3c admission image](../../experiments/voxel-worlds-003/evidence/async-admission-results001/report-003/REPORT.md) subsequently passes 14 allocation/job/cleanup cycles, using a separate76,800 B native back image and dedicated producer. All14 restore the saved public controls at frame 0. Active free heap/largest block 39,648/14,324 B recover to 126,996/86,004 B after each cycle. Its lifetime minimum is an aggregate regional low-water mark, not simultaneous peak usage. It does not display the prepared cache or measure an FPS gain. The finite display core has independent host/compiler review, with target wrapper/displayed overlap as the next gate.

## Budgets that shape the design

| Allocation / transfer | Bytes or time | Interpretation |
|---|---:|---|
| Native RGB565 output | 153,600 B/frame | Packed/indexed state does not reduce full-screen SPI payload |
| Ideal 40 MHz payload | 30.720 ms/frame | Excludes commands, conversions, waits and scheduling |
| DMA image `a367498a` measured presentation phase | Off: about34–35 ms; on/stream:32.070–32.375 ms | Historical image/settings; overlapping raster/composition/DMA, not optical scanout |
| Height map | 16,384 B | 128×128 unsigned byte heights |
| Packed material map | 8,192 B | Two four-bit material indices per byte |
| Native indexed cached image | 76,800 B | 320×240; no output scaling |
| Baseline scene arena | 101,376 B | Maps plus cached image; excludes object, stack, driver and framework |
| Two 16-row RGB565 strips | 20,480 B | DMA-capable buffers, released only after transfer completion |
| Baseline / DMA / batching linked static RAM | 42,244 / 42,820 / 42,876 B | Complete-image link totals; separate from arena, buffers and RTOS/library overhead |
| Batching minimum timed free heap / largest block | 127,496 / 86,004 B | Observations during fixed+ordinary matrices, not future allocation guarantees |
| Optional Amber quotient LUT | +8,736 B | Exact extra SRAM candidate, arena 110,112 B; not installed |

Classic ESP32 LX6 has no S3 SIMD. These implementations use portable integer
arithmetic, bounded lookups, native floating operations where already present,
and disjoint worker ownership. Compiler flags, range contracts and alignment
belong to the implementation; an instruction-count idea still needs a target
test. O3 application/O2 dependency flags avoid the recorded LovyanGFX compiler
ICE; a successful compile is not runtime or memory qualification.

## Negative findings to carry forward

- Saltglass max-depth 48/56/72 reduced projection ceilings but left complete-frame
  medians at 37.010/37.001/37.000 ms. Keep full depth 72 as default. See
  [depth/camera trial](../../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-framing-ab-001/README.md).
- Steeper horizon and higher eye are visual controls, not universal speed
  controls. High eye increased one Amber Rift case from about 49 to 55 ms;
  routes differ. Horizon changes are lightweight but depth is not globally live.
- Exact split32 ocean projection preserved output but did not prove a physical
  speed gain over 64-bit projection. See [physical A/B](../../experiments/voxel-worlds-003/research/ocean-ray-physical-ab-001.md)
  and [raw summary](../../experiments/voxel-worlds-003/evidence/ocean-ab-001/summary.json).
- The first DMA probe linked only unused constructors; GC removed its render
  methods. The corrected probe retains six named methods. Compile, linked
  retention and hardware execution are three different evidence levels.
- An early telemetry-capacity calculation omitted 65 bytes of OTA identity.
  The corrected live-control bound is 1,421 bytes/status and 2,819 bytes/finish
  batch, within 1,535/3,001 byte limits. The later batch 002 full-identity bound
  is 1,469 bytes/status and 3,289 bytes/trace finish within1,535/3,401. Preserve
  each image's own receipt and the superseded calculation.

## Reuse and qualification recipe

1. Choose one measured bottleneck and an exact reference. Freeze seed, map,
   route, palette, camera, controls, update count, strip size and transport.
   Keep deliberate visual approximations as named optional variants.
2. Preserve cheap state representations: static maps, packed materials and a
   native indexed image. Bake invariant geometry once; hoist row/span/frame
   work only after checking which inputs can change.
3. Prove domains and ownership. A reciprocal/helper must cover every reachable
   numerator/depth. A worker must write disjoint output, finish before its
   stack-backed job expires, and never mutate a DMA-borrowed buffer.
4. Check complete native frame/state output against a simple oracle across
   presets, route positions, seeds, palettes, parameter and horizon endpoints,
   partial spans and short-arena rejection. Read the test scope before citing it.
5. Build the complete resident-OTA application with pinned dependencies and a
   source-tree fingerprint covering every compiled input. Package after the
   final source/commit state is frozen. Require MAC match, first-frame self-test
   PASS, matching full tree and final selected/running VALID state.
6. Run repeated physical cohorts and preserve raw UART. Assert actual mode in
   status and bench_begin; retain all ordered samples, full pixel counts,
   zero external commands/loss, matching final hashes and complete matrix.
   Report update/raster/present and interval P50/P95/P99/max separately.
7. Exercise normal playback too. Fixed one-step benchmarks do not measure
   catch-up amplification, optical motion, touch, long transitions or endurance.

Median FPS is reciprocal median interval. Average FPS is frames divided by
total interval time; peak FPS is the shortest sample. Report which is used.
The 12 FPS floor is an interval test on every sampled frame, not a guarantee
outside the tested route/window. Observed worker gains do not imply every
scene uses the worker; serial Breakwater is an explicit control example.

## Source, evidence and known corrections

The [physical report](../../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/PHYSICAL-RESULTS-001.md)
links raw data, analyzers, source/image identity, exact package, self-test,
native oracles and the selected runtime. The raw analyzer rejects changed
saved samples, incomplete plans and timed-window traffic; the native auditor
independently compares completed final states. A matching software hash is not
an LCD GRAM readback or an optical photograph.

The newer [DMA report](../../experiments/voxel-worlds-003/evidence/dma-prepare-physical-001/PERFORMANCE-RESULTS-001.md)
records a different exact image and 24 same-image off/on cohorts. It retains
raw temporal ABBA order, per-mode tails/phases, unchanged final software output,
the installation/self-test/VALID receipt and memory observations. Keep the two
reports' image identities and sample counts separate.

Exact source snapshots and [lineage](../../src/population/stormglass_lmn/lineage.json)
live under `src/` so the firmware fingerprint includes them. Original
prototypes remain separate. Archive attributes preserve Windows log/manifest
bytes; Git newline normalization had changed four of 42 listed v2l inputs
before that correction. Original experiment hashes apply to their named
source checkpoint, not arbitrary later shared headers.

Current source corrects one historical documentation value: Lantern's depth
ceiling 144 and step 3 use 145 uint16 reciprocal entries, **290 B**, not the 386 B
stated in its original isolated README. The [kernel guide](KERNELS.md) records
the actual caller domains; preserve historical receipts rather than relabeling
them as new measurements.

For earlier plasma, packed colour/alpha, Boolean mask/bitplane, Moirémapping,
material and shader approaches, use the [shader reference index](../../experiments/physical-envelope-001/research/shader-reference/INDEX.md),
[kernel reference](../KERNELS.md), [performance ledger](../PERFORMANCE.md) and
[FX atlas](../fx-atlas/README.md). Those independent renderer results retain
their own image and transport scopes.

The earlier [RGB565 compositor gallery](../fx-atlas/families/compositors-7.md)
links dual fields, masks, four layers, ARGB1555 and RGB222 compositors to their
retained implementation/oracle. The [modifier-plane gallery](../fx-atlas/families/mask-planes-4.md)
links one/two/four/eight 1bpp planes to their kernels. These can inspire voxel
overlays, with costs that depend on visible area, packing and layer count.
The [SRAM polar-table option](../../experiments/physical-envelope-001/research/RICHER-POLAR-LUT-001.md)
is another exact memory/cache tradeoff; its measured gains belong to the
separate richer renderer, not automatically to voxel lookups.

The [independent completeness audit](../../experiments/voxel-worlds-003/research/documentation-completeness-001/AUDIT.md) and [root resolution](../../experiments/voxel-worlds-003/research/documentation-completeness-001/RESOLUTION-001.md) record the coverage review, corrected handover links and distinctions between current and historical instructions.
