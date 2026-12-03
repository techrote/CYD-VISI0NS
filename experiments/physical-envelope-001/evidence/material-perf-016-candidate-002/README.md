# Material performance candidate 002 (issue #16)

Ready to flash, not run on hardware. Candidate 002 has the same exact-output
kernels as [candidate 001](../material-perf-016-candidate-001/README.md). It
adds one opt-in transport command, `MATERIALXFER legacy|direct`. The default
is `legacy`, which matches candidate 001's behaviour, so candidate 001's whole
qualification sequence applies unchanged.

| Item | Value |
| --- | --- |
| Source digest | `671aa3ae90d0ebae0e8bf148f82e80d2a445ab7da6fdddf49063addd9e6a2d7e` (embedded in both images) |
| O3 image | `firmware-o3.bin`, 573,632 B, SHA-256 `e4a28e56b0c4d8e8e9b911ce55f35f8e428f303589a39877f98d87da8edf7174`, MD5 `9a8dc6e3c8f540332f0b67d1f56e0866` |
| O2 image | `firmware-o2.bin`, 543,280 B, SHA-256 `c28287b40611062b2e041149e1c8ebd76a358265aae24dc66a517566a599cb66`, MD5 `7011bb3ee5c01072ff33d982ab3b957c` |
| Static RAM | 123,536 B (+8 B over candidate 001) |
| Change | `src/main.cpp` only (`renderMaterialFrame`, context lines, command) |

## Why

The firmware calls `lcd.setSwapBytes(true)`, so `pushImageDMA(uint16_t*)`
makes LovyanGFX byte-swap each tile in 32–512-pixel chunks after `waitDMA()`.
The CPU stays blocked until the last chunk is queued. Raster work therefore
overlaps only the tail of each transfer, and the ~13–16 ms `submit_wait` that
every material effect shows in the baseline is mostly this blocking.

The same mechanism costs the retro catalog's 32 fps cohort its pass. That
analysis is in `lab/cyd-retro-perf-016` (retro candidate 002).

`MATERIALXFER direct` byte-swaps the tile in place right after rendering. The
swap runs before `waitDMA()`, so it overlaps the previous transfer. The tile is
then sent zero-copy as `swap565`. LCD GRAM receives the same bytes as
`legacy`: the swap was host-checked for all 65,536 values. The swap time is
counted in the `submit_wait` bucket, and `MATERIAL_FRAMES_CONTEXT` and
`BEGIN,MATERIALSTRESS` record `transfer=`.

Expected effect (a model, not a measurement): most of the ~13–16 ms
`submit_wait` should disappear from the full frame in compute-bound effects.
That is on top of candidate 001's kernel gains. Verify on the panel.

## Luna: added A/B (same image, COM28)

```powershell
python tools/capture.py --output evidence/material-perf-016-candidate-002/frames-legacy-o3-mode0-rows4-001 --firmware evidence/material-perf-016-candidate-002/firmware-o3.bin --profile O3 --commands ID SELFTEST MEM MATERIALCHECK "MATERIALXFER legacy" "MODE 0" "ROWS 4" MATERIALFRAMES
python tools/capture.py --output evidence/material-perf-016-candidate-002/frames-direct-o3-mode0-rows4-001 --firmware evidence/material-perf-016-candidate-002/firmware-o3.bin --profile O3 --commands "MATERIALXFER direct" "MODE 0" "ROWS 4" MATERIALFRAMES
python tools/material_report.py evidence/material-perf-016-candidate-002/frames-legacy-o3-mode0-rows4-001 --output evidence/material-perf-016-candidate-002/report-legacy-rows4
python tools/material_report.py evidence/material-perf-016-candidate-002/frames-direct-o3-mode0-rows4-001 --output evidence/material-perf-016-candidate-002/report-direct-rows4
python tools/compare_material_ab.py --baseline evidence/material-perf-016-candidate-002/report-legacy-rows4 --candidate evidence/material-perf-016-candidate-002/report-direct-rows4 --output evidence/material-perf-016-candidate-002/ab-legacy-vs-direct-rows4
```

Repeat with `ROWS 8` and `ROWS 16`. Larger tiles can now overlap fully, so the
earlier conclusion that row 4 is best may not hold. Under `direct`, check that
SNAP readbacks for representative effects still show 0 differing pixels
against the native references. `compare_material_ab.py` ignores the
`transfer` context field so that this A/B is accepted.
