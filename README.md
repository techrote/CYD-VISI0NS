# CYD-VISI0NS

**A graphics laboratory and visual instrument for the classic ESP32 CYD.**

Native procedural fields, optical illusions, packed bitplane composition,
CyberSand-inspired materials, software worlds and high-fidelity demoscene
effects on an inexpensive 320×240 RGB565 display. The primary target is the
dual-core ESP32-2432S028R at 240 MHz with a 40 MHz ILI9341 SPI bus. Standalone
graphics are the focus; no PSRAM, radio, audio or auxiliary processor is required.

## New CYD onboarding — 8 December 2026

The new COM28 specimen, MAC `b4:a6:4a:7a:fd:a8`, is installed and has passed
a resident serial update, retained first-frame self-test and VALID-slot checks.
Its qualified baseline is the unchanged source244194f voxel build; the owner
accepted animated Aurora Fjords. [New-board evidence](experiments/voxel-worlds-003/evidence/fresh-cyd-intake-2026-12-08-001/README.md)
records the private factory backup, explicit approval, layout change and exact
firmware provenance. December5 measurements below remain specific to the old
board. The resumed epic now also supports CYD-WANDER and CYD-WANDERER testing.
For these visually rich worlds, the current owner-approved floor is 10 FPS;
12 FPS or higher remains the optimization target. Qualification reports keep
both deadlines and observed worst intervals, with quality changes optional.

