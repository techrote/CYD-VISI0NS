# PFX post-reset baseline and scale sweep

**Status:** incumbent physical reference repeated successfully; the low-work
O3 candidate is still not installed. The candidate A/B remains pending a
mission-board downloader session and guarded MAC match.

## Method and board state

The board on COM28 answered the app identity query with the retained
specialized-blend O3 image: SHA-256
`52994501c944adfd5f9ac0341f64657d43f844b0a660efa29f3df06caf15644e`, sketch
MD5 `6cf85b1ae2b8f9fe61adf98b03f7ccff`. Identity reports a classic
ESP32-D0WD-V3 at 240 MHz, ILI9341 320×240 RGB565, no PSRAM, and 40 MHz LCD
write clock. Both campaigns used stream16/PIPE1. COM16 and COM27 were not
opened.

The fresh incumbent comparison used phase=0, speed=8, hue=128, scale_q8=512,
layers=1, sign-gated blend=3, detail=1. It ran five independent `PFX BENCH
120` measurements, with three warmups per measurement and native LCD GRAM
snapshots immediately before and after the cohort.

| Repeat | Render p95 (µs) | Frame interval p95 (µs) | p95 fps | Frame hash | Heap integrity |
| ---: | ---: | ---: | ---: | --- | :---: |
| 1 | 33,969 | 33,975 | 29.43 | `9ec29442` | pass |
| 2 | 33,969 | 33,976 | 29.43 | `9ec29442` | pass |
| 3 | 33,969 | 33,976 | 29.43 | `9ec29442` | pass |
| 4 | 33,969 | 33,976 | 29.43 | `9ec29442` | pass |
| 5 | 33,969 | 33,976 | 29.43 | `9ec29442` | pass |

Across the cohort, free heap was 236,236 B, largest block 110,580 B, and
minimum free heap 226,380 B. The tick-17 before/after GRAM images are byte
identical: FNV-32 `fdb1ba79`, RGB565 little-endian SHA-256
`f4229b0f9e6b812d21deea6a202499f37cc1931b8f12f3313e971653fabe6d05`. The raw
serial capture SHA-256 is
`ed9c4e66b9b79ddbe2de6dc481e24b03711aac07b07a186a0ea2efafcbd6e2f7`.

## Scale sensitivity

With every other parameter fixed at the same 1×1 sign-gated tuple, scale was
sampled from 64 through 1024 in five steps. Each setting had three independent
120-frame runs and one native LCD GRAM snapshot at tick 17.

| `scale_q8` | Interval p95 range (µs) | p95 fps | Frame hash | GRAM SHA-256 (prefix) |
| ---: | ---: | ---: | --- | --- |
| 64 | 33,975 | 29.43 | `cafe0930` | `08eacffe6fd3` |
| 304 | 33,975–33,976 | 29.43 | `99896016` | `46dc502fc25b` |
| 544 | 33,975 | 29.43 | `dc5e4b22` | `52c6e5636108` |
| 784 | 33,975–33,976 | 29.43 | `527e7ba0` | `78694286319f` |
| 1024 | 33,975 | 29.43 | `8147dc1d` | `bfa6096e8802` |

All 15/15 measured repeats pass 29 fps and heap integrity. All five image hashes
are distinct. LCD GRAM snapshots show the expected visible progression from
broad bands at scale 64 to a fine interference carrier at scale 1024, while
frame time remains within 1 µs across the entire scale range. In this tuple,
scale changes the appearance substantially without a measurable frame-cost
change at the instrument's resolution.

This fixed timing floor is consistent with a display/transport-dominated
frame. At 320×240 RGB565 and 40 MHz, the ideal wire-time lower bound is 30.72
ms/frame; measured p95 is about 33.98 ms. Reaching 30 fps requires at least
0.642 ms from the current worst baseline interval. This does not by itself
separate SPI wait from renderer and scheduling costs; the candidate A/B will
measure the effect of removing single-term loop and averaging overhead.

## Live control during animation

Without rebooting or stopping the renderer, 13 serial `PFX SET` changes were
applied across hue (0, 64, 128, 192, 255), scale (64, 512, 1024, then 544),
and speed (0, 4, 8). Every write was acknowledged and followed by a status
query reporting `active=1`. During each one-second settle, the frame tick
advanced exactly 30. `PFX SET` host round-trip times ranged from 36.297 to
37.099 ms; these include serial transport and host scheduling and are not an
isolated kernel timing.

