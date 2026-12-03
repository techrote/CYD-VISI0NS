# PFX 1x1 low-work micro-kernel candidate 002

Status: **ready for guarded physical A/B; not flashed yet**.

The candidate adds an exact one-plane/one-harmonic renderer path. It removes
layer/harmonic loop and term-averaging setup while preserving the reference
phase arithmetic, each selected blend operator, palette lookup, RGB565 output,
and native screen coordinates. The path is selected only for layers=1,
detail=1; other workloads retain the existing specialized implementation.

| Profile | Image bytes | SHA-256 | Static RAM |
| --- | ---: | --- | ---: |
| O2 | 587,520 | `5ab343762eba77eb3cb1d0da304d29616993f9c7aa0567901511b17749186b9c` | 40,936 B |
| O3 | 597,856 | `9cf57d3dd401e3621ee680fe119effbe59d5312d37f1d71f7fd7a71f0d35fefe` | 40,936 B |

The currently installed specialized-blend comparison image is
`52994501c944adfd5f9ac0341f64657d43f844b0a660efa29f3df06caf15644e`. Both target builds pass. GNU O2/O3/UBSan host
checks pass 128 tuples over five scales, 64 phase-boundary cases, 4/8/16-row
tiling, the 37x9 offset tile, and the retained physical reference frame hash
`5dae1f81`.

Next physical comparison: install O3 only after COM28 matches the mission MAC
`b8:bb:11:82:b2:24`; flash only application offset `0x10000`. On stream16/PIPE1
at 240/40 MHz, repeat sign-gated 1x1 for 5×120 frames with paired LCD GRAM
readback. The incumbent physical p95 was 33,975–33,976 µs (29.43 fps); the
candidate must preserve frame hash `b45387e9` and GRAM SHA-256
`c6c4895d79324a0c00087aaf1eaf882caa4ba2a97a4c92222cdeecdbe7a98157`. If it
reaches 30 fps, follow with product and 3x1 checks; otherwise report the exact
change and keep quality intact.

See `build-manifest.json`, `build/`, and `host-*.log` for provenance.
