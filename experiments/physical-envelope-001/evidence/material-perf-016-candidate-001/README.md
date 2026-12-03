# Material performance candidate 001 (issue #16)

This candidate is ready to flash. It has not run on hardware yet. Every change
is an **exact-output** optimization: each of the 26 default effects renders the
same RGB565 bytes as the baseline for every tick tested, every tile split and
the portrait viewports. No effect variant, palette, resolution or timing was
changed, and there is no reduced-quality mode.

Physical qualification on the COM28 CYD (MAC `b8:bb:11:82:b2:24`) is Luna's
job. Until Luna runs it, no physical pass is claimed.

## Identity

| Item | Value |
| --- | --- |
| Branch | `lab/cyd-materials-perf-016` |
| Baseline source | `783627e5…` (swirl candidate 002; same 26 default kernels as `53e9e7bd`) |
| Candidate source digest | `319cd3b41ee6b3f2121873a620f50dd18e216231ebc87206b0b11898a390c6f6` |
| O3 image | `firmware-o3.bin`, 573,728 B, SHA-256 `c01609008de56fc99f1e4e5f6e3ca28207ca7fa185ef52e8b6dfe8e5d9d60579`, MD5 `2103c4dd845f89308e42de63d47012d5` |
| O2 image | `firmware-o2.bin`, 542,896 B, SHA-256 `a796005aa05181f89ce48acc98a2cb6b216b67669c4111a76695c7f6d2f46f1e`, MD5 `a7b9685bf3730587da89815eebdea291` |
| Static RAM (linker) | 123,528 B, which is +344 B over the 123,184 B baseline |
| Heap on first use | +512 B (nature base-colour table) and +768 B (thermal colour/crust tables), each allocated once |
| Flash | O2 542,525 B (+7,432 B); O3 573,369 B (+12,732 B) |

Both images embed the candidate source digest. Exact inputs are in
`source-snapshot.zip`; hashes are in `build-manifest.json`.

**Memory note.** Static DRAM (`dram0_0_seg`) has only about 1 KB of headroom
left. When the byte tables were static, the link overflowed by 216 B. They are
now single heap allocations made on first use. If an allocation fails, the
code calls the original functions directly, and that fallback is also exact
(tested with `-DVLAB_FORCE_NO_LUT`).

## What changed (all exact)

| Area | Change | Why it is exact |
| --- | --- | --- |
| smoke, steam (landscape) | Field cells are computed only where the plume envelope is non-zero. Outside the spans, pixels are written as the constant background colour. Row and block terms are hoisted. | When `env == 0`, every colour term (body, core, rim, heart, soot, glint) is 0, so the pixel is `rgb565(5,9/10,17/21) = 0x0042`. Cells sampled with weight 0 are never observed. |
| nature (foam…mite) | Bilinear sampling is done once per row and grid column. Pit, flake, column, mote and stain hashes are computed once per block. Rust stain noise is computed only when needed. The base colour comes from a byte table. | The integer bilinear has a single final division, so the order is irrelevant. Hashes are pure. Vine and leg skips use proven distance bounds (comments give the proofs). |
| neon | Returns the background once the pixel is ≥10 rows from all curves. | All neon terms are 0 there, and adding an RGB triple of zeros is an identity for every RGB565 value. |
| spark | Particle parameters are computed per 8-px lane instead of per pixel. | They depend only on the lane and the tick. |
| prismatic | Warp-cell hashes are cached per row. Q8 floor uses an arithmetic shift. | The hashes are pure, and `v >> 8` equals the old floor for every int. |
| fire, lava | Bilinear is row-hoisted without the edge branch, which never fires in bounds. Ember and bubble hashes are computed per block. Colour ramps and the crust smoothstep use byte tables. | The tables are built from the same functions. |
| field builders (nature, signal, vapour, thermal, fluids, caustics) | The four lattice-corner hashes are cached per call site, either reused or shifted when the cell index steps right. | The corners are a pure function of `(ix, iy)` and the salt. Hash calls fall 44% (fire) and 60% (lava). |
| mercury | Runs its own loop, and the pin hash runs only when `b > 41000`. | The pin requires that condition. |

## Host evidence (`host-oracle/`)

- `oracle-hashes.csv` covers 1,071 frame hashes: every effect × 24 gallery
  ticks with 16-row tiles, rows 4/7/1 on a tick subset, the tick-18
  animation probe, and all 72 portrait frames. The candidate matches the
  baseline byte for byte at O2 and O3 under ASan/UBSan, both with the tables
  and with the forced fallback.
- `sweep-ticks-0-511.csv` covers 13,312 frames (every tick 0–511 × 26
  effects). Candidate and baseline are identical at O2 and O3. Separate
  64-tick sweeps at the counter wraps (29,950, 65,486, 1,048,526, 16,777,166
  and 4,294,967,200) add 8,320 more identical frames.
- All eight module checkers and the portrait checker pass at O2 and O3 with
  sanitizers.
- `host-proxy-interleaved.txt` holds x86 timings (baseline and candidate
  interleaved, minimum of 3 runs). **These are not target timings.** x86
  under-weights the Xtensa costs of 32-bit multiplies and hashes, so the
  noise-cache gains in preparation do not show there. Static Xtensa
  disassembly shows `valueNoise` is about 120 instructions with 19 `MULL`,
  and about 60% of that is the four hashes.

### Host-proxy projection (not a measurement)

