# Squallglass physical projection A/B — 2026-12-04

This campaign compares the exact 64-bit ray projection with the exact split-Q15 32-bit implementation on the mission CYD. The normal split32 candidate was restored after the reference run. Both were physically installed through the qualified resident OTA loader, and each installation passed the deferred first-frame self-test. The known-good split32 app is selected and VALID at `0x190000`; the valid reference64 image remains in `0x10000` as the alternate slot.

## Scope and qualification

- Board: classic ESP32-D0WD-V3 v3.1, MAC `b8:bb:11:82:b2:24`, 4 MiB flash, no PSRAM.
- Both app builds use source commit `1671aa12eabf3c48362a38bd02579a01575ad5e7`, source-tree fingerprint `9ad0b629c1133a9b873903848a2f507fd5c47ea024f2ee27f90391f9e86e7a37`, O2, CPU 240 MHz and LCD SPI 40 MHz.
- Reference64 app: 563,520 bytes, SHA-256 `99915050677a9fc79039938a5b921baee84dc1472ff0a99931b219bc7d736938`; flags `VISIONS_OCEAN_Q12_RAY=0`, `VISIONS_OCEAN_SPLIT_Q15_RAY=0`.
- Split32 app: 563,568 bytes, SHA-256 `0e7e6710d6a9580be67f0527a30bdd74088bf316ded208035dd27a1751ff621d`; flags `VISIONS_OCEAN_Q12_RAY=0`, `VISIONS_OCEAN_SPLIT_Q15_RAY=1`.
- Each preset used 30 warm-up and 96 measured frames, same seed/palette/parameters `(0.5,0.5)`, HUD off, 8-row strips, window transport, serial rendering, compute worker off, damage off and FPS cap off. The paired command set disables HUD immediately before each benchmark and validates both setup status and `bench_begin`.
- All three preset pairs have identical software state hashes and software frame hashes. These hashes are not physical LCD readbacks or optical captures. All samples are present; external-command count and telemetry-drop count are zero.

## Matched results

| Preset | Reference64 median frame interval | Split32 median frame interval | Interval Δ | Reference64 median raster | Split32 median raster | Raster Δ | Output hash equal |
|---:|---:|---:|---:|---:|---:|---:|:---:|
| 0 | 109.946 ms (9.095 FPS) | 109.007 ms (9.174 FPS) | −0.85% | 18.529 ms | 18.806 ms | +1.50% | Yes |
| 1 | 109.979 ms (9.093 FPS) | 109.068 ms (9.169 FPS) | −0.83% | 20.202 ms | 20.473 ms | +1.34% | Yes |
| 2 | 110.008 ms (9.090 FPS) | 109.966 ms (9.094 FPS) | −0.04% | 19.329 ms | 19.601 ms | +1.41% | Yes |

The total interval difference is negligible and inconsistent by preset; split32 raster time is about 1.3–1.5% slower in these matched runs. Split32 therefore preserves output exactly, but this campaign does not show a useful physical speed gain. Keep it as a compact exact implementation, not as a proven optimization. The same split32 medians were re-observed in the initial candidate006 baseline within the report precision.

## Baseline pipeline/core sweep

Candidate006 split32 was also benchmarked across all three presets of `voxelworld`, `tidelock` and `squallglass`. Each of the 27 cases has 30 warm-ups, 96 measured frames and no telemetry loss. The table below shows median full-frame intervals; every mode produced matching final software frame and state hashes within each scene/preset.

