# Performance/rendering documentation completeness audit 001

**Read-only shared-source audit; no firmware, hardware, measurements or commits.**
Observed source/evidence on 2026-12-05 while root finalized the same-image Amber
follow-up. Root owns that report's current numerical/index refresh; this patch
intentionally does not replace its checkpoint counts or timing conclusions.

## Material findings and proposed changes

| Priority | Finding | Consequence and bounded recommendation |
| --- | --- | --- |
| P1 | Durable handover's two canonical documentation links use four parent traversals from a three-deep directory | Both current-board and technique-guide links resolve outside the repository. Change `../../../../docs/` to `../../../docs/`. |
| P1 | The handover's current pointer is followed by archived present-tense operational claims and headings still named "Current" / "Current next action" | A resuming agent can select old batching/Stormglass images or act on stale serial instructions. Add an explicit historical scope umbrella before the archived checkpoints and rename only ambiguous historical headings; retain every old receipt/body claim. |
| P2 | New async work appears only as pending index links, without its reusable tradeoff/ownership model in the guide | Add a clearly unmeasured split-cache recipe: immutable front metadata, one prepared-frame latency, distinct producer/displayed sequence, ideal `max(U,P)` model and contention limits, split storage/actual requests, final-drain promotion, hashing outside timed publication, owner quiescence versus deferred task reclamation, forced frame0 restore. |
| P2 | Grain LUT/mask specimen is absent from guide/retrieval metadata | Add the exact 32-residue periodic selector, signed phase/zero-rotation/rim contracts, callback-local scratch and setup-versus-span cost. Record the five-mode specimen's +8,590 B object text and changed static stack/inlining. Compare candidate Direct before attributing any future LUT gain; physical timing is pending. |
| P2 | Native layout explanation does not name the preserved lower-resolution `voxel` exception | `voxel.cpp` uses a 160×120 indexed cache with half-step `sample2` index interpolation, 35,584 B arena; it is distinct from native `voxelworld`/LMN. Label this exception so smaller legacy budgets are not reused as native claims. |
| P2 | Shared capacity guidance lacks the newly demonstrated float-format failure mode | Add exact emitted-token width, trailing-zero and signed-zero guidance, linking bounds004 (1,125 B end including LF) as an uninstalled-overlay proof. Preserve earlier image-specific bounds and receipts. |
| P2 | Rendering recipe's batching note stops at prototype001's unmeasured target scope | Link the completed shared batch002 fixed/ordinary campaign without relabeling prototype001 as executed. |

The [suggested patch](suggested-docs.patch) is optional and unapplied. It changes
only guide sections, retrieval tags/pending grain link and handover scope/links.
It leaves root's current Amber/follow-up status fields and numerical tables
alone. Run `git apply --check` before applying because root may concurrently
update these documents; rebase relevant hunks rather than restoring old files.

## Existing material that already passes the completeness check

- Native indexed versus packed material maps and RGB565 wire bytes are separated
  correctly: 16,384+8,192+76,800 = 101,376 B; palettes and authored color paths
  remain scene-specific. Broad world, ocean, forest/sprite/grass, solar/filament,
  aurora, skyline/occlusion, route wrap and low-camera coherence recipes have
  actual source and evidence links.
- Horizon, eye height and compile-time draw distance already have different
  contracts. Accepted/rejected framing and Saltglass depth48/56/72 negative
  performance findings are retained. No generic live draw-distance claim is made.
- Reciprocal one-correction domains, exact visibility inequality, conservative
  depth bound, signed quotient stepping, fog/clamp order, centerline caching,
  baked lit materials, sky/shade caches and optional 8,736 B quotient LUT are
  documented with scopes and reproduction. Visibility-only and cache-only losses
  are preserved. Classic LX6 is not described as S3 SIMD.
- Batch contexts, zero/pause/fallback behavior, fixed-N versus ordinary traces,
  actual endpoint oracles, cap/clamp/drop work and CPU worker capability are
  distinguished. DMA ownership/final drain, prepare-before-wait, byte order,
  16-row reservation versus 32-row hypothetical allocation, window/stream,
  no worker nesting and shared memory contention are already explicit.
- Complete interval versus overlapped phases, 30.720 ms payload floor, measured
  30.77 ms historical transport, O3 app/O2 dependencies and retained-method
  compiler probes are scoped. Software hashes are not LCD GRAM/optical evidence;
  longer endurance and owner motion remain open rather than inferred.

