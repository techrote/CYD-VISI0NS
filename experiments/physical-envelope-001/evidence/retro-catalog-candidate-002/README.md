# Retro catalog candidate 002: transport fix for the 32-fps cohort

Ready to flash, not run on hardware. Candidate 002 adds selectable display
transports to candidate 001. **All 140 renderers are byte-identical to
candidate 001.** Only `src/retro_showcase_main.cpp` changed. The default
transport is unchanged (`legacy`, rows 4, pipe 0), so a plain BENCH140 repeats
candidate 001's protocol.

| Item | Value |
| --- | --- |
| Branch | `lab/cyd-retro-perf-016` (base: candidate-001 snapshot, source `5be6fa24`) |
| Source digest | `6ff500db40d3b4e62cc4a42cbd60146606fd905acca4945bd820a24c4563403d` (embedded in both images) |
| O3 image | `firmware-o3.bin`, 407,152 B, SHA-256 `9b9bfb77c28b168262cbb149680138cb45eeecaada358bb8e5ecd84d560ead6c`, MD5 `a9ba8d3cddd4894ce8b3be0a30887657` |
| O2 image | `firmware-o2.bin`, 407,024 B, SHA-256 `acca0c28f397ce99152b31b38a250bea0468544c6c5923599ceed3650c29b71d`, MD5 `117adb66df55c00f59afb858d9411f7c` |
| Static RAM | 29,592 B (+8 B) |
| DMA tiles | 2 × 10,240 B, sized for 16 rows. Candidate 001 used 2 × 2,560 B. 262,012 B of internal heap was free in candidate 001. |

## Diagnosis from candidate 001 (COM28 BENCH140, O3, row 4)

The run passed 104 of 140 scenes. The 18, 24, 26 and 30 fps cohorts all
passed, and the 32 fps cohort passed **0 of 36**. Its fastest p95 was
31,973 µs against a 31,250 µs limit.

Even the cheapest scenes take about 32.0 ms, which is 1.27 ms above the
30.72 ms ideal wire time for a full frame at 40 MHz. The cause is the
transport, not the kernels:

- `setup()` enables `lcd.setSwapBytes(true)`. Every `pushImageDMA` then makes
  LovyanGFX byte-swap the tile.
- The swap runs after `waitDMA()`, in growing chunks of 32 to 512 pixels.
  The CPU stays inside `pushImageDMA` until the last chunk is queued, so the
  next tile's render overlaps only about the final 115 µs of each 512 µs
  transfer.
- Each tile also resends the address window.

Fitting Luna's numbers to that model puts device render time at about
115–260 µs per 4-row tile, even for the heaviest scenes (cobalt-vectorwell and
cellular-cameos). Host profiling shows per-tile cost is flat across each
frame. With full overlap, every scene fits inside the 512 µs DMA slot. Kernel
tuning therefore cannot raise any catalog frame rate, so no kernel was
changed.

## Transport options (runtime, one image)

| Command | Effect |
| --- | --- |
| `XFER legacy` | Candidate 001 path (default). |
| `XFER direct` | After rendering, the tile is byte-swapped in place, overlapped with the previous DMA. It is then sent zero-copy as `swap565`, with one address window per tile. |
| `XFER stream` | As `direct`, but with one address window per frame. Tiles continue a single RAMWR, so no per-tile commands are sent. |
| `ROWS 4\|8\|16` | Tile height. 60, 30 or 15 DMA transfers per frame. |
| `PIPE 0\|1` | With `direct` or `stream`, the next frame's first tile renders while the previous frame's last DMA drains. Every frame is still sent in full. Every serial command first completes any frame in flight. |

The byte swap equals LovyanGFX's `rgb565 → swap565` conversion for all 65,536
values (host-checked), so LCD GRAM receives the same bytes. SNAP readbacks
must confirm this on the panel.

Expected outcome (a model, not a measurement): `stream` + `PIPE 1` should run
at about 30.8–31.1 ms per frame, with `ROWS 16` lowest. That would put the
32 fps cohort under 31,250 µs, but with only about 0.1–0.4 ms of margin. If a
configuration does not pass on the panel, report that result.

