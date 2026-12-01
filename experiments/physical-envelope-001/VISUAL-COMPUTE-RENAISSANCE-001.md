# Visual Compute Renaissance 001

**Disposition: Draft/HOLD. Standalone classic ESP32. Changed-source physical qualification: NOT-RUN.**

This candidate makes three existing oil workloads faster in matched native computation, adds three Rich visual treatments, integrates split-core preparation/raster on the real CYD path, and delivers an owner image with immediate moving visuals. Hardware benefit remains a measurement question; the firmware and evaluator make that question directly testable.

## Source and evidence boundary

The integration branch starts at PR #12 head **20dc3aafe921455482ca889df9d8e634eac41312**. Main was **aaac69c62c14d5f8bf601f9b2dea09ff304b11ad** at intake. It did not contain the later physical oil laboratory, so the draft is stacked on lab/oilslick-physical-001.

| Intake | Inspected identity / implication |
| --- | --- |
| Foundation PR #9 | dcedf8de0a88697f63e917a6f1498d986bf7b489; separate foundation application, 18 scenes / 54 presets |
| PHYSICAL-ENVELOPE PR #10 | 6f365d3208ccd9554582d96dd05c1834fe2a1b2d; recorded installed source 6fcfcf1470aae4e7e2391f145627c8aab01de56e |
| OILSLICK PR #11 | 3079136664aaa84b2d5f665c975796fd4e1c0bc6; semantic oil/operator work |
| Physical oil PR #12 | head 20dc3aafe921455482ca889df9d8e634eac41312; recorded installed source 1849515e88b6590e0f4641f05ca924766c6d9864 |
| Programme issues | #2 kernels, #5 morphogenesis, #6 compositor, #7 instrument, #8 hybrid |
| S3 accepted DSP-03 | 768c0af7e81d6bbd490b41e8b4c214626e1087ec |
| S3 physical DSP PR #28 | 12741dfa614b7adc75fc99dfcdf9fa002698ad8e |
| S3 synth/fx population PR #26/#27 | 31fe3e363f74536eadfc3a37e0c258432a4447b0 / 4ea56d24711af23c35d9e064c6f7fa0971b1a235 |
| Read-only cyd-diviner | 771064d419c4391f8252a31107606f4a801e8186 |

PR #12's physically installed application SHA-256 was **723dccc6b36bceb983beef74970de66074096606486424253baf98d67b25acf2**, with source digest **d85669b61e50b9dd3f54a804fa9ff5f4e2d05078291530418f44326d48b5d5e2**. Its three oil presets achieved approximately **9.615 completed FPS**, with mean completion near **104.004 ms**. Preparation consumed about **26.7–26.8 ms**, reconstruction/colour about **50.5 ms**, and recorded submission/wait about **25.5 ms**. These are historical scopes, not additive optical scanout measurements. See [the preserved qualification](OIL-FLOW-QUALIFICATION.md).

Earlier physical results include original scenes around 31.25 FPS; four-layer composition 13.063 → 23.985 FPS; four modifier planes 24.390 → 30.303 FPS; eight modifier planes 15.625 → 28.572 FPS, with longer stress near 27.8. Their source identities remain in inherited evidence. These results motivated safe dual-core overlap and compact fields; they do not qualify new code.

## What was implemented

The new owner environments are cyd-renaissance-o2 and cyd-renaissance-o3. They run directly on ESP32-2432S028R with ILI9341, 320×240 RGB565 and no assumed PSRAM.

