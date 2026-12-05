# Lightweight live horizon control — physical qualification

## Result

The horizon control is installed and running on the mission classic ESP32 CYD.
The control remains deliberately small: one optional signed row value carried
in the existing frame/render context, one no-op view-change hook, and a
scene-specific reproject callback. `horizon ROW` accepts rows 32–144;
`horizon auto` restores the active scene's own default. A view change reprojects
once, does not advance the scene, and has no per-pixel control lookup in 2D
effects. Camera/projection scenes implement the row directly; Solar Flux treats
88 as neutral aim. Screen-space effects ignore the setting.

Native qualification covered all seven scenes, their default rows, row bounds,
scene selection, paused reprojection without simulation advancement, auto
restore and 2D invariance. The full native CTest suite passed 22/22. Python
package, OTA and installation checks also passed. The target build used
`cyd-serial-ota-experimental`, Xtensa GCC 8.4 and the repo's production O2
settings. It reported 42,244/327,680 bytes static RAM (12.9%) and
615,513/1,572,864 bytes in the OTA app slot (39.1%). The packaged image is
615,872 bytes.

## Installed image and board

| Field | Qualified value |
|---|---|
| Mission port/MAC | COM28 / `b8:bb:11:82:b2:24` |
| Board/chip | ESP32-2432S028R-ILI9341 / ESP32-D0WD-V3 |
| CPU/LCD/flash | 240 MHz / 40 MHz / 4 MiB; no PSRAM |
| Source commit | `1671aa12eabf3c48362a38bd02579a01575ad5e7` |
| Full source-tree SHA-256 | `d0612da90bd64d2d2f144da8958c3413113e0fc8c99bc5b4b7aa1cd34248f396` |
| App SHA-256 | `a3423e63d0ade5f23984313d0243b6e8be78a4042b2c08162d8b7d73eabe1b6b` |
| Running/selected slot | `0x010000`, `image_state=2` (VALID) |
| Post-install free/largest heap | 132,768 / 86,004 bytes |
| Final campaign screen state | Canopy preset 0, HUD off, `horizon auto`, unpaused, cap 30, parallel and compute enabled |

The previous split32 candidate remains in the alternate slot `0x190000`.
The old reference64 app formerly at `0x010000` was replaced by this qualified
application. Only COM28 was opened; DTR and RTS were held false before opening.

The uploader verified the board MAC, app hash and full source fingerprint
before the software COMMIT. The image restarted and the read-only post-install
bundle confirmed `ready=true`, exact tree fingerprint, matching running and
selected offsets, `state_result=0`, `image_state=2`, and
`qualification_reject=false`. The explicit one-shot `ota_self_test` UART line
was not retained: the uploader closed after the COMMIT ACK, before the first
boot output was captured. The valid slot and ready status are positive
qualification evidence, but the missing raw event remains an evidence gap.

## Matched physical timing campaign

`capture_horizon_campaign.py` ran three paired comparisons on Canopy preset 0.
Each cohort contains 30 warmup frames and 96 timed frames, at native 320×240,
with 16-row strips, parallel rows and compute enabled, window transport,
HUD off and no frame cap during timing. Each pair compared the scene default
(`horizon auto`, row `-1`) with explicit row 54. The final 30 FPS cap was
restored after testing.

| Pair | Auto median / p95 / max | Row 54 median / p95 / max | Median delta | Hashes |
|---:|---:|---:|---:|---|
| 1 | 42.040 / 42.896 / 43.205 ms | 42.019 / 42.915 / 43.135 ms | −21 µs | Frame and state identical |
| 2 | 42.032 / 42.902 / 43.142 ms | 42.019 / 42.914 / 43.135 ms | −13 µs | Frame and state identical |
| 3 | 42.032 / 42.902 / 43.143 ms | 42.019 / 42.914 / 43.135 ms | −13 µs | Frame and state identical |

Across all 576 timed samples, **no interval exceeded 50 ms**, and the worst
interval was 43.205 ms (about 23.15 FPS). The measured auto/explicit median
differences were 13–21 µs, below 0.05% of the approximately 42 ms interval;
the test shows no recurring frame-time cost from keeping the override
explicit, within the resolution of this measurement. Since row 54 is Canopy's
default, both versions also produced identical software frame and state hashes.

