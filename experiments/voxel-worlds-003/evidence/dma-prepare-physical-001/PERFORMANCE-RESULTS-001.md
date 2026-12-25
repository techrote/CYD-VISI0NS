# DMA preparation: completed same-image physical comparison

**PASS: 24 ordered ABBA cohorts / 2,304 measured frames, with all final software
frame/state hashes matching the exact native references.** Moving RGB565 byte
swapping ahead of the preceding DMA wait reduced complete median frame intervals
by **2.053–3.058 ms (3.60–7.27%)** across all six tested scene/transport
configurations. P95, P99 and maximum intervals improved in every configuration
and in both matched repeats separately.

These are firmware render/submit/transfer intervals on one exact image, measured
on the mission CYD from 2026-12-05 05:54:43 to 06:02:15 UTC. They do not measure
LCD GRAM, optical cadence, tearing, perceived smoothness or contact latency.
All 2,304 samples met the 12 FPS bound; **none met the 28 FPS stretch**. Keep the
compiled default off and use explicit `prepare 1` for continued matched
auditions and longer qualification.

## Exact candidate and build evidence

| Item | Recorded value / scope |
|---|---|
| Source commit | `49c83777af2ee73328212418652139e9bf46d509` |
| Firmware input state | Clean (`source_dirty=false`) |
| Source-tree SHA-256 | `ada9e83001b8318247756673571e0166b9e292f9daa20021c9c70983f5028b86` |
| Application SHA-256 | `a367498ae8ff9e16342eb119681a10369a0ab78a28bfe078b70d154e6fb08bde` |
| Application BIN length | 778,800 B; rehashed locally and matched manifest |
| Manifest SHA-256 | `5b11ea93100643ac3f5cfd8f94b9a56760816301f78d048ce4f07874fe388c01` |
| Build environment | `cyd-serial-ota-stormglass-lmn` |
| Application / dependency optimization | O3 / O2, separately resolved in manifest |
| Platform / framework / IDF | espressif32 7.1.3 / Arduino-ESP32 `4.20017.260907+sha.dcc1105b` / IDF v4.4.7 |
| Compiler | Xtensa ESP32 GCC `8.4.0+2021r2-patch5` |
| Linked static RAM | 42,820 B of 327,680 B; not available runtime heap |
| Linked flash use | 778,429 B of 1,572,864 B; distinct from BIN length |
| OTA slot capacity | 1,572,864 B; BIN headroom 794,064 B |
| Operating settings | CPU 240 MHz; flash/LCD 40 MHz; native 320×240 RGB565; no PSRAM/overclock |
| Mission identity | COM28, MAC `b8:bb:11:82:b2:24`; live preflight matches |
| Running / selected slot | `0x190000` / `0x190000`, VALID (`image_state=2`, `state_result=0`) |
| Qualification rejection / first-frame self-test | False / PASS |
| Default preparation mode | Off; verified by completed preflight |

The [archived manifest](installed-image-001/ota-app-only/manifest.json) and BIN
are the exact candidate. The complete target build in
[`build-candidate-001.log`](build-candidate-001.log) succeeded; its SHA-256 is
`cf92b2f32fa1e75e134fc82c9a3c1db4fd7eb3e5a39284d129da06a30ff52622`.
The package's build-only HOLD label is not physical timing acceptance.

Relative to the prior l/m/n BIN (777,472 B) and linked static RAM (42,244 B),
this adds 1,328 B of BIN and 576 B of static RAM. The sample `prepare` counter
accounts for 512 B (128×uint32); other metadata/alignment is included in the
observed total delta. The scene arena remains 101,376 B and two 16-row strips
total 20,480 B. Runtime minima and stack observations are recorded below; long-duration and transition stability remain separate qualification.

## Admission/check ledger