The run ended with the renderer still active at phase=0, speed=8, hue=192,
scale_q8=544, layers=1, sign-gated blend, detail=1. Its final tick-17 LCD GRAM
readback has FNV-32 `2f909c6f` and SHA-256
`bd6b527a3185cc12f0b1f944dacb3136b6665688b97df1bc82ac10d6255967e3`; the raw
serial capture SHA-256 is
`50bffbab5a4570ac90f5d561fa33d45c957b3a0b24933cdcc3771d49c936817f`. The full
serial update sequence and response timings are retained in
[`live-modulation-post-reset-001`](live-modulation-post-reset-001/README.md).
This checks live control continuity; frame-p95 results remain those in the
separate benchmark captures above.

## Palette and hue sensitivity

At phase=0, speed=8, scale_q8=544, layers=1, sign-gated blend, detail=1,
five hue values (0, 63, 126, 189, 252) each ran three 120-frame repeats and
one tick-17 LCD GRAM capture. All 15/15 repeats pass 29 fps with heap integrity;
the interval p95 range remains 33,975–33,976 µs. The five frame hashes and
GRAM byte hashes are all distinct, confirming that each hue setting changes
the native image. Within this workload, palette offset changes no measured
frame cost at 1 µs resolution.

All captures and the per-repeat results are retained in
[`physical-hue-sweep-post-reset-001`](physical-hue-sweep-post-reset-001/README.md).

## Animation speed and phase progression

At fixed phase=0, hue=192, scale_q8=544, layers=1, sign-gated blend,
detail=1, animation speed 0, 4, and 8 each ran five 120-frame repeats and one
tick-17 GRAM capture. All 15/15 repeats pass 29 fps; p95 remains
33,975–33,976 µs. Each speed setting produces a distinct frame and GRAM hash,
with heap integrity preserved. Speed changes the animation phase and visible
pattern without a measurable frame-time change at 1 µs resolution. The
speed-0 setting is a deliberate static edge case; the final live display was
left at speed 8.

Full measurements and LCD images are in
[`physical-speed-sweep-post-reset-001`](physical-speed-sweep-post-reset-001/README.md).

## Raw evidence and captures

The post-reset baseline capture is in
[`physical-baseline-post-reset-001`](physical-baseline-post-reset-001/README.md).
The five-scale measurements and all five native LCD GRAM captures are in
[`physical-scale-sweep-post-reset-001`](physical-scale-sweep-post-reset-001/README.md).
Both directories retain raw `serial-rx.bin`, `events.jsonl`, `samples.csv`,
`results.csv`, `receipt.json`, `summary.json`, and snapshot RGB565 dumps. These
are controller-GRAM readbacks, not camera photographs.

Recheck the retained capture hashes, tuple membership, repeat counts, heap
flags, paired baseline readbacks, and distinct per-scale frame/readback hashes
from the experiment root with:

```powershell
python tools/validate_pfx_lowwork_followup.py
```

It prints the verified ranges and SHA-256 values and exits nonzero on mismatch.
The validator covers the baseline, scale, hue and speed sweeps, and live-update
capture.

The candidate must be flashed only after a no-reset bootloader probe on COM28
returns mission MAC `b8:bb:11:82:b2:24`; the approved write is the application
image at `0x10000`. The exact O3 candidate and build/source provenance are
[`retro-pfx-lowwork-002`](README.md). No candidate flash has occurred at the
time of this report.

After the captures above, a read-only direct serial status query caused the
COM28 CH340 auto-reset circuit to restart the app, clearing live PFX state and
restoring the app's default inactive tuple (3×2, product, speed 2, scale 256,
hue 0). A subsequent esptool v5.6 `default-reset` read-only chip probe returned
`Wrong boot mode detected (0x13)`. No image write was attempted. Thus, opening
COM28 can restart the app but does not enter the ROM downloader; the next
candidate install still requires holding BOOT across RESET, followed by the
mission-MAC guard.

The next guarded phase-sweep attempt sent only the read-only `ID` command and
received `ERROR,COMMAND,unknown`. The capture is retained at
[`physical-phase-sweep-post-reset-001`](physical-phase-sweep-post-reset-001/).
It is marked incomplete and contains no `PFX SET`, benchmark, or image write;
it is not included in measurement counts. Windows still enumerates COM28 as a
CH340 port, but the response is not the expected PFX application identity, so
the board's current firmware and mission MAC remain unconfirmed. Do not use
COM28 for further PFX controls or install until the bootloader MAC matches the
mission CYD.

The later guarded install attempt verified candidate O3 SHA-256
`9cf57d3dd401e3621ee680fe119effbe59d5312d37f1d71f7fd7a71f0d35fefe`, then
stopped at the no-reset chip-ID probe because COM28 returned no serial data.
The flasher did not reach the MAC check or issue `write-flash`. Its complete
output is retained in
[`flash-lowwork-002-guarded-001.log`](flash-lowwork-002-guarded-001.log).