## Luna: qualification sequence (COM28 only, after the MAC check)

```powershell
python tools/flash.py --profile O3 --firmware evidence/retro-catalog-candidate-002/firmware-o3.bin --log evidence/retro-catalog-candidate-002/flash-o3.log
# 1. Same image, legacy (repeats candidate-001 protocol; establishes same-image baseline)
python tools/capture.py --profile O3 --firmware evidence/retro-catalog-candidate-002/firmware-o3.bin --output evidence/retro-catalog-candidate-002/physical-bench140-legacy-rows4-001 --timeout 2400 --commands ID SELFTEST MEM "XFER legacy" "ROWS 4" "PIPE 0" BENCH140
# 2. Transport sweep (fastest first; stop when the 32 fps cohort passes with margin)
python tools/capture.py --profile O3 --firmware evidence/retro-catalog-candidate-002/firmware-o3.bin --output evidence/retro-catalog-candidate-002/physical-bench140-stream-rows16-pipe1-001 --timeout 2400 --commands "XFER stream" "ROWS 16" "PIPE 1" BENCH140
python tools/capture.py --profile O3 --firmware evidence/retro-catalog-candidate-002/firmware-o3.bin --output evidence/retro-catalog-candidate-002/physical-bench140-stream-rows4-pipe1-001 --timeout 2400 --commands "XFER stream" "ROWS 4" "PIPE 1" BENCH140
python tools/capture.py --profile O3 --firmware evidence/retro-catalog-candidate-002/firmware-o3.bin --output evidence/retro-catalog-candidate-002/physical-bench140-direct-rows4-pipe0-001 --timeout 2400 --commands "XFER direct" "ROWS 4" "PIPE 0" BENCH140
# 3. Reports and per-scene A/B (exit 1 if any scene's p95 interval regresses > 1%)
python tools/retro_catalog_report.py evidence/retro-catalog-candidate-002/physical-bench140-legacy-rows4-001 --output evidence/retro-catalog-candidate-002/report-legacy-rows4-001
python tools/retro_catalog_report.py evidence/retro-catalog-candidate-002/physical-bench140-stream-rows16-pipe1-001 --output evidence/retro-catalog-candidate-002/report-stream-rows16-pipe1-001
python tools/compare_retro_ab.py --baseline evidence/retro-catalog-candidate-002/report-legacy-rows4-001 --candidate evidence/retro-catalog-candidate-002/report-stream-rows16-pipe1-001 --output evidence/retro-catalog-candidate-002/ab-legacy-vs-stream-rows16-pipe1
# 4. GRAM proof under the winning transport: SNAP the representative IDs and compare to native references
python tools/capture.py --profile O3 --firmware evidence/retro-catalog-candidate-002/firmware-o3.bin --output evidence/retro-catalog-candidate-002/physical-snapshots-stream-o3-001 --commands "XFER stream" "ROWS 16" "PIPE 1" "SNAP 32" "SNAP 67" "SNAP 68" "SNAP 103" "SNAP 104" "SNAP 139" "SNAP 4" "SNAP 27"
```

Acceptance:

- SELFTEST passes with 140 scenes.
- `BENCH_HEAP integrity=1` in every group.
- SNAP readbacks under the chosen transport equal the native RGB565 references
  (0 differing pixels).
- No scene regresses in the A/B.

Report the transport that passes as measured, together with its per-scene
p95 and margin. Choosing a new default transport is left to the owner after
the physical results are in.

## Host evidence

- `tools/retro_catalog_check.cpp` passes at O2 and O3 with ASan/UBSan
  (140/140 scenes).
- `tools/retro_oracle.cpp` gives exact frame hashes (12,040 rows over several
  tile splits and far ticks) and a 256-tick sweep (35,840 frames). Because
  the renderer sources are byte-identical to candidate 001, both are
  unchanged by construction.