## Source/evidence anchors for the additions

- [`voxel.cpp`](../../../../src/population/voxel.cpp),
  [`sample2`](../../../../include/visions/population/common.h), and
  [registry](../../../../src/population/population.cpp): 160×120/19,200 B cache,
  16,384 B heights, 35,584 B registered state; half-step interpolation, not
  nearest-neighbor duplication.
- [Engine002 contract/evidence](../../prototype-voxel-double-index-002/README.md):
  actual host overlap/lifetime oracle, FreeRTOS boundary and compile-only target
  resource probe; no actual task/heap or displayed-performance claim.
- [Admission overlay](../../prototype-async-admission-001/README.md),
  [qualification003](../../prototype-async-admission-001/evidence/qualification-check-003.json)
  and [bounds004](../../prototype-async-admission-001/evidence/bounds-004.json):
  complete isolated OTA compile/model evidence, live admission still NOT-RUN.
- [Grain specimen](../../prototype-amber-grain-lut-001/README.md),
  [selectors](../../prototype-amber-grain-lut-001/include/grain_selector.h),
  [candidate](../../prototype-amber-grain-lut-001/candidate/grain.cpp),
  [host002](../../prototype-amber-grain-lut-001/evidence/host-002/receipt.json),
  [target003](../../prototype-amber-grain-lut-001/evidence/target-003/receipt.json):
  exact helper formulas and recorded object/stack/source-work costs. This audit
  cites scope and contracts; independent deeper grain review is a separate task.
- [Current Amber physical report](../../evidence/amber003-physical-001/PHYSICAL-RESULTS-001.md),
  [batch report](../../evidence/voxel-update-batch-physical-001/PHYSICAL-RESULTS-001.md),
  [DMA report](../../evidence/dma-prepare-physical-001/PERFORMANCE-RESULTS-001.md),
  [historical camera/depth study](../../evidence/voxel-scene-29fps-001/physical-framing-ab-001/README.md):
  no gain is multiplied across these separate images.

## Link/provenance checks and limits

Initial check inspected 281 local file links in the eight Markdown entry/guide/
handover files: exactly the two handover links above were missing. All 15
machine-index file paths existed. The proposed Markdown outputs resolve all
of their local file links (158 checked). Anchor fragments, remote
URLs and optical/physical behavior were not tested. No measurement capture
was opened as a live serial stream or modified.

Observed Git HEAD: `74ad1ef68fd27e84a35db67ed85c7f7ef780115a`. Input hashes below bind the read snapshot,
not a new firmware fingerprint. Current/root-owned follow-up content can move
without changing the installed D37 image. Patch SHA-256: `b426ad9ee6690de505a72565059c06487feb28686a358e4ea703dda7809b9787`.

| Read document | SHA-256 |
| --- | --- |
| `README.md` | `df6ed082f42317b33539a1559bba502ae12ae88a56161b6cfca73736cf81893c` |
| `docs/CURRENT-STATE.md` | `f6f5d5580305fcda3287c82b79013a5f6c0b35185b547bbb69894e86c8e63b8c` |
| `docs/PERFORMANCE.md` | `4045e86f5ea854e0206e76f205d92f3c1cd935222c774b760fda90e715a3a1ca` |
| `docs/voxel-techniques/README.md` | `e54787f304ce073d5b82ba42695da25ce33da1c20d736623d8d5073ad3c3dfff` |
| `docs/voxel-techniques/KERNELS.md` | `9af1ebb15c7f8df02634af797294fc2de9918412ab9164c03999efa99ff76fc6` |
| `docs/voxel-techniques/PIPELINE.md` | `23fb79416a2722667595e1ef00f94630a47aa90a62c2a469bb2cf4a9ff198e02` |
| `docs/voxel-techniques/RENDERING.md` | `6a4ab02e04c9f8569793e5bb9d631d500aa3ea065399d102ace6c406fb895df0` |
| `docs/voxel-techniques/index.json` | `62a0b7d89f57f8380e7a33f5992e9f722389ac1ebf51783d521c06b0c37d50f3` |
| `experiments/voxel-worlds-003/serial-ota-prototype/LUNA-HANDOVER.md` | `462064675ea57e623b68f38090bd851a5db706baa157c110f8189a2701b085cb` |