| Gate | Current evidence | Scope |
|---|---|---|
| Complete target build and local BIN SHA/length | PASS | Exact log/package above |
| Retained installation | PASS | [Finished install receipt](install-candidate-001/receipt.json) |
| First-frame self-test | PASS | `scene-allocation,lcd-frame,touch-ready,serial-drain` in install receipt |
| Running/selected normal VALID image | PASS | Install final snapshot and [completed preflight](preflight-001/results.json) |
| Source/image-bound native oracles | PASS | [Fresh 21-record manifest](host-oracles-001/manifest.json); all PNG/raw hashes rechecked |
| Effective mode off and expected live hardware/source | PASS | Completed preflight, `STATUS_VERIFIED` |
| Tool raw temporal-order rejection | Offline PASS | [Eight test groups](tool-validation-002.log), including same-body raw reorder mutations |
| Complete 24-cohort hardware ABBA matrix | PASS | 2,304 samples, complete raw temporal order, zero invalid attempts |
| Mode/raw sample/configuration/native final-hash audit | PASS | `TIMING_AND_NATIVE_EVIDENCE_VALID`; all 24 native finals match |
| Runtime heap/largest block/stack comparison | RECORDED | Short-campaign observations below; no endurance claim |
| Owner motion / LCD GRAM / optical scanout | NOT RUN in this timing plan | Separate observations/captures |
| Long endurance / power-cycle stability | NOT RUN in this short matrix | Separate qualification |

Completed install receipt SHA-256:
`c1677dfa2225220fb8b42537d486487b2c2998d0f2334b4a8f96d66c30d8e0bb`.
Fresh native manifest SHA-256:
`a71dca7966fe69ef7fa3bfa176dc70e4c8945347abf277f0bb2fc054501d984b`.
Completed preflight JSON SHA-256:
`c66bb4c288b62c636f2499403fd4c6efdb3b6390faa927ed7ba4d66b04bfb335`.

The live protocol has no whole-app SHA query. Full app binding uses the locally
verified package plus retained installation verification; current UART queries
bind MAC, full source/tree and normal selected VALID slot. This boundary remains unchanged by a successful timing result.

## Change and fixed comparison

`prepare 0` keeps scalar in-place RGB565 swapping inside submission after the
preceding DMA wait. `prepare 1` swaps the free peer after native composition
and cache comparison/copy, before waiting for the other buffer. Submission
consumes matching prepared metadata and does not swap twice. The pending DMA
borrow stays immutable, final drain remains, and cleanup cancels prepared state.
No extra pixel buffer is added.

The live mode is explicit in status and `bench_begin`, persists through strip,
damage, transport and scene changes, and cannot change during a benchmark.
The image also corrects serial worker metadata. Keep the actual effective
worker values alongside the mode; no rendering, quality or clock change is
part of this experiment.

| Fixed setting | Required value |
|---|---|
| Scenes | Lantern, Amber, interleaved Breakwater |
| Preset / palettes | Preset 0; palettes 2 / 1 / 2 respectively |
| Parameters / horizon | (.5,.5) / automatic |
| CPU / LCD / flash | 240 MHz / 40 MHz / 40 MHz |
| Output / strips | Native 320×240 RGB565 / 16 rows |
| Raster / update worker | Enabled / enabled; retain actual metadata |
| HUD / cap / damage | Off / 0 / off |
| Warmup / timed frames | 30 / 96 per cohort; one fixed step per present |
| Full-frame work | 76,800 generated/transmitted pixels; 15 submissions; zero skipped tiles |
| ABBA order per scene/transport | Off repeat 0 → on repeat 0 → on repeat 1 → off repeat 1 |
| Expected samples per mode/configuration | Two cohorts, 192 timed samples |
| Complete measured matrix | 6 configurations × 4 cohorts × 96 = 2,304 timed frames |

ABBA helps expose drift within a group; it does not guarantee immunity to all
scheduling, thermal, power or workload variation. Interactive catch-up and long
routes are outside this one-step timing window. New draw-distance, palette or
quality changes would confound the intended exact-output comparison.

## Complete frame intervals

![Measured P50 frame intervals, preparation off/on](abba-001/interval-comparison.png)

The plot uses the same six audited pooled comparisons below; the 24 FPS line is a reference deadline, not a qualification claim.

Each off/on cell pools two matching 96-frame cohorts independently: **192 samples per mode per row**. Times are milliseconds; percentiles use nearest rank. Negative on−off deltas mean shorter intervals.

