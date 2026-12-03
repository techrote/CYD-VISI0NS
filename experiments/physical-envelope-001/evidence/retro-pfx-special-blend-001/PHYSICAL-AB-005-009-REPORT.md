# Specialized PFX follow-up: live soak, recovery and 1×1 blends

Candidate O3 SHA-256: `52994501c944adfd5f9ac0341f64657d43f844b0a660efa29f3df06caf15644e`; source digest: `ff769721be5a7bd2e5c350f3f1cccd66e38586874116269ab1afd4cae7dcf2d8`.
The mission CYD remained on COM28; CPU and LCD clocks stayed at 240/40 MHz.
All timing is completed frame-service interval, not optical panel scanout.
The images below are LCD controller GRAM readbacks, not camera photographs.

## Ten-minute live soak at sign-gated 3×1

The PFX animation remained active for the requested 600-second preview. The complete capture lasted 693.06 seconds including setup, five post-hold 120-frame repeats, and paired LCD GRAM reads.
All five interval p95 values were 54.618 ms (18.31 fps); frame hash `8659a381` was stable.
The before/after GRAM SHA-256 `b374d826b8e1d0b0760a1f2b3428347d2d4589cea4b66cc879884c187bb46c05` equals the retained baseline readback. Heap integrity passed in all five records.

## Post-soak 1×1 product recovery

Twenty 120-frame repeats (2,400 raw timing samples) all passed 24 fps. Interval p95 ranged 36.248–36.249 ms; the slowest repeat is 27.59 fps.
The baseline maximum p95 was 38.505 ms, so the specialized image reduced this recovery interval by 5.86% with identical frame hash `91c5c6d9` and GRAM `48e78b5e292aad3482ddcd437a8bc12e8f02c41d2263b8935292ae5195478659`.

## Four blend operators at 1×1, 29 fps target

Each operator has five 120-frame repeats. The two fastest operators clear 29 fps; none clears 30 fps at this exact workload.

| Blend | p95 (ms) | fps from p95 | 29 fps | Frame hash | GRAM SHA-256 |
|---|---:|---:|:---:|---|---|
| average-sum | 35.272 | 28.35 | miss | `7cbdb465` | `0a750e895522ed867cb30ba672a3a5d04b0f50961fc92571bd060282c4190b32` |
| product | 36.249 | 27.59 | miss | `91c5c6d9` | `48e78b5e292aad3482ddcd437a8bc12e8f02c41d2263b8935292ae5195478659` |
| absolute-difference | 33.988 | 29.42 | PASS | `a2c6b651` | `7d0ba3affa894e3b6cb87973f2bb97bbe9ac285c622dd0d7319fcbc78f99a5c0` |
| sign-gated | 33.976 | 29.43 | PASS | `b45387e9` | `c6c4895d79324a0c00087aaf1eaf882caa4ba2a97a4c92222cdeecdbe7a98157` |

| Average-sum | Product |
|---|---|
| ![Average-sum native LCD GRAM](physical-ab-007-specialized-blend-modes-1x1/snapshots/cfg-0000-phase-0-speed-4-hue-128-scale_q8-512-layers-1-blend-0-detail-1.png) | ![Product native LCD GRAM](physical-ab-007-specialized-blend-modes-1x1/snapshots/cfg-0001-phase-0-speed-4-hue-128-scale_q8-512-layers-1-blend-1-detail-1.png) |

| Absolute-difference | Sign-gated |
|---|---|
| ![Absolute-difference native LCD GRAM](physical-ab-007-specialized-blend-modes-1x1/snapshots/cfg-0002-phase-0-speed-4-hue-128-scale_q8-512-layers-1-blend-2-detail-1.png) | ![Sign-gated native LCD GRAM](physical-ab-007-specialized-blend-modes-1x1/snapshots/cfg-0003-phase-0-speed-4-hue-128-scale_q8-512-layers-1-blend-3-detail-1.png) |

Absolute-difference and sign-gated reach 29.42 and 29.43 fps, respectively. Product remains the image/reference recovery mode; the blend operators have distinct stable frame hashes. All four paired before/after GRAM captures match internally. Product also matches the retained same-tuple baseline readback; other operators are not claimed as direct same-tuple physical-baseline GRAM comparisons in this cohort.

## Direct-transfer check against 30 fps

Sign-gated 1×1 stream16/PIPE1 measured 33.976 ms (29.43 fps). Direct16/PIPE1 measured 34.018 ms (29.40 fps), 42 µs slower. Both repeat sets produced the same frame hash and LCD GRAM bytes; direct16 did not reach 30 fps.

| Transfer / rows / PIPE | p95 (ms) | fps from p95 | 30 fps | Frame hash | LCD GRAM SHA-256 |
|---|---:|---:|:---:|---|---|
| stream / 16 / 1 | 33.976 | 29.43 | miss | `b45387e9` | `c6c4895d79324a0c00087aaf1eaf882caa4ba2a97a4c92222cdeecdbe7a98157` |
| direct / 16 / 1 | 34.018 | 29.40 | miss | `b45387e9` | `c6c4895d79324a0c00087aaf1eaf882caa4ba2a97a4c92222cdeecdbe7a98157` |

## Final stream16/PIPE1 requalification

After the direct-path comparison, stream16/PIPE1 was restored and repeated five times. Its p95 interval range was 33.975–33.976 ms (29.43 fps at worst); all repeats passed 29 fps. Frame hash and paired LCD GRAM SHA-256 `c6c4895d79324a0c00087aaf1eaf882caa4ba2a97a4c92222cdeecdbe7a98157` match the stream sign-gated 1×1 captures. The board was left running this setting (`live_pfx`).

## Integrity and reproduction

The validator checks O3 image and embedded source provenance, all five raw UART hashes, receipt sample counts, target flags, stable repeated frame hashes, heap integrity, and RGB565/PNG snapshot hashes. It also compares the 3×1 soak and 1×1 product captures against their same-tuple retained baseline GRAM bytes.

Raw evidence: `physical-ab-005-specialized-signgated-stream16-p1-10min-live-soak/`, `physical-ab-006-specialized-product-1x1-recovery/`, `physical-ab-007-specialized-blend-modes-1x1/`, `physical-ab-008-signgated-1x1-direct16-p1/`, and `physical-ab-009-signgated-1x1-stream16-p1-final/` under this package. The original COM28 automation was `tools/retro_param_sweep.py`; this report is regenerated with `python experiments/physical-envelope-001/tools/validate_pfx_special_blend_followup.py`.
