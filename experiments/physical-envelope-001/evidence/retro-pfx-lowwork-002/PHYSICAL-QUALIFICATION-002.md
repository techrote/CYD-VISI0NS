# PFX low-work microkernel candidate 002 — physical qualification

**State:** Candidate O3 is installed and has passed the matched 30 fps A/B,
transport screening, 1–4 layer, detail-1–4, and blend 0–3 sweeps, and a
ten-minute live soak on the mission CYD. External phase, hue, scale and speed
updates also produced four distinct native images while the renderer remained
active.

## Hardware, image and operating point

- Mission board: ESP32-D0WD-V3 rev 3.1, MAC `b8:bb:11:82:b2:24`, dual LX6
  cores, running at the verified default 240 MHz.
- Display: ILI9341, native 320×240 RGB565, 40 MHz SPI write clock; no PSRAM.
- Installed app image: O3, 597,856 bytes, SHA-256
  `9cf57d3dd401e3621ee680fe119effbe59d5312d37f1d71f7fd7a71f0d35fefe`,
  sketch MD5 `b9d170cf7fecf17751fcf267e22e40e2`.
- The image was written only at application offset `0x10000`, after a
  downloader MAC match. The write and esptool hash verification are recorded
  in [`flash-lowwork-002-guarded-002.log`](flash-lowwork-002-guarded-002.log).
- Build identity reports `idf=v4.4.7-dirty`; source archive, build outputs,
  target logs and host-equivalence logs are retained beside the image. The
  source-input archive SHA-256 is
  `85bebe3c27a53c977157ead8b94c93c535a0f878cedcaa20f9dc327def55c348`; the
  firmware-embedded source digest is
  `a5aaa771c4d3d73d1922ce9bb765d87a6a76baae639f713dd10893c0b33e0ef3`.
- COM16 and COM27 were not opened. No clock or hardware modification was
  made.

The exact optimization is selected only for `layers=1, detail=1`. It bypasses
layer/harmonic loops, term-averaging setup and per-term setup; phase arithmetic,
palette expansion, chosen blend operator, RGB565 output and screen coordinates
stay unchanged. Other tuples still use the existing general path.

## Matched physical A/B

Both images were tested at phase=0, speed=8, hue=128, scale_q8=512, layers=1,
sign-gated blend=3 and detail=1, on stream16/PIPE1. Each cohort had five
independent 120-frame runs with three warmups per run. The incumbent result is
from [`physical-baseline-post-reset-001`](physical-baseline-post-reset-001/);
the candidate result is
[`physical-ab-002`](physical-ab-002/README.md).

| Image | Render p95 (µs) | Interval p95 (µs) | p95 fps field | 30 fps | Frame hash |
| --- | ---: | ---: | ---: | :---: | --- |
| Incumbent `52994501…caf15644` | 33,968–33,969 | 33,975–33,976 | 2,943 (29.43 fps) | fail | `9ec29442` |
| Candidate `9cf57d3d…f35fefe` | 30,763–30,764 | 30,770 | 3,249 (32.49 fps) | pass, 5/5 | `9ec29442` |

The candidate saves 3,205–3,206 µs per measured interval p95 (about 9.4%) and
leaves 2,563 µs below the 33,333 µs p95 limit for 30 fps. The image hash is
unchanged. Native tick-17 LCD GRAM captures before and after the candidate
cohort are byte-identical to each other and the incumbent reference:
FNV-32 `fdb1ba79`, RGB565 little-endian SHA-256
`f4229b0f9e6b812d21deea6a202499f37cc1931b8f12f3313e971653fabe6d05`.
This is an exact-output optimization at the tested tuple, not a quality
reduction.

Candidate memory remained stable in all five runs: free heap 236,236 B,
largest block 110,580 B, minimum free heap 226,380 B, heap-integrity flag 1.
The five runs contain 600 raw timing samples. Their full serial capture SHA-256
is `c91d75e6b7768eae31cce5f6cb745f2045ee897014e5c38fcf2c032c357aa3c3`.

At 320×240 RGB565, a 40 MHz SPI stream has an ideal payload-only time of
30,720 µs per full frame. Candidate interval p95 is 30,770 µs and render p95
is 30,763–30,764 µs. These are complete service measurements, not an isolated
CPU-only kernel timer; the remaining margin is already close to the display
wire-time floor.

## Transport and pipeline screening

Same candidate image and fixed tuple; three 120-frame runs per alternative.
All modes kept frame hash `9ec29442` and heap-integrity flag 1.