| Area | Implementation | Architecture category |
| --- | --- | --- |
| Repeated field evaluation | Q12 row invariants and corner reuse only where spatial reuse pays | PORTABLE |
| Exact reconstruction | Per-cell integer numerator recurrence; preserved truncation and overflow bounds | PORTABLE |
| Colour conversion | Two exact 256-entry quantisation LUTs; 512 shared bytes | PORTABLE |
| Fast field | 8 px lattice, bilinear reconstruction, explicit spatial approximation | PORTABLE |
| Rich oil | Extra contour family, correlated chroma and bounded derivative relief from existing fields | PORTABLE |
| Allocation | Actual model-sized fields; transactional resize with old-model preservation | PORTABLE |
| Scheduling | Disjoint preparation rows, then immutable raster strips; persistent worker | PORTABLE algorithm, CLASSIC-ESP32 FreeRTOS/core-affinity adapter |
| Presentation | Two bounded DMA tiles, main-thread driver ownership, typed wire/native submission | CLASSIC-ESP32/CYD integration |
| Owner interface | Immediate animation, tap model selection, hold preset selection, serial fallback | CYD board adapter |
| S3 acceleration | Numerical donor/reference only; no S3 assembly or mandatory server | S3-SPECIFIC, deliberately not promoted |

The inherited compositor's wire-order variant also received a typed LovyanGFX submission correction. Native production-command modeling reproduced the old byte-order error and then verified 252 full comparator images. See [pipeline evidence and contracts](research/VCR-PIPELINE.md). Changed-source GRAM confirmation remains required.

## Numerical result and visual judgement

The retained paired host run uses GCC 14.2.0, application O2, AMD EPYC 9V74, x86-64 Linux. It rotates five implementations across 41 matched ticks per preset, with two untimed warm frames after switches. Source is pinned in [the binding receipt](evidence/visual-compute-renaissance-001/oil-source-binding.json). All 615 raw observations are retained.

| Workload | Exact paired median gain | Fast paired median gain | Rich paired median gain |
| --- | ---: | ---: | ---: |
| Marbled film | 1.626× | 2.751× | 1.240× |
| Broad slick | 1.607× | 2.659× | 1.282× |
| Fine eddies | 1.569× | 2.576× | 1.196× |

The comparison is against independently frozen predecessor code, on the same host and matched ticks. **These ratios are not ESP32 speedups and must not be multiplied by historical physical FPS.** Shared-host outliers exist; Rich is not faster on every sampled frame.

Exact is the faithful candidate: complete pixels match the frozen implementation. Fast clearly loses some small contours, especially fine eddies. Rich visibly changes the image: denser bright contour networks, stronger correlated colour and evolving relief, without another scalar grid. This spends recovered compute on image complexity.

[Native comparison](evidence/visual-compute-renaissance-001/oil-native-comparison.png) and [temporal snapshots](evidence/visual-compute-renaissance-001/oil-rich-motion-grid.png) were inspected. Forty-eight native frames per preset/model support spatial and temporal-delta error analysis. Fast RGB RMSE is 13.236 / 8.616 / 14.838 on expanded 8-bit channels; 63.7% / 51.5% / 70.6% of pixels differ. That is a material approximation. Rich's larger colour range describes the treatment, not an aesthetic score.

[The detailed oil report](OIL-COMPUTE-RENAISSANCE-001.md) contains timings, error units, implementation contracts and reproduction commands. Hosted CI regenerates the paired O2/O3 study and lossless animated triptychs against each final candidate commit.

## What did not transfer or was not promoted

- **S3 AES3 dot-product acceleration:** platform-specific; never included in classic firmware or described as a CYD gain.
- **Q15 everywhere:** donor physical oscillator Q15 was slower than float (103 versus 56 microseconds in that recorded case), while dot-product variants behaved differently. Precision representation must follow the workload.
- **Universal cell caching:** reducing hash calls did not guarantee speed. The retained native all-stream cache loses on fine detail; the chosen implementation caches only the low-frequency row/warp work.
- **Direct 32-bit replacement alone:** correctness held, but native timing did not independently justify promotion. It is retained where needed as the exact backend for profitable reuse.
- **Universal SoA benefit:** donor modal AoS/SoA figures were close (1,482 versus 1,473 microseconds). No unmeasured particle rewrite was added.
- **PSRAM as free capacity:** the donor's large dot comparison showed substantial external-memory cost. The classic image assumes none.
- **Fast as a silent exact replacement:** rejected visually because contours merge/disappear.
- **Dirty rectangles for full moving oil:** not promoted; almost the entire image changes, so wire payload remains 153,600 bytes.
- **Temporal subsampling/reuse:** not adopted for faithful oil. Each requested new tick uses the original time mapping.
- **Full-frame double buffering or a mandatory S3 service:** unnecessary memory/coupling for this candidate.