The harness paused the scene, recorded step 169, changed the row to 32, and
returned to auto; all three paused statuses retained the same step. Native
tests prove that the reprojected software pixels/hash change at row 32 and
restore at auto without advancing state. The physical CYD has no LCD GRAM
readback path, so the physical campaign does **not** claim panel-pixel parity
or visual review. This timing result covers only Canopy preset 0; it is not a
performance qualification for all view-capable scenes or presets, nor does it
meet the separate new-scene target of over 29 FPS.

A separate no-timing command pass then exercised all seven camera/projection
scenes (`voxel`, `voxelworld`, `tidelock`, `squallglass`, `canopy`, `riftvoxel`,
`solarflux`) and the 2D `gate` scene. For each, it checked that an explicit row
54 survived scene selection, that rows 32 and 144 were accepted, and that
`horizon auto` restored the override field to `-1`. The command path passed on
all eight scenes; the 2D no-op appearance is proven by native tests only because
the LCD has no readback. The first smoke-script attempt incorrectly expected
row 54 to survive after it had explicitly sent `horizon auto`; that failed
assertion is retained in `horizon-scene-smoke-results.json`. The corrected
round-2 test sets row 54 immediately before each scene switch and passed; its
UART and result files are retained separately.

The final live status after the campaign reported 126,160 bytes free heap and
86,004 bytes largest block while Canopy state was active, 101,376 bytes scene
arena, and 20,480 bytes for the two 16-row strips. The lowest heap watermark
during the eight-scene command pass was 116,520 bytes. These live blocks
overlap runtime/benchmark accounting and should not be added to the linker
static-RAM figure. They are separate allocator observations.

## Failed and interrupted transfer evidence

The first upload log (`ota-install.log`) preserves a complete staged-image
transfer that stopped safely at the interactive confirmation because it was
launched without a usable terminal input. No COMMIT was sent. The next tracked
TTY attempt reached the prompt but its session handle was unavailable after
the tool output was lost; the local uploader process was terminated without
COMMIT. Again, the previous app was not selected away.

Two status requests sent while the resident receiver was in its 120-second
Verified confirmation state were consumed as OTA receiver bytes and refreshed
its inactivity timer. Their silent results are retained in
`preflight-after-tty-orphan-003/` and `preflight-after-timeout-004/`;
`preflight-after-expiry-005/` also records the still-silent request. After
stopping UART traffic long enough for the confirmation timer to expire, the
previous app returned and a read-only bundle passed in
`preflight-after-idle-expiry-006/`. **Do not send ordinary status commands
while the uploader is awaiting COMMIT**; let the receiver timeout without UART
traffic or use the uploader's explicit ABORT path.

The tracked retry then completed successfully; see `ota-install-002.log` and
`postinstall-preflight-007/`. The original failed/interrupted evidence remains
unmodified.

## Reproduction and evidence files

- `native-build.txt`, `native-ctest.txt`, `python-checks.txt`: host qualification.
- `target-build.txt`, `target-build-exit.txt`: Xtensa target build and memory use.
- `ota-install.log`, `ota-install-002.log`: unsuccessful safe attempt and successful install.
- `preflight-after-no-commit-002/`, `preflight-after-tty-orphan-003/`,
  `preflight-after-timeout-004/`, `preflight-after-expiry-005/`,
  `preflight-after-idle-expiry-006/`, `postinstall-preflight-007/`: serial identity/status records.
- `capture_horizon_campaign.py`: instrumented COM28 campaign; no flash operations.
- `campaign-uart.jsonl`, `campaign-results.json`: raw UART and all 576 samples.
- `analyze_horizon_campaign.py`, `campaign-summary.json`,
  `campaign-summary.csv`: reproducible analysis with matched-hash assertions.
- `capture_horizon_scene_smoke.py`, `horizon-scene-smoke-r2-uart.jsonl`,
  `horizon-scene-smoke-r2-results.json`: corrected 8-scene command/bounds pass.
- `horizon-scene-smoke-uart.jsonl`, `horizon-scene-smoke-results.json`:
  preserved first smoke attempt; its script cleared auto before the next select.
- `summarize_uart.py`: decodes retained JSONL hex UART logs for review.
- `passive_uart_after_orphan.py`, `passive-uart.*`: no-TX quiet-period probe.
- `hash_evidence.py`, `SHA256SUMS.txt`: reproducible hashes of retained evidence artifacts.

The first boot's `ota_self_test` line and direct LCD readback remain unavailable.
All recorded failures and status timeouts are retained as evidence rather than
discarded.
