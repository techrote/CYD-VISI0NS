# Specialized PFX blend: 3×1 and transport A/B

The exact-output O3 specialized-blend image was compared with the retained baseline on mission COM28.
- Candidate firmware SHA-256: `52994501c944adfd5f9ac0341f64657d43f844b0a660efa29f3df06caf15644e`.
- Candidate source digest: `ff769721be5a7bd2e5c350f3f1cccd66e38586874116269ab1afd4cae7dcf2d8`.
- Target: ESP32-D0WD-V3 at 240 MHz; ILI9341 write clock 40 MHz; native 320×240 RGB565.
- Every cohort: phase 0, speed 4, hue 128, scale Q8 512, three layers, detail 1; five repeats of 120 frames.
- Timing is completed frame-service time, not optical panel scanout. Candidate and baseline p95 columns show the maximum of five cohort p95s.
- The baseline comparison rows are unchanged earlier O3 captures. All candidate raw UART SHA-256 values, sample counts, control tuples, repeated frame hashes, heap checks, PNG/RGB565 hashes, and before/after panel bytes were verified.

## Blend operators at stream16/PIPE1

| Blend | Baseline p95 (ms) | Specialized p95 (ms) | Interval reduction | FPS from candidate p95 | Frame hash | LCD GRAM SHA-256 exact |
|---|---:|---:|---:|---:|---|---|
| average-sum | 66.234 | 56.538 | 14.64% | 17.69 | `b69f7bed` | `8a281f7152a53aab61d355f4ab7eaece59a9d99e34eb1c659d2e399b63117e82` |
| product | 59.473 | 58.806 | 1.12% | 17.01 | `bf7fde51` | `07d463047539b5d7870730a2a8ccb267ff8cf2a934f7a57cfe49373b673a9910` |
| absolute-difference | 64.291 | 55.898 | 13.05% | 17.89 | `87810841` | `dc35e31022edc6d07f46aa3bb13f1ead2b9262a6c20502ea8677659413aabc46` |
| sign-gated | 59.473 | 54.618 | 8.16% | 18.31 | `8659a381` | `b374d826b8e1d0b0760a1f2b3428347d2d4589cea4b66cc879884c187bb46c05` |

The specialized kernel makes all four blends meet the 16 fps interval target at 3×1. Average-sum and absolute-difference now cross from misses to passes. Each candidate before/after GRAM capture is byte-identical to its same-tuple baseline capture.

## Transport variants at sign-gated 3×1

| Transfer / rows / PIPE | Baseline p95 (ms) | Specialized p95 (ms) | Interval reduction | FPS from candidate p95 | Frame hash | LCD GRAM SHA-256 exact | Candidate RX SHA-256 |
|---|---:|---:|---:|---:|---|---|---|
| stream16-p0 | 61.529 | 56.698 | 7.85% | 17.64 | `8659a381` | `b374d826b8e1d0b0760a1f2b3428347d2d4589cea4b66cc879884c187bb46c05` | `c290080c62d9497a581cefcb679ea716d6d5bed73e1f59e642f0dfd967e34c17` |
| stream16-p1 | 59.473 | 54.618 | 8.16% | 18.31 | `8659a381` | `b374d826b8e1d0b0760a1f2b3428347d2d4589cea4b66cc879884c187bb46c05` | `5ca85fa6ab5cff77478e8b811102f5d7b4f8795acc0c526666c24b9cca269e68` |
| direct16-p1 | 59.594 | 54.660 | 8.28% | 18.29 | `8659a381` | `b374d826b8e1d0b0760a1f2b3428347d2d4589cea4b66cc879884c187bb46c05` | `5542f07de6cf709b8bf0fcf3bd5bef0bae7490642dee0f9911db3bbbaddf1191` |
| stream8-p1 | 59.526 | 54.673 | 8.15% | 18.29 | `8659a381` | `b374d826b8e1d0b0760a1f2b3428347d2d4589cea4b66cc879884c187bb46c05` | `cbc4d5ace3ccd468ed50c9fb79c2345f0281224721793bbad7ec05ff6e473058` |
| stream4-p1 | 59.634 | 54.783 | 8.13% | 18.25 | `8659a381` | `b374d826b8e1d0b0760a1f2b3428347d2d4589cea4b66cc879884c187bb46c05` | `757c6192688fb6a67e5f614d6541123bca681003d1067efa809cd74110a4d3b2` |
| direct4-p1 | 60.151 | 54.954 | 8.64% | 18.20 | `8659a381` | `b374d826b8e1d0b0760a1f2b3428347d2d4589cea4b66cc879884c187bb46c05` | `458cffb57072c672cc0d2f160c2cdb367ad882415a56bcd6187f5ae098536868` |
| stream4-p0 | 60.156 | 55.334 | 8.02% | 18.07 | `8659a381` | `b374d826b8e1d0b0760a1f2b3428347d2d4589cea4b66cc879884c187bb46c05` | `f7a3f2fd04220013e1b5ff83f796a43d406d80ef22347a2c5c1973710ff8aa17` |
| legacy4-p0 | 72.346 | 66.504 | 8.08% | 15.04 | `8659a381` | `b374d826b8e1d0b0760a1f2b3428347d2d4589cea4b66cc879884c187bb46c05` | `1903249802a99ffe279689ba1717ae6f2dcc009b10a5d05fc158882c92905ccb` |

The full transfer schedule remains visible in the tags: stream16, direct16, stream8, stream4, direct4, and legacy4, each with its PIPE state. PIPE0 and the legacy path retain larger transport costs; the candidate changes computation only and leaves every measured RGB565 frame unchanged.

## Reproduction

The blend cohort is reproduced with `retro_param_sweep.py` using `--sweep blend=0:3:1`, stream16/PIPE1, and `--snapshot --snapshot-before`. The eight transport cohorts are reproduced with `run-3x1-transport-matrix.ps1`; run `-PlanOnly` first to validate all settings without opening COM28.

Raw captures and PNG/RGB565 files are beside this report in `physical-ab-003/` and `physical-ab-004-specialized-signgated-*`. The candidate flash is recorded in `flash-physical-ab-003.log`.