The table applies the host prepare and raster ratios to the measured COM28
row-4 O3 phases (`material-vapour-fullscreen-candidate-001/material-report-o3-mode0-rows4-001`),
with submit/wait unchanged. Use it to set expectations only; Luna's A/B is
authoritative.

| Effect | Measured full frame (µs) | Projected (µs) |
| --- | ---: | ---: |
| steam | 319,753 | ~100,000 |
| smoke | 307,550 | ~99,000 |
| rust | 269,172 | ~165,000 |
| plant | 245,721 | ~107,000 |
| mite | 222,116 | ~111,000 |
| spark | 202,595 | ~121,000 |
| fungus | 197,974 | ~139,000 |
| neon | 184,354 | ~87,000 |
| lava | 162,304 | ~125,000 |
| ice / mercury | 142,812 / 130,368 | ~118,000 / ~114,000 |

Acid, water, caustics, LED, chainlink, wires and charged-metal raster code is
unchanged. Expect them to stay within noise.

**24 fps (41,667 µs).** This is not reachable with exact output. Even the
projected fastest effects remain above about 85 ms. Row-4 submit/wait alone
is about 13–16 ms, and the ideal wire time for a full frame is 30.7 ms at
40 MHz. Getting closer would need opt-in quality trade-offs, such as a
coarser field, frozen fields or fewer layers. These are listed separately in
the PR and are not implemented.

## Luna: physical qualification sequence

From `experiments/physical-envelope-001`, on COM28 only, after confirming the
MAC. The baseline is the archived swirl-002 O3 image (`3b1426f4…`) from
`lab/cyd-materials-001`. Run both images in the same session.

```powershell
# 1. Baseline cohort (flash the archived baseline O3 first)
python tools/capture.py --output evidence/material-perf-016-candidate-001/frames-baseline-o3-mode0-rows4-001 --firmware <path-to>/material-vapour-no-pan-swirl-candidate-002/firmware-o3.bin --profile O3 --commands ID SELFTEST MEM "MODE 0" "ROWS 4" MATERIALFRAMES
# 2. Flash candidate O3, then: identity, hashes, portrait, matched cohort
python tools/flash.py --profile O3 --firmware evidence/material-perf-016-candidate-001/firmware-o3.bin --log evidence/material-perf-016-candidate-001/flash-o3.log
python tools/capture.py --output evidence/material-perf-016-candidate-001/frames-candidate-o3-mode0-rows4-001 --firmware evidence/material-perf-016-candidate-001/firmware-o3.bin --profile O3 --commands ID SELFTEST MEM MATERIALCHECK MATERIALPORTRAITCHECK "MODE 0" "ROWS 4" MATERIALFRAMES
# 3. Reports and A/B (exit code 1 if any effect's full-frame median regresses > 2%)
python tools/material_report.py evidence/material-perf-016-candidate-001/frames-baseline-o3-mode0-rows4-001 --output evidence/material-perf-016-candidate-001/report-baseline-o3-rows4
python tools/material_report.py evidence/material-perf-016-candidate-001/frames-candidate-o3-mode0-rows4-001 --output evidence/material-perf-016-candidate-001/report-candidate-o3-rows4
python tools/compare_material_ab.py --baseline evidence/material-perf-016-candidate-001/report-baseline-o3-rows4 --candidate evidence/material-perf-016-candidate-001/report-candidate-o3-rows4 --output evidence/material-perf-016-candidate-001/ab-o3-rows4
# 4. LCD GRAM spot checks vs native references (all 26 at frame 17)
python tools/screenshots.py take --profile O3 --firmware evidence/material-perf-016-candidate-001/firmware-o3.bin --prefix material-perf-016 --frame 17
# 5. Row 8/16 and O2 cohorts (same commands with "ROWS 8" / "ROWS 16" / O2 image)
# 6. Endurance, then reboot checks
python tools/capture.py --output evidence/material-perf-016-candidate-001/material-stress-600-o3-mode0-rows4-001 --firmware evidence/material-perf-016-candidate-001/firmware-o3.bin --profile O3 --commands "MODE 0" "ROWS 4" "MATERIALSTRESS 600"
python tools/capture.py --output evidence/material-perf-016-candidate-001/poststress-o3-001 --firmware evidence/material-perf-016-candidate-001/firmware-o3.bin --profile O3 --commands ID SELFTEST MEM MATERIALCHECK MATERIALPORTRAITCHECK
```

Acceptance:

- MATERIALCHECK hashes equal the baseline's 26 tick-17 hashes.
- Portrait checks pass.
- LCD GRAM shows 0 differing pixels.
- `compare_material_ab.py` reports no regression beyond 2%.
- The stress run ends with `heap_ok=1`, and the largest block is unchanged
  apart from the expected first-use 512 B and 768 B allocations.
- The post-reboot checks pass.

## Reproduce host checks (WSL)

```sh
g++ -std=c++11 -O3 -fsanitize=address,undefined -fno-omit-frame-pointer \
  src/material_dispatch.cpp src/material_thermal.cpp src/material_vapour.cpp \
  src/material_fluids.cpp src/material_wires.cpp src/material_signal.cpp \
  src/material_nature.cpp src/material_caustics.cpp src/material_prismatic.cpp \
  tools/material_oracle.cpp -o /tmp/material_oracle
/tmp/material_oracle hashes | cmp - evidence/material-perf-016-candidate-001/host-oracle/oracle-hashes.csv
/tmp/material_oracle sweep 0 512 | cmp - evidence/material-perf-016-candidate-001/host-oracle/sweep-ticks-0-511.csv
```