| Transfer | Rows | Pipe | Interval p95 (µs) | p95 fps field | 30 fps |
| --- | ---: | ---: | ---: | ---: | :---: |
| stream | 16 | 1 | 30,770 | 3,249 | pass |
| stream | 8 | 1 | 30,813 | 3,245 | pass |
| stream | 4 | 1 | 30,893 | 3,236 | pass |
| stream | 16 | 0 | 32,080 | 3,117 | pass |
| direct | 16 | 0 | 32,121 | 3,113 | pass |
| legacy | 16 | 0 | 45,559 | 2,194 | fail |

The measured best remains stream16/PIPE1. Disabling the pipeline at 16 rows
costs 1,310 µs per interval p95 (about 4.1%); 8-row and 4-row pipelined
transfers trail by 43 µs and 123 µs. Legacy transfer is 14,789 µs slower than
stream16/PIPE1. The small row-size differences and the fixed repeat values are
within this setup's deterministic timing resolution; retain stream16/PIPE1 as
the current default and revisit only if another render kernel changes the
compute/transfer balance.

Raw captures and generated summaries:

- [`transport-screen-stream4-pipe1-001`](transport-screen-stream4-pipe1-001/README.md)
- [`transport-screen-stream8-pipe1-001`](transport-screen-stream8-pipe1-001/README.md)
- [`transport-screen-stream16-pipe0-001`](transport-screen-stream16-pipe0-001/README.md)
- [`transport-screen-direct16-pipe0-001`](transport-screen-direct16-pipe0-001/README.md)
- [`transport-screen-legacy16-pipe0-001`](transport-screen-legacy16-pipe0-001/README.md)

## Visual-complexity cost at the optimized transport

Each setting below had five 120-frame repeats on stream16/PIPE1, plus one
native LCD GRAM snapshot. Parameters not listed in each section matched the
A/B tuple. Heap integrity was 1 for every run; each parameter setting had a
distinct frame hash and LCD GRAM image.

### Layer count, detail fixed at 1

| Layers | Interval p95 (µs) | p95 fps field | 30 fps |
| ---: | ---: | ---: | :---: |
| 1 | 30,770–30,772 | 3,249 | pass, 5/5 |
| 2 | 42,693 | 2,342 | fail |
| 3 | 53,000–53,001 | 1,886 | fail |
| 4 | 63,316 | 1,579 | fail |

Capture and four native images: [`workload-screen-layers-001`](workload-screen-layers-001/README.md).

### Detail count, layers fixed at 1

| Detail | Interval p95 (µs) | p95 fps field | 30 fps |
| ---: | ---: | ---: | :---: |
| 1 | 30,770 | 3,249 | pass, 5/5 |
| 2 | 41,071 | 2,434 | fail |
| 3 | 47,527 | 2,104 | fail |
| 4 | 54,620 | 1,830 | fail |

Capture and four native images: [`workload-screen-detail-001`](workload-screen-detail-001/README.md).

### Blend operator, layers and detail fixed at 1

| Blend | Interval p95 (µs) | p95 fps field | Frame hash | 30 fps |
| ---: | ---: | ---: | --- | :---: |
| 0 | 30,771 | 3,249 | `e12a28dc` | pass, 5/5 |
| 1 | 30,769 | 3,250 | `650e8815` | pass, 5/5 |
| 2 | 30,770–30,771 | 3,249 | `921ebc2d` | pass, 5/5 |
| 3 | 30,770 | 3,249 | `9ec29442` | pass, 5/5 |

The four operators produce different images without a measurable frame-time
change at microsecond resolution. Capture and native images:
[`workload-screen-blend-001`](workload-screen-blend-001/README.md).

### Candidate-specific scale, hue and speed controls

The optimized image was also tested directly at five scales, five hue values,
and speeds 0, 4, and 8 (three 120-frame repeats at each value). All 39 repeats
passed 30 fps with heap integrity 1. Scale stayed at 30,770–30,771 µs p95,
hue at 30,770 µs, and speed at 30,770–30,771 µs. Each parameter value made a
distinct image. The candidate's five scale frame hashes exactly match the
incumbent's earlier scale sweep, which checks the fast path at the low and high
ends as well as three intermediate scales.

- [`candidate-scale-sweep-001`](candidate-scale-sweep-001/README.md): scale 64,
  304, 544, 784, 1024; 15/15 passes.
- [`candidate-hue-sweep-001`](candidate-hue-sweep-001/README.md): hue 0, 63,
  126, 189, 252; 15/15 passes.