These are scoped decisions, not universal claims that a technique can never help. [Numerical synthesis](NUMERICAL-SYNTHESIS.md) cites the immutable donor evidence and records native kernel comparisons. Algorithms were re-expressed locally; no artificial source dependency or unlicensed donor code copy was introduced.

## Memory result

Fast owns **5,084 bytes** of fields instead of **19,764**, releasing **14,680 bytes, or 74.3%**, after a successful transition. Both old and replacement fields temporarily coexist during a size change: **24,848 field bytes**, plus allocation metadata. No allocation occurs during ordinary frames or same-sized model changes.

The display pipeline reserves **20,480 bytes**, using two 320×16 RGB565 tiles. A full RGB565 framebuffer would require **153,600 bytes** before simulation state. Two full framebuffers would require **307,200 bytes**. The compact field-plus-tile representation therefore leaves much more internal-memory room for visual state.

The worker stack is 3,072 bytes; each preparation worker's four row caches consume 80 stack bytes. Shared quantisation tables cost 512 bytes. Native pointer widths differ from Xtensa, so state accessors are recorded separately from target linker DRAM and runtime heap. Firmware build manifests contain the actual static DRAM, ELF sections and exact image sizes.

## Physical bottleneck experiment

At 40 MHz the calculated RGB565 payload floor is 30.72 ms, or 32.552 full payloads/s before driver/command gaps. This explains why the old 30–31 FPS scenes had little display headroom, while old oil at 9.615 FPS had substantial compute work to remove.

The evaluator records generation, raster/colour, native conversion/submission, DMA wait, observed borrow overlap, useful main/worker work, join time and whole completion. Scopes can overlap. It also records heap integrity, allocation payload, stack high-water and control hashes.

A prefilled LCD sweep measures presentation without scene generation. Matched VCRCOMPUTE runs remove display work. VCRFRAMES measures the complete software path. Together these reveal whether further computation should buy cadence or more image complexity. Optical scanout remains unmeasured.

The double-core strategy is implemented and its ownership/output contracts are exercised, but its physical crossover is not yet established. ROWS4/8/16 and MODE2/3 remain selectable. A small strip can improve overlap while increasing dispatch/join overhead; only the owner measurements select the winner.

## Owner delivery and gates

[OWNER-EVALUATOR.md](OWNER-EVALUATOR.md) is the direct installation/audition/capture path. A successful CI package includes the two owner images, exact source archive, all six target build manifests, native oracles, command-model transcript, comparison sheet, three animated triptychs and complete RGB565 tick-17 controls for GRAM comparison.

The CI matrix runs native O2/O3 and ASan/UBSan with leak detection, the real production command loop under modeled APIs, original lab/oil/owner target profiles, strict positive/negative capture tests, paired timing and preview roundtrips. Package creation checks that every input belongs to the same source commit.

The core oracle covers 1,505 gates including 78 full-frame frozen-predecessor comparisons; numerical noise covers 906 gates; the tile scheduler covers 180 cases. The production command model runs 107 commands, 40 VCR cohorts, 5,760 sampled host frames, 72 oil frames, 252 compositor frames and four injected failures. These are software/native checks, not hardware results.

No owner board was flashed. No merge was performed. USBaudio-ESP32S3, cyd-diviner and cyd-SYNTH-VIBEWARE remain unchanged.

## Future optional S3 boundary

A later S3 helper could send compact parameters, simulation fields or generated tiles asynchronously. A 2-field 81×61 uint16 payload is 19,764 bytes versus 153,600 bytes for an RGB565 screen; at 30 updates/s these are about 593 kB/s and 4.608 MB/s respectively before framing. Whether offload helps depends on link and decode cost, not S3 benchmark scores alone.

The useful boundary is state or field assistance with sequence/tick identity and a local fallback. Full RGB streaming must contend with the same LCD link. This mission adds no distributed framework: local playback, control, simulation and presentation remain complete on the classic CYD.
