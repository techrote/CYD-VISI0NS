# New-board source-244 baseline adapter

**Prepared offline for the new board only. No port was opened and no hardware was accessed by this preparation.**

This folder contains a bounded capture adapter for COM28 / MAC `b4:a6:4a:7a:fd:a8`, using the exact target-bound source-244 app package and the retained resident-qualification PASS receipt. The previous COM28 board remains a separate specimen; no old-board performance receipt, identity check, raw capture, or helper was edited.

## Planned capture

Three source-244 scenes were selected from different groups in the completed old-board fixed-N1 baseline. Their inherited selection explains the workload only; the old-board rates are not treated as new-board measurements.

| Scene | Preset | Palette | Default seed | Warmup | Measured samples | Fixed work |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `atlas-biomes` / Coral Labyrinth | 0 | 3 | 1096043586 | 30 | 96 | batch 1, N1 |
| `kinetic-life` / Manta Drift | 2 | 2 | 1263095372 | 30 | 96 | batch 1, N1 |
| `radiance-nebula` / Stellar Estuary | 2 | 2 | 1380009038 | 30 | 96 | batch 1, N1 |

The total is **3 cohorts / 288 timed presents**. All use native 320×240, window transport, 16-row strips, parallel render and compute enabled, CPU 240 MHz, LCD 40 MHz, no PSRAM, no HUD or damage regions, automatic horizon, parameters `(0.5, 0.5)`, and no FPS cap. The app resets the selected scene before each 30-frame warmup. With 96 fixed N1 presents, the final endpoint is app step 126.

The exact native endpoints are in [native-oracles-002](native-oracles-002/manifest.json), generated with the retained `out/pr-scenes-batch-native001/Release/visions.exe` without rebuilding source. The manifest binds the executable SHA, firmware source/tree, target package SHA and three RGB565 images. Native frame and state hashes provide software endpoint checks, not LCD GRAM readback or an optical result.

The initial native-oracle attempt stopped at an over-strict host metadata field assumption before any device access. It is preserved under [native-oracles-001](native-oracles-001/failure-001.json); completed references are isolated in `native-oracles-002`.

## Offline preparation and tests

From the repository root, the offline plan is:

```powershell
$rig = "experiments/voxel-worlds-003/evidence/new-board-baseline-20261208-001"
python -B "$rig/capture.py" plan
Push-Location $rig
python -B -m unittest -v test_capture.py
Pop-Location
```

The tests use synthetic benchmark rows plus a copied, complete four-event live status bundle from the new board's earlier `audition-001` receipt. They also check every expected timed event field and JSON type against [source244-bench-schema-001.json](source244-bench-schema-001.json), derived from the retained raw source244 UART stream. That fixture contains schema only; it explicitly transfers no old-board timing, hash, or performance values. In particular, `paused` belongs to status context and is absent from `bench_begin`. The tests do not instantiate a serial link. The source status fixture reports `strip_heap_bytes` as `[10240, 10240]`; the adapter deliberately checks resource/status scene agreement and zero UART TX buffer instead of assuming one strip-heap representation.

The current offline plan, including hashes of the capture adapter, generator, generic UART source and firmware fingerprint helper, is [offline-plan-005.json](offline-plan-005.json). Eleven offline synthetic/schema tests pass in [synthetic-tests-005.log](synthetic-tests-005.log). Oracle artifacts were generated with:

```powershell
python -B experiments/voxel-worlds-003/evidence/new-board-baseline-20261208-001/generate_oracles.py
```

That command runs only the pinned native executable. It checks the current firmware-input fingerprint and exits if the exact source-244 inputs or the executable SHA differ.

## Root-run command

Root owns COM28 and is the only authorized physical operator for this work. First ensure COM28 is not open in another host process and keep the panel untouched for the run. From the repository root, root can run the following exact bounded capture:

```powershell
$rig = "experiments/voxel-worlds-003/evidence/new-board-baseline-20261208-001"
python -B "$rig/capture.py" capture --package "experiments/voxel-worlds-003/evidence/fresh-cyd-intake-2026-12-08-001/bootstrap-source244-001/ota-app-only" --install-receipt "experiments/voxel-worlds-003/evidence/fresh-cyd-intake-2026-12-08-001/resident-qualification-001/receipt.json" --oracle-manifest "$rig/native-oracles-002/manifest.json" --port COM28 --owner-confirmation SOLE_COM28_OWNER_B4A64A7AFDA8_NO_TX_DURING_BENCH --output "$rig/capture-002"
```

`capture-002` must not already exist. The script checks the package and retained receipt first, then freezes and hashes `capture.py`, `generate_oracles.py`, the generic transport file, the package/app, retained install receipt, native executable and all native oracle files. It rechecks those bytes and mtimes, plus the firmware-input fingerprint, after the serial handle closes. Only then does it open COM28. The generic parameterized transport is used only for low-level reads/writes and its explicit DTR/RTS-low open; all identity, package, VALID-slot and workload checks are new-board-specific here.

The first serial command is a correlated `status`; any mismatch stops the attempt before configuration. Every later status must match MAC, full live source/tree marker, new-board hardware profile, source-244 OTA lineage, selected/running `VALID` slot `0x190000`, and expected scene/configuration. Each timed span accepts exactly one begin, 96 ordered samples, one end and the correlated four-event status quartet. The adapter rejects extra/noisy records, external serial commands, nonzero telemetry loss, endpoint hashes that differ from the exact native frame/state oracle, and any host TX inside a timed window. It writes a single new output directory and never retries or automatically restores prior settings.

The live firmware status protocol does not expose the running app binary SHA. Runtime identity is therefore correlated through the installed receipt's exact app SHA `a6bd72c4…d380da`, its new-board MAC, and the live source/tree plus VALID-slot status. A future capture will measure firmware software frame intervals and memory observations. It will not establish panel scanout, LCD GRAM, touch-to-photon timing, visual acceptance, or cross-board equivalence. On a successful run the app remains on the last planned scene (`radiance-nebula`, preset 2) with the fixed capture settings; there is no restoration transaction.

The first root-owned physical attempt is preserved as `capture-001`; its initial identity/configuration checks passed but it stopped before any timed cohort. The earlier adapter sent `model default`, which this firmware rejects on the voxel lineup. The revised plan omits that unsupported command and checks `status.model == "default"` after each `scene` selection, where `App::select` establishes the default model. The retained attempt is negative pre-cohort evidence and is not relabelled as a measurement.

## Guard limits

- The `--owner-confirmation` token records the operator's assertion. Windows' exclusive COM open prevents a second normal serial handle, and the raw UART audit proves this adapter itself emitted no TX between each begin and end. It cannot detect a hardware-side touch or an external electrical injector.
- The first `status` request is sent to COM28 before live identity is known. It is read-only and does not reset or write flash; a wrong responder causes immediate stop.
- Native frame/state hashes cover software state and raster output. The screen image is not sampled.
- On timeout or any integrity failure, the script closes the handle, preserves partial artifacts and makes no retry or restore attempt. Root should review the outcome and acquire a fresh read-only status before choosing any separate follow-up.
