# Agent C: PR35/36 and campaign handoff

**Renderer review PASS; no required renderer fix. Exact-image native references
for all72 presets are ready. Runtime tools are frozen pending root's active
capture and provenance addendum. No hardware was accessed by this agent.**

## PR35/36 review

Detached worktree `C:/cyd-diviner/CYD-VISI0NS-pr-review-c` is at cumulative PR36
head `594f8a2c6170f828c1e77f1887ea476d6157981c`. PR35 is
`b0d873fc3867c71d39e6c64fa90b8b879f2df48d`, stacked on PR34
`4a9e3046ae5a0edf4e09d3192f1298301ceb6339`. Nimbus source is unchanged on PR36;
the native binary is the cumulative tip, not a separately rebuilt PR35 image.

[TRIAGE.md](TRIAGE.md) records exact IDs, palettes, seeds and dependencies.
[BASELINE-IMPORT-001.json](BASELINE-IMPORT-001.json) binds eight donor blobs.
The six family IDs are nimbus-skies/climes/expeditions and
radiance-polar/nebula/expeditions, with three presets each. Both already
truthfully override supportsParallelUpdate and use the supplied executor.

All18 dedicated MSVC Release CTests passed:73,728 route steps and3,456 exact
serial/parallel RGB565/state comparisons, allocation guards, immutable maps,
route seams/clearance and numerical occlusion/packing/reconstruction oracles.
See [native-baseline-001/results.json](native-baseline-001/results.json) and
its command log. No detached renderer file was changed or remotely pushed.

Code inspection found disjoint column ownership, private240-byte depth scratch,
synchronous projection completion before immutable raster, bounded lookup
codes, periodic map wrapping and no per-frame allocation. Nimbus uses100,864 B
of arena; Radiance99,328 B. Object/task/stack/strip costs remain separate.
Low-resolution coverage/emission caches are explicit field approximations
reconstructed into native320×240 output, not full framebuffer scaling.

[native-gallery-001/manifest.json](native-gallery-001/manifest.json) contains
18 native PNGs,18 lossless24-frame clips and36 matched96-sample host cohorts.
All render and benchmark compute0/1 frame/state hashes match. Static images
are frame240; clips sample steps6..144. These are host previews/shared-host
timings, not CYD photographs or target FPS. Both contact sheets were inspected:

![Nimbus native host](native-gallery-001/nimbus-contact.png)

![Radiance native host](native-gallery-001/radiance-contact.png)

Default repeated fixed-step updates are correct but regenerate discarded
projections at N2..4. Exact final-only batching looks feasible because advance
depends on immutable maps/scalar state; it is **not implemented or measured**
here. Root requested unchanged baseline renderer arithmetic and batch0.

## Current campaign artifacts

The new rig is
`experiments/voxel-worlds-003/evidence/pr-scenes-028-036-physical001/`.
Root's actual package is clean source
`7d9446cfb691287efe4ccadb7727d6bf0a9dd15c`, tree
`718d1e7a1fec516cebc168ef272fd7afa08b12cbce1a44dea93b691e6a5e7410`,
app SHA`0e0c5e7d3d7263d8d329994496f3971fbfe13d6c3ccb7a8b5b1c5d111390fde4`,
972,032 B. Root's retained install is `install-candidate-001/receipt.json`.
The actual package/install/smoke-reference offline plan passed.

Exact-image references completed:

- `smoke-oracles-001/manifest.json`: atlas-celestial p0/palette2,126 steps.
- `fixed-oracles-001/manifest.json`: all72 reviewed presets,126 steps each,
  exact compute0/1 frame/state parity, native full-tree marker, RGB565/PNG
  reconstruction and actual package/executable hashes.

The native evaluator is
`out/pr-scenes-028-036-native001/Release/visions.exe`. Old donor previews must
not substitute for these combined-image references.

Profiles are smoke(first preset), fixed(all72) and trace(all72), repeats1..3.
All use30 warmup/96 measured presents, native/window/rows16/prepare1,
parallel1/compute1,preferred palettes/default seeds,params(.5,.5),horizonauto,
HUD/damageoff,240/40 MHz. Batching is off throughout. Fixed/smoke use N1/cap0;
trace uses ordinary accumulator/cap30 and actual final App step,0..4 supplied
steps,clamp/drop accounting. Trace references must be generated **after closed
capture** using its actual ending steps and raw/results hashes.

Eight offline groups pass in `offline-tests-004.log`: full72-preset structures,
repeats, real-controller smoke/no-more-TX timeout, source/slot/preset/native/
counter corruption, raw noise/TX/truncation/order, input-loss stop and short
write no retry. Fixtures are explicitly synthetic and temporary. Failed001
(missing HEX64 alias, fixed before smoke) and intermediate002/003 are retained.

For future operator commands, use current `capture.py --help`,
`generate_oracles.py --help` and `analyze.py --help`. Fixed capture needs the
actual package, retained install, exact native manifest and fresh output;
analysis needs those plus a fresh output directory. Trace capture ends
CAPTURED_PENDING_NATIVE until dynamic references/analysis pass. Root has a
separate `run_frozen_capture.py` launcher under independent review for future
runs. Do not launch another owner while the current campaign is active.

## Provenance incident: preserve explicitly

I edited capture.py/pr_rig.py at11:35:34 after readiness, while root's fixed
campaign had already started. That was a workflow error. All runtime edits
stopped. No MCU firmware, raw capture or result receipt was rewritten.

Exact originals matching smoke's recorded hashes were recovered in
[smoke-runtime-recovery-001](smoke-runtime-recovery-001/README.md):

- capture.py:`f79971beb8890ced3da5aa6697c2182b4c57c529b95d7d0afe1abb6bad71bf30`
- pr_rig.py:`71eedd6a9d16381e66ade8c9166e0fc3ee181975003926c70a801d2baa4b9967`

The capture recipe independently reproduces the original capture bytes.
Current publication copies,diff,mtimes and unchanged timed/cohort/native AST
checks are retained. Root/Luna independently verified the recovery. Root's
reviewer owns the additive loaded-versus-completion-hash correction using
actual start/import timing. **Do not overwrite finally toolhashes or claim the
files never changed.** The current-publication freeze is not an as-loaded
fixed-campaign receipt. Recovered scripts are references, not entrypoints at
their archive paths.

Pending after capture closure: strict integer checks for generated/transmitted
pixels,submissions,skipped tiles and end counts/step fields that currently use
numeric equality; prospective immutable tool snapshots/start-finish checks.
The MCU emits integers and actual timing arithmetic is unaffected, but the
validator limitation must remain documented. No such hardening was applied to
the active code. **Do not run build_rig.py against the active directory**; it
is a historical initial derivation recipe, not a safe current maintenance
command. Future changes need a new checkpoint and independent review.
