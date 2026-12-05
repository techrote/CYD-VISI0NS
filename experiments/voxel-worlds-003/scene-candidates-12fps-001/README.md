# Three voxel scene candidates — 12 FPS floor

Three independent artist/engineering passes produced native 320×240 voxel
scene candidates with bounded work. The mission CYD's current O2 image includes
Stormglass Reach, corrected Verdant Sink, Citadel Pass, and the v2a/v2b
derivatives. The active performance floor is every complete displayed frame
at or below **83,333 µs** (12 FPS), with native-resolution rendering and no HUD.

Stormglass Reach, corrected Verdant Sink, Citadel Pass, Stormglass v2a and v2b
are registered in the mission CYD's O2 app. The original trio was measured on COM28 at native
320×240, 240 MHz CPU and 40 MHz LCD. Their corrected-image stress run contains
27 cohorts / 2,592 frames, and all samples pass the measured 12 FPS floor.
Host timings and work bounds for separate prototypes remain host-only unless
the evidence below explicitly identifies a physical run.

## Candidate matrix

| Candidate | Native preview and motion | Distinctive approach | Bounded resources | Evidence state |
|---|---|---|---|---|
| [Stormglass Reach](reef/README.md) | [Three native palettes](reef/native-evidence-002/three-palettes-native.png), [Ember motion](reef/native-evidence-002/motion-p0.gif), [Glacial motion](reef/native-evidence-002/motion-p1.gif), [Verdant motion](reef/native-evidence-002/motion-p2.gif) | Low forward flight through terraced islands and a sinuous rough-water channel | 101,376 B arena; ≤25,600 projection visits/frame | Registered in O2 firmware; 9 physical cohorts / 864 frames; max 52,091 µs. See [corrected trio qualification](../evidence/voxel-scene-29fps-001/scene-trio-stress-spatial-fix-001/analysis/PHYSICAL-RESULTS-001.md) |
| [Verdant Sink](jungle/README.md) | [Native palette/camera/horizon sheet](jungle/previews/jungle-comparison.png), [12-frame 320×240 motion](jungle/previews/motion/verdant-sink-motion.gif) | Dense low-camera forest creek, stepped root banks, 80 tree descriptors and a hard 24-sprite visible shortlist | 101,376 B arena; 6,720 terrain samples; ≤24 sprites; ≤287,376 sprite pixel writes | Integrated and corrected in O2; 9 physical cohorts / 864 frames; max 73,323 µs. See [corrected trio qualification](../evidence/voxel-scene-29fps-001/scene-trio-stress-spatial-fix-001/analysis/PHYSICAL-RESULTS-001.md) |
| [Citadel Pass](citadel/README.md) | [Brass default](citadel/gallery/brass-default.png), [steeper/high-eye view](citadel/gallery/brass-steeper-high-eye.png), [Cyan palette](citadel/gallery/cyan-default.png) | Low-camera city canyon with separated building lots, plazas, tower setbacks and a broad transit avenue | 93,184 B arena; depth84 ≤13,440 visits/frame | Registered in O2 firmware; 9 physical cohorts / 864 frames; max 51,398 µs. See [corrected trio qualification](../evidence/voxel-scene-29fps-001/scene-trio-stress-spatial-fix-001/analysis/PHYSICAL-RESULTS-001.md) |

## Stormglass derivatives

Both derivatives are distinct native-resolution, HUD-free worlds. Their GIFs
and host timings remain separate from the physical results. The O2 image on
COM28 includes both renderers; their exact-image physical measurements follow.

