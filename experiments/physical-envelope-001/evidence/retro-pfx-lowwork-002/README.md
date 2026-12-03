# PFX 1x1 low-work micro-kernel candidate 002

Status: **flashed, physically qualified at 30 fps for the 1×1, detail-1 workload, passed a ten-minute live soak, passed candidate-specific scale/hue/speed sweeps, and requalified after soak with 20/20 target passes**.

The candidate adds an exact one-plane/one-harmonic renderer path. It removes
layer/harmonic loop and term-averaging setup while preserving the reference
phase arithmetic, each selected blend operator, palette lookup, RGB565 output,
and native screen coordinates. The path is selected only for layers=1,
detail=1; other workloads retain the existing specialized implementation.

| Profile | Image bytes | SHA-256 | Static RAM |
| --- | ---: | --- | ---: |
| O2 | 587,520 | `5ab343762eba77eb3cb1d0da304d29616993f9c7aa0567901511b17749186b9c` | 40,936 B |
| O3 | 597,856 | `9cf57d3dd401e3621ee680fe119effbe59d5312d37f1d71f7fd7a71f0d35fefe` | 40,936 B |

The original specialized-blend comparison image was
`52994501c944adfd5f9ac0341f64657d43f844b0a660efa29f3df06caf15644e`. Both target builds pass. GNU O2/O3/UBSan host
checks pass 128 tuples over five scales, 64 phase-boundary cases, 4/8/16-row
tiling, the 37x9 offset tile, and the retained physical reference frame hash
`5dae1f81`.

The incumbent was requalified after reboot in
[`physical-baseline-post-reset-001`](physical-baseline-post-reset-001/README.md).
At the exact comparison tuple (phase=0, speed=8, hue=128, scale_q8=512,
layers=1, sign-gated blend=3, detail=1), five 120-frame repeats measured
33,975–33,976 µs p95 (29.43 fps). Its frame hash is `9ec29442`; paired tick-17
GRAM readbacks match at SHA-256
`f4229b0f9e6b812d21deea6a202499f37cc1931b8f12f3313e971653fabe6d05`.

COM28 was MAC-checked as the mission CYD (`b8:bb:11:82:b2:24`) before an
application-only flash at `0x10000`; esptool verified the written hash. On
stream16/PIPE1 at 240/40 MHz, the matched 5×120 comparison cohort measured
30,758 µs render p50, 30,763–30,764 µs render p95, and 30,770 µs interval p95
in all five repeats (32.49 fps). The frame hash is still `9ec29442`, and both
tick-17 LCD GRAM readbacks are byte-identical to the incumbent at SHA-256
`f4229b0f9e6b812d21deea6a202499f37cc1931b8f12f3313e971653fabe6d05`. This is
an exact-output optimization for that workload, with no image-quality loss.
The physical A/B, transport screen, layer/detail/blend sweeps and live-soak
record are in [`PHYSICAL-QUALIFICATION-002.md`](PHYSICAL-QUALIFICATION-002.md).

See `build-manifest.json`, `build/`, and `host-*.log` for provenance.