| Scene | Preset | Serial | Parallel rows | Compute worker |
|---|---:|---:|---:|---:|
| Voxelworld | 0 | 59.003 ms / 16.95 FPS | 55.004 ms / 18.18 FPS | 50.005 ms / 20.00 FPS |
| Voxelworld | 1 | 71.004 ms / 14.08 FPS | 71.000 ms / 14.08 FPS | 54.000 ms / 18.52 FPS |
| Voxelworld | 2 | 56.994 ms / 17.55 FPS | 56.849 ms / 17.59 FPS | 47.006 ms / 21.27 FPS |
| Tidelock | 0 | 66.990 ms / 14.93 FPS | 66.956 ms / 14.94 FPS | 51.985 ms / 19.24 FPS |
| Tidelock | 1 | 63.133 ms / 15.84 FPS | 63.093 ms / 15.85 FPS | 50.000 ms / 20.00 FPS |
| Tidelock | 2 | 67.902 ms / 14.73 FPS | 67.188 ms / 14.88 FPS | 52.026 ms / 19.22 FPS |
| Squallglass | 0 | 109.007 ms / 9.17 FPS | 107.952 ms / 9.26 FPS | 73.971 ms / 13.52 FPS |
| Squallglass | 1 | 109.067 ms / 9.17 FPS | 106.996 ms / 9.35 FPS | 74.017 ms / 13.51 FPS |
| Squallglass | 2 | 109.966 ms / 9.09 FPS | 107.070 ms / 9.34 FPS | 74.012 ms / 13.51 FPS |

Parallel-row rendering consistently reduces raster time, often by about 4–10 ms, but contributes little to full-frame cadence in these settings. Compute-worker mode materially improves full-frame cadence on all three worlds and the ocean, but still does not reach 23 FPS. Treat that as the best current configuration to refine, not as a quality-free guarantee.

The final live device report after baseline had HUD off, scene `voxelworld` preset 2 running at cap 30, 128,196 bytes free heap and an 86,004-byte largest block with the worker allocated. The final post-A/B status reports 132,768 bytes free with the worker idle; allocator values are state-dependent.

## Reproduction and raw evidence

- [`voxel-baseline-002`](../voxel-baseline-002/) contains the reusable capture script, preflight and final status, 27-benchmark JSON, and timestamped raw UART TX/RX log.
- [`reference64-002`](reference64-002/) contains the reference raw UART log, 3×96 measurements, provenance and summary. The installation receipt is [`install-reference-002`](install-reference-002/receipt.json).
- [`split32`](split32/) contains the matched repeat after candidate006 was restored; its install receipt is [`install-split32-001`](install-split32-001/receipt.json).
- [`summary.json`](summary.json), [`summary.csv`](summary.csv), and [`analyze_ab.py`](analyze_ab.py) validate the paired configuration fields, sample counts, telemetry and hashes before computing median/p95/max deltas.
- The exact image package and manifest are retained under [`candidate-ocean-reference-001`](../../serial-ota-prototype/candidate-ocean-reference-001/README.md); the normal split32 image is [`candidate-system-image-006`](../../serial-ota-prototype/candidate-system-image-006/README.md).
- The package build configuration and complete target build log are [`platformio-ocean-reference.ini`](platformio-ocean-reference.ini) and [`build-reference.txt`](build-reference.txt).

The earlier `reference64/` attempt is preserved but marked invalid: its `bench_begin` recorded HUD on. `install-reference-001/` is marked aborted before transfer after a local harness indexing mistake. Neither is counted. The subsequent paired capture uses an atomic `hud 0` then `bench` UART command and passed the HUD gate.

## Rebuild reference image

With the worktree restored to the same firmware input fingerprint, run:

```powershell
python -m platformio run -c experiments/voxel-worlds-003/evidence/ocean-ab-001/platformio-ocean-reference.ini -e cyd-serial-ota-experimental-ocean-reference
python experiments/voxel-worlds-003/serial-ota-prototype/package_candidate.py --build-dir .pio/build/cyd-serial-ota-experimental-ocean-reference --output experiments/voxel-worlds-003/serial-ota-prototype/candidate-ocean-reference-002
```

Then copy the installer/capture scripts to fresh evidence directory names and update their package/app hashes. Only COM28 may be opened for this mission; the resident app must be running, MAC checked, and all UART handles closed between operations. No BOOT/RESET or ROM flashing was used for this A/B.