| Scene | Transport | P50 off / on | P95 off / on | P99 off / on | Max off / on | P50 on−off | P50 reduction |
|---|---|---:|---:|---:|---:|---:|---:|
| Lantern Gorge | window | 42.757 / 39.988 | 43.102 / 40.091 | 43.189 / 40.665 | 43.190 / 40.669 | -2.769 | 6.48% |
| Lantern Gorge | stream | 42.070 / 39.012 | 42.149 / 40.037 | 42.231 / 40.090 | 42.237 / 40.091 | -3.058 | 7.27% |
| Amber Shear | window | 57.031 / 54.978 | 58.056 / 55.092 | 58.146 / 55.151 | 58.146 / 55.151 | -2.053 | 3.60% |
| Amber Shear | stream | 56.977 / 54.861 | 57.121 / 55.119 | 57.173 / 55.232 | 57.173 / 55.236 | -2.116 | 3.71% |
| Breakwater interleaved | window | 45.106 / 42.979 | 47.078 / 44.962 | 47.175 / 45.152 | 47.177 / 45.152 | -2.127 | 4.72% |
| Breakwater interleaved | stream | 45.046 / 42.923 | 47.055 / 44.087 | 47.170 / 44.264 | 47.171 / 44.265 | -2.123 | 4.71% |

| Scene | Transport | Median FPS off / on | Average FPS off / on | Peak sample FPS off / on |
|---|---|---:|---:|---:|
| Lantern Gorge | window | 23.388 / 25.008 | 23.485 / 25.003 | 23.956 / 25.482 |
| Lantern Gorge | stream | 23.770 / 25.633 | 23.812 / 25.396 | 23.970 / 26.119 |
| Amber Shear | window | 17.534 / 18.189 | 17.458 / 18.265 | 17.609 / 18.558 |
| Amber Shear | stream | 17.551 / 18.228 | 17.621 / 18.345 | 17.891 / 18.798 |
| Breakwater interleaved | window | 22.170 / 23.267 | 21.893 / 23.194 | 22.313 / 24.146 |
| Breakwater interleaved | stream | 22.200 / 23.298 | 22.054 / 23.313 | 22.772 / 23.938 |

Median FPS is the reciprocal of interval P50. Average FPS is total sample count divided by total interval time. Peak FPS is the reciprocal of the shortest sample, not a sustained rate. Fastest sample: 26.119 FPS. Slowest interval in the full matrix: 58.146 ms (17.198 FPS equivalent). All 2,304 intervals were ≤83,333 µs; zero were ≤35,714 µs.

## Phase and resource evidence

The following P50 values are milliseconds, with 192 samples per row. Update is `sim_us`. These phase timers overlap; their medians and sums do not reconstruct a complete interval.

| Scene / transport | Prepare | Update | Raster | Compose | Prepare work | Submit | DMA wait | Present |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Lantern Gorge / window | 0 | 5.723 | 7.085 | 0.061 | 0.000 | 3.316 | 24.186 | 35.288 |
| Lantern Gorge / window | 1 | 5.739 | 7.101 | 0.061 | 2.715 | 0.636 | 21.690 | 32.877 |
| Lantern Gorge / stream | 0 | 5.726 | 6.985 | 0.061 | 0.000 | 2.675 | 24.308 | 34.672 |
| Lantern Gorge / stream | 1 | 5.729 | 6.944 | 0.065 | 2.621 | 0.091 | 21.942 | 32.375 |
| Amber Shear / window | 0 | 20.905 | 6.347 | 0.069 | 0.000 | 3.141 | 24.681 | 35.027 |
| Amber Shear / window | 1 | 20.929 | 6.380 | 0.069 | 2.704 | 0.470 | 22.138 | 32.482 |
| Amber Shear / stream | 0 | 20.912 | 6.301 | 0.069 | 0.000 | 2.679 | 24.790 | 34.531 |
| Amber Shear / stream | 1 | 20.940 | 6.281 | 0.069 | 2.617 | 0.099 | 22.362 | 32.187 |
| Breakwater interleaved / window | 0 | 9.079 | 4.748 | 0.073 | 0.000 | 3.117 | 26.193 | 34.828 |
| Breakwater interleaved / window | 1 | 9.086 | 4.753 | 0.073 | 2.694 | 0.441 | 23.652 | 32.364 |
| Breakwater interleaved / stream | 0 | 9.097 | 4.741 | 0.073 | 0.000 | 2.696 | 26.262 | 34.440 |
| Breakwater interleaved / stream | 1 | 9.104 | 4.728 | 0.077 | 2.632 | 0.104 | 23.758 | 32.070 |

With preparation enabled, stream presentation P50 was **32.070–32.375 ms**.
A native RGB565 frame contains 153,600 bytes, whose ideal payload-only wire time
at 40 MHz is **30.720 ms**. This result approaches that bound but does not reach
it: commands, driver/CPU work and completion observation still cost time.
Complete intervals also include scene update and surrounding loop work.