The [new-board baseline](experiments/voxel-worlds-003/evidence/new-board-baseline-20261208-001/analysis-capture-002/report.md)
now records288 measured frames, strict raw-UART replay and three exact native
endpoints. Coral Labyrinth/Manta Drift/Stellar Estuary average18.87/15.87/10.87
software FPS at fixed N1. The first two pass12FPS in every sample; Stellar
Estuary needs optimization. These are image-specific firmware timings, separate
from optical scanout and the accepted Aurora audition. The resident source244
baseline passed an Aurora Fjords return audition. The active comparison has
since completed an [exact-output Radiance ABBA comparison](experiments/voxel-worlds-003/evidence/radiance-exact-physical-20261208-001/analysis/abba-fixed-n1-001/final-report.md):
51 cohorts / 4,896 measured frames, all final image/state checks and independent
raw/input replays pass. Every matrix preset saves about 3–5 ms, with unchanged
detail and clocks; Stellar p50 falls 92.007 to 88.993 ms. The combined image's
2,400 samples all meet the 10 FPS floor (worst interval 89.154 ms), while the
12 FPS target remains unmet in most samples. These are bounded fixed-N1
firmware timings. Exact A6 has been restored to App0 and Aurora is advancing.
The [measured source branch](https://github.com/techrote/CYD-VISI0NS/tree/lab/radiance-exact-hotpath-20261208-001)
preserves the optional kernels for reuse. The independent
[WANDERER motion test](experiments/voxel-worlds-003/research/cyd-wanderer-intake-20261208-001/smoke-capture-001/analysis-physical-run-002/report.md)
records Rift/forest/ocean mean software cadence20.41/24.16/21.72Hz with serial
steering/release/reverse checks. These are short status-bracketed windows,
separate from fixedN1 and optical FPS. The
[WANDER pending-image bridge](experiments/voxel-worlds-003/research/cyd-wander-labbridge-20261208-001/PHYSICAL-RESULTS-001.md)
passes first-frame guards and both serial and explicit RTS return to the
baseline. A later [bounded control test](experiments/voxel-worlds-003/research/cyd-wander-labbridge-20261208-001/functional-smoke-003/physical-run-003/session.json)
also passes software movement/reverse/stop, normal saves and rollback, retaining
both earlier harness failures. See the [current board record](docs/CURRENT-STATE.md)
for live state and continuing optimization work.

![Native software endpoints for the new-board baseline; not LCD photographs](experiments/voxel-worlds-003/evidence/new-board-baseline-20261208-001/analysis-capture-002/native-endpoint-contact-sheet.png)

![Radiance paired fixed-N1 interval medians; lower is faster, firmware timing only](experiments/voxel-worlds-003/evidence/radiance-exact-physical-20261208-001/analysis/abba-fixed-n1-001/paired-intervals.png)

## Previous mission CYD — 5 December 2026

The mission CYD (COM28, MAC b8:bb:11:82:b2:24) runs the exact batch-projection candidate: clean source `244194ff7912dbb7edfe845def887e81677a584f`, firmware-input tree `ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b`, app SHA256 `a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da`. The 986,112 B app is selected/running VALID at `0x10000`, with retained first-frame self-test PASS. It keeps app O3 / dependencies O2, CPU 240 / LCD 40 MHz, native 320×240, no PSRAM and no HUD. Static RAM is 42,876 B; each OTA slot retains 586,752 B headroom. The [integration packet](experiments/voxel-worlds-003/evidence/pr-scenes-batch-integration001/README.md) retains all build/source/install proof.

The [eight-PR review](experiments/voxel-worlds-003/research/pr-scenes-028-036/README.md) adds 24 families / 72 presets behind a dedicated gate, preserving old indices. The historical source 7d [complete baseline report](experiments/voxel-worlds-003/evidence/pr-scenes-028-036-physical001/report-baseline001/report-002/REPORT.md) passes **144 cohorts / 13,824 measured frames / all 144 final native software image/state pairs**. Fixed-N1 preset averages span 10.812–21.740 FPS; ordinary accumulator averages span 3.764–12.469 FPS. The ordinary workload repeatedly projects catch-up images and drops 12,262 simulation steps in measured windows. The new source 244 candidate preserves every supplied context and projects only the final image, with live `batch 0/1` attribution. Native64/64 and target builds pass; its [matched physical comparison](experiments/voxel-worlds-003/evidence/pr-scenes-batch-comparison001/README.md) is a separate result set. The [reboot checkpoint](experiments/voxel-worlds-003/evidence/reboot-checkpoint-2026-12-05-001/README.md) records the pause and next work.

| Historical source 7d pack | Fixed-N1 pooled FPS | Ordinary cap30 pooled FPS |
| --- | ---: | ---: |
| PR28 Atlas | 20.83 | 11.00 |
| PR30 Strata | 20.81 | 11.18 |
| PR31 Volume | 14.42 | 5.62 |
| PR32 Kinetic | 16.37 | 6.98 |
| PR33 Aether | 20.71 | 10.91 |
| PR34 Hydrosphere | 15.28 | 6.23 |
| PR35 Nimbus | 14.94 | 6.12 |
| PR36 Radiance | 11.26 | 3.97 |

Each row pools 864 measured frames across nine presets at the same clocks,
window 16 / compute 1 / parallel 1 / prepare 1, batch 0, parameters (.5,.5), horizon auto.
These are firmware timing observations. The native atlas below preserves each
320×240 reference cell, matched to the CYD's post-window software hash; it is
not a panel photograph or LCD GRAM readback.

![All 72 native PR scene references](experiments/voxel-worlds-003/evidence/pr-scenes-028-036-physical001/report-baseline001/atlas-fixed-n126/all-72-native.png)

### Closed exact-batching comparison and reboot pause

The installed source 244 image passes **32 ABBA cohorts / 3,072 measured frames** across eight baseline-selected representatives. Equal N4 complete-interval P50 falls **47.87–65.30%**. All modes retain the same 504-step native final image/state endpoint. This is a same-image fixed-work comparison; the new all 72 ordinary playback is deferred.

Testing is paused at the owner’s request, with COM28 closed. [Matched results](experiments/voxel-worlds-003/evidence/pr-scenes-batch-comparison001/PHYSICAL-RESULTS-001.md) and the [checkpoint](experiments/voxel-worlds-003/evidence/reboot-checkpoint-2026-12-05-001/README.md) retain the complete restart record.

### Previous allocation study — source3c

The preceding admission-only image was clean source `3c8744f8eab50fea86a4654105c34ef2fd539aea`, full tree `5360b3680b078a676d659f088a297d78ed2b74b7b37c3dd013fed15dca714e52`, app SHA256 `7bd22c2c8891721c1080e01f7f727580acaa457929cee38e1715d72b6601e51e`. Its 847,040 B app was selected/running VALID at `0x10000`, with retained first-frame self-test PASS. It retained 42 selections and an opt-in allocation probe, with linked static RAM 42,956 B.

The [physical admission campaign](experiments/voxel-worlds-003/evidence/async-admission-results001/report-003/REPORT.md) passes **14/14 cycles in gated 1→3→10 stages**:14 jobs,42 contexts and 126 resource-phase records. A separate native back image and producer fit: active free heap/largest block 39,648/14,324 B; every restored/settled observation returns to 126,996/86,004 B. The observed back+engine allocation change is 87,672 B including allocator costs. A first-entry200 B gap remains unexplained and separately recorded. Producer/owner remaining-stack minima are 7,416/3,836 B; no sync/input/telemetry loss occurs.

![Physical allocation and cleanup phase observations](experiments/voxel-worlds-003/evidence/async-admission-results001/report-003/phase-memory.png)

The probe does not display its prepared cache or measure FPS. It restores the saved scene at frame0. At closure of that study the worker audition was resumed with palette1, compute/raster workers, batch1/prepare1, window16, cap30 and HUDoff. Actual displayed overlap remains a separate experiment. The PR scene image above is the current installation; see [current state](docs/CURRENT-STATE.md).

### Latest full renderer timing — D37 image

These renderer gains belong to the preceding source D37/image 1abe1bbb, rather than the newly installed allocation image.

The [completed Amber comparison](experiments/voxel-worlds-003/evidence/amber003-physical-001/PHYSICAL-RESULTS-001.md) retains **48 ABBA cohorts /4,608 measured presents, preset 0 only**, all final native software image/state pairs exact. Cache plus math lowers equal-work complete medians by **5.37–5.38%**; math plus the joined column worker by **20.14–21.26%**, to 43.884/43.237 ms at N1/N4. Ordinary cap-0 average FPS is **18.37 reference →19.37 math →23.08 worker**. Cache-only is slower and remains a documented negative result. All sampled intervals pass 12 FPS; none 24/28. Every ordinary measured cohort has zero dropped/clamped simulation time. Detail, colour, camera, pixels and clocks are unchanged.

A [second same-image attribution study](experiments/voxel-worlds-003/evidence/amber003-followup-001/README.md) adds **48 cohorts / 4,608 timed presents across presets 0/1/2**, at equal N1/N4 supplied contexts. Cache→math with compute off lowers complete medians **5.38–5.58%**; the same worker alias with compute 0→1 lowers them **15.46–16.69%**. All 48 final native pairs match, and both repeats improve P50/P95/P99/maximum in all twelve comparisons. Worker averages are 22.87–23.00 FPS. These isolate arithmetic and worker effects; keep their baselines distinct from the combined reference comparison above.

![Amber ordinary playback complete intervals](experiments/voxel-worlds-003/evidence/amber003-physical-001/trace-report-001/cadence.png)

These are firmware cadence and software-state findings; ordinary modes have different actual steps/endpoints. Owner motion, optical scanout and long endurance remain separate. The recorded D37 audition was worker p0/palette 1, batch 1/prepare 1, cap 30, HUD off. Compiled batching remains off; live controls retain the reference. D37 linked static RAM was 42,876 B; candidate objects add252 B of live heap, with the same101,376 B scene arena and 20,480 B DMA strips. The measured largest block remains86,004 B. Exact binary, raw data, native references, compiler ELF/map archive and reproducible tools are retained with the report.

The preceding [batching campaign](experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001/PHYSICAL-RESULTS-001.md) retains **72 cohorts /6,912 presents** on its own source 6802 image. Keeping every supplied state update and projecting only its last image improves ordinary average FPS18.74→25.00 Lantern,8.55→18.22 Amber and 14.25→23.40 Breakwater. The earlier [DMA preparation comparison](experiments/voxel-worlds-003/evidence/dma-prepare-physical-001/PERFORMANCE-RESULTS-001.md) retains 24 cohorts/2,304 frames and 3.6–7.3% lower complete medians. Keep these image-specific results separate rather than multiplying gains across images.

See the [current board record](docs/CURRENT-STATE.md), [performance ledger](docs/PERFORMANCE.md), [voxel technique guide](docs/voxel-techniques/README.md) and [earlier four-family qualification](experiments/voxel-worlds-001/evidence/native-rendering-renaissance-001/final-physical-campaign-002/PHYSICAL-QUALIFICATION.md).

## See every effect

The baseline [Stormglass l/m/n physical report](experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/PHYSICAL-RESULTS-001.md)
records 3,456 measured frames: all meet the 12 FPS floor; pooled scene median
rates are 23.71 FPS (Lantern Gorge), 17.53 (Amber Shear), and 18.11 (Breakwater
serial traversal). All final software hashes match native oracles. The
same-image kernel/schedule comparison is also complete; this is fixed-step
timing, with panel scanout and full interactive timing still unmeasured.

![Stormglass l/m/n native final-frame references](experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/host-oracles-001/primary-contact-sheet.png)

These native host frames match the completed physical software hashes; they
are not LCD GRAM captures. The [voxel technique guide](docs/voxel-techniques/README.md)
documents the rendering recipes, measured wins and losses, source domains,
memory/transport budgets and next experiments.

The **[complete FX atlas](docs/fx-atlas/README.md)** contains an individual
screenshot for every catalogued test effect, grouped by firmware family, with
source paths and capture provenance. LCD GRAM readbacks and host renders are
labelled separately. Scene IDs belong to their named firmware lineup.

The atlas covers **1,992 effect, preset and parameter-variant entries across
20 families**: 69 retained LCD GRAM captures and 1,923 host frames. This includes
1,536 related artist-pack variants; the count does not mean 1,950 independent
engines or physically qualified effects. Native frames retain their original
pixels, while compact scaled contact sheets provide navigation.

![Six derivative scenes captured from LCD GRAM](experiments/physical-envelope-001/evidence/richer-effects-004/physical-derivatives-600-001/physical-atlas/atlas-6-lcd-gram.png)

These six images are controller-memory readbacks at native 320×240. All match
their tick-17 host RGB565 references exactly. Static readbacks do not establish
motion quality or optical panel refresh rate.

![36 richer demonstrations captured from LCD GRAM](experiments/physical-envelope-001/evidence/richer-effects-002/physical-new600-snapshots-001/physical-atlas/atlas-36-lcd-gram.png)

The second sheet belongs to richer candidate 002. Each image in the atlas links
to its own source evidence; later source changes do not relabel historical
captures as current-image qualification.

## Start here

| Task | Guide |
| --- | --- |
| Browse every test effect | [FX atlas and coverage inventory](docs/fx-atlas/README.md) |
| Build, run and reproduce checks | [Build and run](docs/BUILD-AND-RUN.md) |
| Identify firmware lanes and last recorded board image | [Current state](docs/CURRENT-STATE.md) |
| Understand measured limits and rendering choices | [Performance findings](docs/PERFORMANCE.md) |
| Reuse voxel rendering and optimisation tricks | [Voxel technique guide](docs/voxel-techniques/README.md) |
| Understand PR consolidation and independent alternatives | [Merge ledger](docs/MERGEDOWN-001.md) |
| Port shaders into another context | [Shader reference cards](experiments/physical-envelope-001/research/shader-reference/INDEX.md) |
| Inspect physical measurement methodology | [Qualification contract](docs/QUALIFICATION.md), [lab test suite](experiments/physical-envelope-001/TEST-SUITE.md) |

## Independent firmware lanes

The Foundation application provides scene engines, presets, parameters, touch
interaction and a native desktop evaluator. Its registered native lineup
contains five kernel scenes and 27 population scenes, with 96 preset frames.
The gated l/m/n image adds seven experimental selections for 39 total; its
60-cohort campaign is separate from the previous four-family O3 checkpoint.
Neither matrix physically qualifies every registered scene.

The laboratory retains independent kernels and transport experiments. The
oil/material, retro/HQ, optical-texture and richer builds are separate
executables, so competing approaches remain reproducible without forcing one
renderer. Their archived performance results remain bound to each image SHA.

The voxel source now combines the original native-resolution worlds, live
horizon controls, ocean and camera work, Saltglass, Stormglass derivatives,
and the six Renaissance/Expedition worlds. PR #26 and #27 document the early
voxel changes and their cumulative optimization tranche. The exact integrated
source/image qualification is recorded above; older trio, Saltglass and
Stormglass O2 measurements remain useful historical evidence only.

The isolated [Stormglass prototype family](experiments/voxel-worlds-003/prototype-stormglass-v2x/INDEX.md)
now contains v2c–v2n with per-scene source, native host previews, replay
evidence and clearly bounded claims. The v2l–v2n tranche applies and tests
techniques from PR #27: visibility/depth rejection, signed quotient stepping
with fog hoisting, and serial/interleaved/grouped column scheduling. Original
specimens remain isolated; exact v2l/m/n snapshots are now admitted by the
explicit experimental build gate for matched physical tests. Host operation
counts and probes remain distinct from the image-specific physical findings.

The richer gallery has 114 scenes: 36 new demonstrations, 72 preserved Claude
HQ scenes and six dramatic derivatives. It starts a twelve-second automatic
tour. Tap the left third for the previous effect, the right third for the next,
and hold the middle third for 650 ms to toggle automatic scene changes. Effect
animation continues in manual browsing. Physical touch validation is pending.
Serial parameters and deterministic timing/screenshot commands are documented
in the [richer guide](experiments/physical-envelope-001/RICHER-EFFECTS-001.md).

The recovered [artist kernels](experiments/artist-packs-001/README.md) retain
three 512-variant parameterized packs and a standalone spacecraft geometry
study. They remain a separate native prototype collection; their 29/30/31 FPS
labels are design metadata, not measurements or firmware admission. The
[optical/shader audition](experiments/physical-envelope-001/optical-illusion-lab/README.md)
adds eighteen independent illusion and texture scenes with its own firmware,
controls, host oracles and historical physical evidence.
## What the hardware has demonstrated

A full RGB565 frame is 153,600 bytes, giving an ideal 30.720 ms payload time at
40 MHz SPI. Qualified fast paths reach approximately 30.77 ms service intervals
by overlapping native tile computation with DMA and using a continuous address
window. Exact specialization and internal-SRAM lookup placement leave more CPU
budget for useful detail. They do not increase the SPI payload capacity.

In richer candidate 002, 35 of 36 new scenes completed their 600-frame cohort
with zero 30 FPS deadline misses. Candidate 004's six dramatic derivatives ran
three 600-frame repeats each; Ringed World passed its 16 FPS target, while the
other five missed their inherited targets. These are frame-service results,
scoped to exact firmware hashes and parameters. They are not blanket FPS claims
for the repository. See [the measured tables](docs/PERFORMANCE.md).

Raw UART, frame samples, receipts, build logs, native references, source archives,
and retained binaries live under `experiments/physical-envelope-001/evidence/`.
Failed optimisations and target misses remain useful research evidence. The
merged source tree requires its own hardware qualification before its timings
can replace those of an archived image.

## Development and provenance

Start with [AGENTS.md](AGENTS.md), [roadmap](docs/ROADMAP.md) and the qualification
contract. Preserve full-quality defaults, make approximations explicit, and
measure compute, transfer and input costs independently where possible. Classic
ESP32 does not provide S3 SIMD. Never infer board identity from a COM number.

The historical [cyd-diviner campaign](https://github.com/techrote/cyd-diviner/pull/7)
and [USBaudio-ESP32S3](https://github.com/techrote/USBaudio-ESP32S3) supplied
measurements and numerical research. CyberSand inspired shader interpretations;
source provenance and reuse limits are recorded in shader cards and component
notices. This repository does not assert a blanket license for donor code or
assets. Review the relevant notice before reuse.

Integration consolidates research and documentation. It is not a production
release, a new flash operation or a declaration that every hardware gate passed.