- [`candidate-speed-sweep-001`](candidate-speed-sweep-001/README.md): speed 0,
  4, 8; 9/9 passes. Speed 0 is intentionally static; speeds 4 and 8 animate.

## Sustained live operation and external modulation

The candidate rendered continuously for 600 seconds at the one-layer,
detail-1, speed-8 setting while a live serial write changed phase from 0 to 1.
The write took 32.563 ms round-trip. The PFX task remained active before,
after, and at the end of the settle; its tick advanced by 19,504 over 600 s,
or about 32.51 fps. The final tick-17 GRAM hash was byte-identical to the
phase-0 A/B capture. The small phase step is therefore below visible
quantization at that sampled frame.

The follow-up live-control run applied larger changes with a one-second settle
after each write and took a native GRAM snapshot at each value:

| Update | Round-trip (ms) | Tick advance | Active afterward | GRAM SHA-256 prefix |
| --- | ---: | ---: | :---: | --- |
| phase = 8192 | 33.007 | 33 | yes | `ed09a3a82050` |
| hue = 240 | 32.988 | 33 | yes | `7bfe32393d2a` |
| scale_q8 = 768 | 33.801 | 33 | yes | `83102c12dd49` |
| speed = 4 | 32.438 | 33 | yes | `4af105b1989f` |

All four GRAM images are distinct and the renderer remained active after each
update. The final live tuple is phase=8192, speed=4, hue=240, scale_q8=768,
layers=1, blend=3, detail=1. Full serial evidence and readbacks are in
[`physical-live-soak-600s-001`](physical-live-soak-600s-001/README.md) and
[`candidate-live-modulation-001`](candidate-live-modulation-001/README.md).

After the soak and modulation sequence, the exact A/B tuple was restored by
serial control and requalified for 20×120 frames. All 20 repeats passed 30 fps;
render p95 was 30,763–30,764 µs, interval p95 was 30,770–30,771 µs, and frame
hash remained `9ec29442`. The paired pre/post GRAM readbacks still match the
incumbent SHA-256 exactly. Heap integrity stayed at 1 for all repeats, with
235,404 B free, 110,580 B largest block, and 225,548 B minimum free heap in
every repeat. Free and minimum heap are 832 B below the first candidate
cohort; the largest block did not change and these values remained flat across
the full post-soak cohort. The cause of this one-time allocator shift was not
isolated, so it is recorded as measured rather than attributed. Raw evidence is
in [`post-soak-requalification-001`](post-soak-requalification-001/README.md).

## Current recommendation

For a renderer that must hold at least 30 fps on this board, use the exact
one-layer/detail-1 specialization with stream16/PIPE1. Hue, scale, phase, speed
and all four blend operators retain the existing output semantics. Layer or
detail increases add visible structure but miss 30 fps at this tuple; expose
them as quality/performance controls rather than silently replacing or
downsampling the image. If more structure is needed while holding this frame
budget, add low-cost palette or temporal modulation around the one-layer path
and verify output quality separately.

## Reproduction and evidence index

The serial-driven tool checks the expected image/profile and board identity,
does not flash, opens only COM28, and writes `receipt.json`, `summary.json`,
`samples.csv`, `results.csv`, `events.jsonl`, `serial-rx.bin` and native LCD
GRAM snapshots for each capture. For example, repeat the A/B with:

```powershell
python experiments/physical-envelope-001/tools/retro_param_sweep.py `
  --firmware experiments/physical-envelope-001/evidence/retro-pfx-lowwork-002/firmware-o3.bin `
  --profile O3 --target-fps 30 `
  --output experiments/physical-envelope-001/evidence/retro-pfx-lowwork-002/physical-ab-repeat `
  --set phase=0 --set speed=8 --set hue=128 --set scale_q8=512 `
  --set layers=1 --set blend=3 --set detail=1 `
  --frames 120 --repetitions 5 --transfer stream --rows 16 --pipe 1 `
  --snapshot-before --snapshot --snapshot-tick 17 --leave-live
```

The earlier incumbent scale, hue and speed evidence remains at
[`PFX-PHYSICAL-FOLLOWUP-001.md`](PFX-PHYSICAL-FOLLOWUP-001.md). Candidate build
metadata is in [`build-manifest.json`](build-manifest.json); the app image is
[`firmware-o3.bin`](firmware-o3.bin).

Validate the retained candidate, transport, workload and soak evidence from
the experiment root with:

```powershell
python experiments/physical-envelope-001/tools/validate_pfx_lowwork_002_physical.py
```