The scalar byte swap remains real work: enabled preparation P50 is 2.617–2.715 ms
across the six configurations. The work moved from submit into earlier
free-buffer preparation, overlapping the previous DMA borrow. Off-mode prepare
is exactly zero in every sample. Update/raster work and output were retained;
smaller submit/wait numbers alone would not establish a gain. The complete
interval reduction above is the evidence for this optimization.

The [phase detail CSV](abba-001/phase-details.csv) tabulates sample-derived
P50/P95/P99/max for all 16 retained timing fields in every configuration/mode
(192 rows). The existing [groups](abba-001/groups.csv),
[comparisons](abba-001/comparisons.csv) and [analysis JSON](abba-001/analysis.json)
remain unchanged. All 24 final software hashes match the fresh 126-step native
frame/state oracles: eight cohorts per scene. Outputs also match across modes,
transports and repeats. These are cohort-final software checks; they do not
read panel memory or prove every intermediate displayed frame.

| Supporting observation | Recorded value / scope |
|---|---|
| Minimum timed-sample free internal heap | 127,552 B, identical minimum in all 12 groups |
| Minimum timed-sample largest free block | 86,004 B, identical minimum in all groups |
| Lowest recorded lifetime heap minimum | 121,940 B; includes work outside timed windows |
| Lowest configured loop / worker stack high-water | 4,028 / 3,500 B remaining; cumulative observations, not complete call-stack costs |
| Maximum measured presentation service gap | 2,293 µs across timed samples |
| Main / worker raster / join maxima | 6,877 / 6,373 / 369 µs across timed samples |
| Transfer ownership / completion-observed maxima | 34,076 / 35,357 µs; separate overlapping observations |
| Native arena / strip buffers | 101,376 B / 20,480 B (two 16-row strips); unchanged by preparation |
| Malformed cohorts / invalid attempts / telemetry drops / intervening external commands | 0 / 0 / 0 / 0 in this capture |

The 2.293 ms service-gap bound is a timing-window pipeline service observation.
It is not the lifetime touch-poll maximum or physical contact latency.
Configured/final status has `touch_ready=true`; no contact-to-photon fixture or
touch responsiveness qualification was performed. Lifetime dropped/clamped
simulation counters include setup/transition/interactive work and are not
benchmark frame-drop counts.

## Recommendation and limits

Use explicit **`prepare 1` for continued audition** of these exact-output,
full-frame, 16-row workloads. All six pooled comparisons and all 12 matched
repeat comparisons improved P50/P95/P99/max intervals; final frame/state
equality and resource observations stayed intact. Preserve the compiled
**default off** and the same-image fallback until normal interactive timing,
longer routes, scene transitions and endurance have been qualified. This short
ABBA experiment does not justify a universal default for different strip sizes,
damage caching, other scenes or clocks.

Preparation improves utilization; it does not raise SPI bandwidth. Amber still
has substantial update work, and none of these scenes reaches 28 FPS. The
earlier simulated 2.8 ms saving remains model evidence only; the independent
physical saving here is 2.053–3.058 ms. Future exact update batching is a
separate candidate and is not part of this installed image.

The capture restored unpaused, HUD-free interleaved Breakwater preset 0 using
16-row window transport, cap 30 and preparation off. Final source/identity and
selected/running VALID slot match the installed package. The restoration
snapshot is not a sustained-playback smoothness result. Any subsequent playback
smoke is separate evidence appended by the physical operator.

## Reproduction

The [rig guide](README.md) gives fresh-oracle generation, non-reset preflight
and capture commands. The completed capture is `abba-001`; do not overwrite it.
To re-audit these raw/native artifacts offline:

```powershell
$dmaRig = "experiments/voxel-worlds-003/evidence/dma-prepare-physical-001"
$dmaPackage = "$dmaRig/installed-image-001/ota-app-only"
$dmaInstall = "$dmaRig/install-candidate-001/receipt.json"
$dmaOracle = "$dmaRig/host-oracles-001/manifest.json"
python "$dmaRig/analyze_dma.py" --capture "$dmaRig/abba-001" --package $dmaPackage --install-receipt $dmaInstall --oracle-manifest $dmaOracle
python "$dmaRig/plot_comparison.py" --capture "$dmaRig/abba-001"
python "$dmaRig/export_phase_details.py" --capture "$dmaRig/abba-001" --output "$dmaRig/phase-export-NEW.csv"
```