| Prototype | Look | Native evidence | Bound and verification |
|---|---|---|---|
| [Stormglass v2a — Cobalt Runnel](stormglass-v2a/README.md) | Tight breached basalt wall and bright cobalt slot-water route, with warm stormbreak and V-shaped foam | [Three palette frame sheet](stormglass-v2a/native-evidence-001/three-palettes-native.png), [Cobalt motion](stormglass-v2a/native-evidence-001/motion-p0.gif) | 101,376 B scene arena; ≤15,360 projection samples/frame; 864 samples per transport; max 49,034 µs window / 48,250 µs stream; 12 FPS pass |
| [Stormglass v2b — Low Squall Run](stormglass-v2b/README.md) | Open-ocean trough between crossed swell shoulders and sparse foam; no land or solar disc | [Three-preset motion contact sheet](stormglass-v2b/native-evidence-001/motion-presets-contact.png), [motion GIF](stormglass-v2b/native-evidence-001/motion-p0.gif) | 101,376 B scene arena; ≤25,600 visits/frame; 864 samples per transport; max 50,220 µs window / 49,306 µs stream; 12 FPS pass |

V2A's host workload recorded 180 animated frames for each of three presets,
with serial and two-thread column rendering producing identical state and
pixels. V2B also passed deterministic replay and control endpoint checks; all
540 captured frames used the full 25,600-visit cap. Its desktop p50 ranged
296–464 µs, p95 482–709 µs and maximum 1,927 µs. These host times include
instrumentation where noted and must not be read as embedded performance.

## Review and refinement

- Reef review found a legible open-water route, valid operation/memory bounds,
  correct source/target-compile evidence scope and no performance overclaim.
  Its README now records the complete indexed-frame reprojection after a
  horizon change and budgets image clear plus terrain writes.
- Citadel review recommended clearer building breaks and avenue identity.
  The follow-up introduced separated lots, courtyard gaps, stepped podiums,
  selected towers and broken ramparts. The avenue remains broad and readable;
  the scene still represents a monumental corridor more than a populated city.
  Current and archived depth comparisons are kept distinct in its report.
- Jungle review verified the native hash checks and sprite limits. Its README
  distinguishes the cedar's 4×4 crowns, includes bounded shortlist insertion
  shifts, and retains an unscaled 12-frame motion capture. Repeated host timing
  values are build-machine observations only.

The original trio and both derivatives are registered. The v2 measurements
share one image, 240/40 MHz clocks, maximum scene parameters, horizon row 32,
parallel raster/compute, 16-row window transfer and three repeated 96-frame
cohorts per preset. In the window-path baseline, scene medians were 46.082 ms
for v2a and 48.988 ms for v2b;
the pooled worst sample was 50.220 ms. See the [exact-image v2 physical report](../evidence/voxel-scene-29fps-001/stormglass-v2-install-001/physical-qualification-001/PHYSICAL-RESULTS-001.md).
The current campaign covers those two derivatives, not all five registered
scenes. Preserve full-quality geometry while using measured headroom to test
optional detail; earlier Saltglass depth results showed fewer visits alone did
not materially improve complete-frame FPS. The matched [window/stream A/B](../evidence/voxel-scene-29fps-001/stormglass-v2-install-001/transport-stream-ab-001/PHYSICAL-TRANSPORT-AB-001.md)
found matching seeds and final software frame/state hashes with a consistent but modest
transport gain. The device is now left with v2a and stream mode selected.

## Reproduction and provenance

Each candidate README contains exact build/run commands, raw timing data,
per-frame image evidence, memory/work budgets, source hashes and limitations.
Candidate-local `SHA256SUMS.txt` files cover each recorded evidence set. The
refined Citadel additionally records source/gallery hashes in
`citadel/provenance.json`; the jungle manifest aggregate is
`906125edc9f4164f76c2f74cb0055d9a7ec031c5ff92391db13fb38e8103cfb6` at the
last agent validation. Verify the candidate-local manifest after any update.

The `reef`, `jungle`, `citadel`, `stormglass-v2a` and `stormglass-v2b` folders
retain candidate documentation and native evidence; their target renderers
are integrated in shared firmware sources. The exact installed package is
[retained here](../evidence/stormglass-v2-registered-001/ota-app-only/).
All research and evidence remains archived in the shared worktree.
