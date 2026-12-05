# PR28/30–36 physical rig peer review

## Result

The closed fixed-work capture passes an independent offline replay against the exact retained install, raw UART transcript, 72 native references and reviewed catalog. The capture contains 72 scene/preset cohorts and 6,912 measured presents. All cohorts end at 126 supplied fixed steps, and all 72 target frame and state hashes match the host native oracles.

The capture scope remains software render/submit/transfer timing. It does not measure LCD GRAM or optical scanout. The fixed-work plan has no pacing cap and disables batching.

The independently recomputed complete-frame interval medians span 46,000–92,067 µs; maxima span 46,054–93,121 µs. All 96 samples meet or exceed 12 FPS (interval ≤83,333 µs) in 62 of 72 cohorts and meet or exceed 20 FPS (interval ≤50,000 µs) in 21 of 72. No cohort meets 24 or 30 FPS for all 96 samples. Ten cohorts have samples below 12 FPS; `radiance-polar`, `radiance-nebula` and `radiance-expeditions` are below 12 FPS throughout. These are per-sample interval checks, not panel refresh measurements.

The catalog check independently confirms 24 families, presets 0–2 per family, 72 total presets, and nine presets from each of PRs 28, 30–36. The physical raw replay also validates the complete transaction sequence, correlated four-row status snapshots, no TX during timed windows, 96 ordered typed timing samples per cohort, exact configuration, stable input/telemetry counters and native endpoint hashes.

## Source binding addendum for the fixed capture

`fixed-072-001/results.json` binds to the clean package source tree `718d1e7a1fec516cebc168ef272fd7afa08b12cbce1a44dea93b691e6a5e7410` and image SHA256 `0e0c5e7d3d7263d8d329994496f3971fbfe13d6c3ccb7a8b5b1c5d111390fde4`.

The preserved fixed capture hashes are results `a6a81fcc5e2e3cc435040e3432c8c4ab8a32e4873360c0514297cfcbc83fe266` and raw UART `72672f82850290bd2bde926f7905e2cbf3849107929da48e46776807a8206da8`. The exact-image native manifest is `8b2502fdc543c2b42651bc71c078f3a0e1beb55971907e25b522c2818045a59f`. The recovered-source binding receipt is `2b5020649daad2237e71d259e9c6852339e93203049c84ecd07a90a3ab10f111`.

The run began at `2026-12-05T11:35:12.650163Z` and finished at `2026-12-05T11:58:16.761Z`. The `capture.py` and `pr_rig.py` files changed at `11:35:34.413409Z` and `11:35:34.410897Z`, respectively, while the run was active. Their final path-byte hashes recorded by `capture.py` are `f6d315fbfcb159fcf193b7de8e247da9f3aa8bfc3ed3ee1c6da8442611a98c15` and `fc5d9175e4f5653f4f7d610f7d1c36bba68cd7716cde356eb6a1e9bb52739ac4`.

The capture's `finally` block reads those paths when the process exits. Those values therefore bind the file bytes at completion, not necessarily the module bytes loaded at process start. The independently recovered pre-edit files in `research/pr-scenes-028-036/agent-c/smoke-runtime-recovery-001/` hash to `f79971beb8890ced3da5aa6697c2182b4c57c529b95d7d0afe1abb6bad71bf30` (`capture.py`) and `71eedd6a9d16381e66ade8c9166e0fc3ee181975003926c70a801d2baa4b9967` (`pr_rig.py`). These exactly match the smoke run's recorded tool hashes and an independent byte-identical reconstruction recipe. Because the fixed run's `started_utc` precedes the two file edits, and both files load before the capture start timestamp is recorded, the run is attributable to those pre-edit modules by process-start timing. This is a strong timestamp inference, not a prelaunch snapshot. The fixed capture's raw UART, results, and final-time tool hashes remain unmodified.

## Validator hardening finding

The shared cohort validator requires `type(x) is int` for timing phases, the sample index, interval and memory fields, and supplied steps. However, equality-only checks accept JSON floats and some booleans for `generated_pixels`, `transmitted_pixels`, `submissions`, `skipped_tiles`, and fixed end fields such as `samples`, `external_commands`, `telemetry_drops`, `app_step_end`, `steps_per_present` and `bench_steps` when their values compare equal to integers. I reproduced each acceptance on in-memory capture copies. The independent peer guard rejects all ten non-integer mutations across all 72 fixed cohorts. Actual MCU emissions are integer counters; this is a validator-hardening issue and does not change captured timings or data.

## Launcher review

The `run_frozen_capture.py` wrapper's offline trace plan passed. Its snapshot covered all 11 loaded repository source/metadata files used by the child, and source hashes, mtimes and firmware fingerprint remained stable. In plan-only mode it imports the legacy link class but never instantiates it; it rewrites the child command to `capture plan`, which exits before `run()` opens a link. Seven fake-process tests passed the cleanup branches for already-exited, graceful interrupt, terminate fallback, kill fallback, unreaped child, signal error, and wait error.

## Reproduction artifacts

- `peer_audit.py`: raw replay, native comparison, independent interval summary, catalog coverage and supplemental strict type guard.
- `smoke-replay-001.json`: independently replayed smoke receipt and exact recovered tool hash bindings.
- `fixed-replay-001.json`: 72-cohort independent replay, per-cohort summaries and source-hash timestamp addendum.
- `test-rig-replay.log`: synthetic guard/controller replay; no serial object.
- `test_launcher_cleanup.py` and `launcher-cleanup-tests-001.log`: seven fake-process cleanup tests; no subprocess or serial object.