The analyzer deterministically rewrites its derived `analysis.json`,
`groups.csv` and `comparisons.csv`; raw UART/results remain unchanged. Preserve
these hashes before rerunning or changing any tool. A new physical capture
requires a fresh directory and the sole COM28 operator. This report was
completed from finished files; no port was opened to produce it.

The standalone [phase exporter](export_phase_details.py) reads the terminal
validated analysis and requires exact results/raw SHA-256 matches, complete
24-cohort/2,304-sample evidence, native-final acceptance and consistent stored
percentiles. It makes a derivative CSV; it does not replace the complete raw
UART/native audit. `--output` must name a fresh path; an existing file is never
overwritten. Select a new output name for each replay.

The [export validation receipt](phase-export-validation-001/validation-receipt.json)
records 192 rows reproduced **byte for byte** against the frozen CSV, six
negative gate checks and unchanged original artifact hashes. The retained
[reproduced CSV](phase-export-validation-001/reproduced-phase-details.csv) has the
same SHA-256 as `abba-001/phase-details.csv`. Mutations of analysis terminal
state, results bytes, raw bytes, capture terminal state and stored percentiles
reject; replay into an existing output preserves its bytes. All mutation
fixtures were temporary offline files; no new measurement was manufactured.

## Artifact and source hashes

All hashes are SHA-256. Firmware source commit/tree and application provenance
are in the header table. Capture-time tool hashes match the retained source;
the analysis source hash below binds the raw-order correction used here.

| Artifact | SHA-256 |
|---|---|
| [abba-001/results.json](abba-001/results.json) | `a99a28c096ce6ed6b2787bea1d7dedf4a4d02f0cba19ab3085f7270f98d81399` |
| [abba-001/uart.jsonl](abba-001/uart.jsonl) | `b8874ead26987329c4630519fa5b4ffb9af008a36e1c947960e2a8c87d67b3af` |
| [abba-001/analysis.json](abba-001/analysis.json) | `ea158bf19a87ec53b716be586345e40b56ba2b666b433f34369baf1fd0abcce9` |
| [abba-001/groups.csv](abba-001/groups.csv) | `0d57b6c4b020d95dc34f521d3cb55b442a2bca194e5fa39fd9c81cebda3129f5` |
| [abba-001/comparisons.csv](abba-001/comparisons.csv) | `a53d5649334c09849f7cf043fc566616d79b7338a761c9f4829ece351c6279cb` |
| [abba-001/phase-details.csv](abba-001/phase-details.csv) | `5674a11c8910c185a3909a9f50ffabec94a172724950445ae05482dbeb213124` |
| [installed-image-001/ota-app-only/manifest.json](installed-image-001/ota-app-only/manifest.json) | `5b11ea93100643ac3f5cfd8f94b9a56760816301f78d048ce4f07874fe388c01` |
| [install-candidate-001/receipt.json](install-candidate-001/receipt.json) | `c1677dfa2225220fb8b42537d486487b2c2998d0f2334b4a8f96d66c30d8e0bb` |
| [host-oracles-001/manifest.json](host-oracles-001/manifest.json) | `a71dca7966fe69ef7fa3bfa176dc70e4c8945347abf277f0bb2fc054501d984b` |
| [preflight-001/results.json](preflight-001/results.json) | `c66bb4c288b62c636f2499403fd4c6efdb3b6390faa927ed7ba4d66b04bfb335` |
| [capture.py](capture.py) | `ea9404ed8d71991377283ac1866e438c66dd92cb93067ba957c791ed2e6c9e9e` |
| [rig.py](rig.py) | `4cec9e281df13bc4b4a903d866d7b6d4fbca56187b2f929ccb4a6bdbef0fb6da` |
| [analyze_dma.py](analyze_dma.py) | `d606d5caeea195a17cc56070d1e0e43e145c56ca382127ec59e5711a2bda5938` |
| [tool-validation-002.log](tool-validation-002.log) | `2b3ba76383f91322d50482c34f436fc27b9ba3e341c5404131af08769dfb4874` |
| [plot_comparison.py](plot_comparison.py) | `21dc7d1edc6af0ceaaebd3c8e54ec3a45dab5186fede54bbcebb59fae06f3c16` |
| [abba-001/interval-comparison.png](abba-001/interval-comparison.png) | `125c93ca2cff0f92760079b56962385e000ba3dcf60cda8d0386b1f909219982` |
| [export_phase_details.py](export_phase_details.py) | `45fe688ed3992ff92bbe81b674d6598a2dc93bd65a74c5938039d25e04f67640` |
| [phase-export-validation-001/validation-receipt.json](phase-export-validation-001/validation-receipt.json) | `995e98e6c163c328e3e243361e2fa8dbc76ce8b596c0bc37c330d2c53d865196` |
| [phase-export-validation-001/reproduced-phase-details.csv](phase-export-validation-001/reproduced-phase-details.csv) | `5674a11c8910c185a3909a9f50ffabec94a172724950445ae05482dbeb213124` |

The optional plot command requires matplotlib. It checks the audited results/raw hashes before drawing.

Capture-time inherited sources are also retained in `results.json.tool_sha256`:

| Repository source | SHA-256 |
|---|---|
| `experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/campaign.py` | `8d82c27405ff1868d0850603c10264cd60ddcdc4fc32a4db87f5fbd7dede3b55` |
| `experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/analyze.py` | `f71c78eca7c6cadaef3daa30fa56006230a3b734f657802822fc53df8f33ea8e` |
| `experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/host-oracles-001/audit_completed.py` | `e003923140076640e08237184f41f7ba787c2d6caa45dd43628bb40d8d903482` |
| `experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/capture_scene_matrix.py` | `638a74c81ffbd32c6a725df80a2334e038b8b813f0f53af33b0775fa47d7d666` |

## Subsequent normal-playback smoke and selected audition

After the fixed-step matrix, [playback-smoke-002](playback-smoke-002/results.json)
passes all nine primary-scene/preset transitions with preparation on and a
separate final advancement check. Final interleaved Breakwater status advances
from step 57 to 209, preset 0, Tidal palette, stream, prepare1, cap30, HUD/damage
off, both workers on and automatic horizon. The sole COM28 port was closed.

Free heap/largest-block observations remain at least 127,552/86,004 B, with
loop/worker remaining-stack high-water observations 4,028/3,500 B. Input and
telemetry drop deltas are zero. Dropped simulation steps increase by **336**
and clamped time by **2,266,897 µs** during the approximately 57-second run,
including configuration/status windows. This is readiness, transition and
simulation liveness evidence; it does not establish displayed-frame FPS or
smoothness. The independent update-batching candidate targets this repeated
projection/catch-up cost and remains uninstalled.

[The first smoke failure](playback-smoke-001/results.json) is preserved as a
host logging failure. Windows rejected opening the JSON receipt after a
complete `damage 0` response; no later UART command was sent. A
[fresh non-reset source/VALID preflight](post-smoke-failure-preflight-001/results.json)
passed. The host writer now atomically publishes a complete temporary receipt,
with bounded host-I/O retries and no UART retry. Eight offline tests cover
transient recovery, permanent failure preserving prior bytes and stopping
further UART traffic. The actual OS cause remains unknown. See
[the smoke guide](PLAYBACK-SMOKE.md) and retained validation receipts.

| Subsequent artifact | SHA-256 |
|---|---|
| [playback-smoke-001/results.json](playback-smoke-001/results.json) | `6ab0f646f47746d9c582bf35d5161eae25414de49bec765139a8d3551aa4fc77` |
| [playback-smoke-001/uart.jsonl](playback-smoke-001/uart.jsonl) | `9c6caf2973000dc9462f363d0ec48a8a7b763a850716bcd591727180f856f3a4` |
| [post-smoke-failure-preflight-001/results.json](post-smoke-failure-preflight-001/results.json) | `35b74d7db1fcf30ec5b172f77c15a5eb28fcd81b8d05e2a51678425fbdb9cddc` |
| [playback-smoke-002/results.json](playback-smoke-002/results.json) | `f2055c6f169dbd7f8186b6ced7a51d742b738abd64b23f2e19997eca73b529a3` |
| [playback-smoke-002/uart.jsonl](playback-smoke-002/uart.jsonl) | `6098cd119569b7c874fc8d87cefe3d452b40a88dc76e8cdfdd3ef192c8f2f935` |
| [playback_smoke.py](playback_smoke.py) | `dd0d83e4f7f4b2af7ff1c4a888ad4138d765c93e3fec5ed74ee83edd58f72b2b` |
| [playback-tool-validation-004.log](playback-tool-validation-004.log) | `8a171e86f9326842b54a61c847f0feb686f01ed81c44bfc3d1522d6f9187a121` |
