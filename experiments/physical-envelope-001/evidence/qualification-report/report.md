# Physical envelope campaign report

Raw timings are parsed from SHA-256-verified `serial-rx.bin` captures whose receipt status is `complete`. Repetitions are pooled only within the same cohort and workload scope. The raw timing summary covers the capture analyzer scopes `KR`, `LCR`, `FR`, `FRC`, `FRB`, `FRW`, `FRI`, `COR`, `SCR`, and `PRAW`; p99 is reported only when pooled n ≥ 100.

`mode`, `rows`, `dual_gen`, and `background_sim` come from the effective `MODE` and `SCENE_CONTEXT` records within each raw `BEGIN,SCENES` block. Missing raw context remains blank; cohort labels and pre-reboot identity records are not used to infer scene settings. A cohort with SCENES blocks carrying different configurations is rejected to avoid pooling unlike workloads.

## Cohorts

| cohort | model | revision | mode | rows | dual_gen | background_sim | cpu_mhz | flash_bytes | flash_hz | psram_api_bytes | display | opt | firmware_sha256 | serial_rx_sha256 | source_digest | build |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| baseline | ESP32-D0WD-V3 | 3 | — | 16 | — | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O2 | a8ddfc09e9c28c1314c43e7c1939f914b5ca86dcc690ceb50a29b9a5f0c8f80e | 6a14cfda560d55e36e63df526236a4803fce3beb2e8ded725bcf087527a14d13 | f3d7ebbdafefc6ff1c31612ec625483adb671fd46c186c07bc7753d909e59f5a | Nov 30 2026 16:46:43 |
| wire-lcd | ESP32-D0WD-V3 | 3 | — | — | — | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O2 | 92e053178a6badd9f7ab8675d7eee21cd0ef501873eec3e7c516061693b3f567 | 051ead96e431c89d6f12bac17a84fe7d6274a9c6fa466bd2840478c9e688a8a6 | 17214d8eae3c8be7f4470439266eb27b821a8b3d7570c78d83237a811ed5b4fb | Nov 30 2026 17:03:10 |
| endurance-O2 | ESP32-D0WD-V3 | 3 | — | — | — | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O2 | 53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315 | 222a7ee3520fe679719e8ac65f3042717266006bb7b73221d76c7d6fee200986 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | Nov 30 2026 17:33:41 |
| endurance-O3 | ESP32-D0WD-V3 | 3 | — | — | — | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O3 | 7cc486fafaf64b618f4401c3b86d2607979aab838814d68a419e3d78f06a1ea0 | de876677381543518d58f5aec4089ffbbbc90149862d7246897d55d3ee10d0d1 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | Nov 30 2026 17:34:08 |
| post-endurance | ESP32-D0WD-V3 | 3 | 5 | 8 | 0 | 1 | 240 | 4194304 | 40000000 | 0 | ILI9341 | O3 | 7cc486fafaf64b618f4401c3b86d2607979aab838814d68a419e3d78f06a1ea0 | d362b71073490e28e0dfe69dc94dee23982a14c89ee0a03efcaa42012b585e2d | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | Nov 30 2026 17:34:08 |
| worker-transitions | ESP32-D0WD-V3 | 3 | — | — | — | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O3 | 7cc486fafaf64b618f4401c3b86d2607979aab838814d68a419e3d78f06a1ea0 | 5ff0fab27e5266d85a3481fe07ebc934c66f67b63a3cdf0df73833a3f286088d | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | Nov 30 2026 17:34:08 |
| worker-transitions-r1 | ESP32-D0WD-V3 | 3 | — | — | — | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O3 | 7cc486fafaf64b618f4401c3b86d2607979aab838814d68a419e3d78f06a1ea0 | f06bb210743bd8e558b90899e1fb42379ffb42f5aa2679aeca680b84a8eb71ee | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | Nov 30 2026 17:34:08 |
| worker-transitions-r2 | ESP32-D0WD-V3 | 3 | — | — | — | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O3 | 7cc486fafaf64b618f4401c3b86d2607979aab838814d68a419e3d78f06a1ea0 | 87c6ce4583ea98f6bb2e2a27472261a49d323c129f98c6551ee1f66f4bd0d418 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | Nov 30 2026 17:34:08 |
| worker-transitions-r3 | ESP32-D0WD-V3 | 3 | — | — | — | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O3 | 7cc486fafaf64b618f4401c3b86d2607979aab838814d68a419e3d78f06a1ea0 | 51c7ecba8604a860f7957b3f28bfc79b645acc9bf40a68cbc69a7ce613bb9cb8 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | Nov 30 2026 17:34:08 |

## Scene frame-call timings

| cohort | scene | strategy | mode | rows | dual_gen | background_sim | frame_n | frame_min_us | frame_median_us | frame_p95_us | frame_p99_us | frame_max_us | frame_mean_us | compute_median_us | background_median_us | submit_wait_median_us |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| baseline | cellular | 0 | — | 16 | — | — | 60 | 47888 | 47911 | 47913 | — | 47918 | 47908.183 | 16461 | — | 31411 |
| baseline | cellular | 1 | — | 16 | — | — | 60 | 44864 | 44878 | 44881 | — | 44888 | 44876.983 | 16467 | — | 28373 |
| baseline | feedback | 0 | — | 16 | — | — | 60 | 38813 | 38813 | 38813 | — | 38823 | 38813.383 | 7373 | — | 31402 |
| baseline | feedback | 1 | — | 16 | — | — | 60 | 35785 | 35785 | 35786 | — | 35808 | 35786.383 | 7376 | — | 28371 |
| baseline | interference | 0 | — | 16 | — | — | 60 | 39526 | 39527 | 39527 | — | 39535 | 39527.117 | 8091 | — | 31399 |
| baseline | interference | 1 | — | 16 | — | — | 60 | 36504 | 36504 | 36504 | — | 36504 | 36504.000 | 8085 | — | 28382 |
| baseline | plasma | 0 | — | 16 | — | — | 60 | 38562 | 38562 | 38566 | — | 38573 | 38562.517 | 7132 | — | 31398 |
| baseline | plasma | 1 | — | 16 | — | — | 60 | 35538 | 35538 | 35538 | — | 35542 | 35538.200 | 7125 | — | 28379 |
| post-endurance | cellular | 0 | 5 | 8 | 0 | 1 | 120 | 33671 | 33671 | 33671 | 33671 | 33671 | 33671.000 | 2707 | 448 | 30894 |
| post-endurance | cellular | 1 | 5 | 8 | 0 | 1 | 120 | 31043 | 31043 | 31043 | 31043 | 31043 | 31043.000 | 2707 | 447 | 28266 |
| post-endurance | feedback | 0 | 5 | 8 | 0 | 1 | 120 | 32946 | 32946 | 32948 | 32948 | 32948 | 32947.000 | 1985 | 2613 | 30895 |
| post-endurance | feedback | 1 | 5 | 8 | 0 | 1 | 120 | 31019 | 31019 | 31019 | 31019 | 31019 | 31019.000 | 1972 | 2615 | 28975 |
| post-endurance | interference | 0 | 5 | 8 | 0 | 1 | 120 | 39393 | 39393 | 39393 | 39393 | 39393 | 39393.000 | 8441 | 0 | 30889 |
| post-endurance | interference | 1 | 5 | 8 | 0 | 1 | 120 | 31219 | 31220 | 31220 | 31220 | 31220 | 31219.800 | 8451 | 0 | 22703 |
| post-endurance | plasma | 0 | 5 | 8 | 0 | 1 | 120 | 38738 | 38738 | 38738 | 38738 | 38738 | 38738.000 | 7777 | 0 | 30884 |
| post-endurance | plasma | 1 | 5 | 8 | 0 | 1 | 120 | 31192 | 31192 | 31192 | 31192 | 31192 | 31192.000 | 7785 | 0 | 23342 |

`FR` is the retained frame-call time and includes the worker join in the next-state prefetch variant. `FRC` measures main-thread generation plus initial preparation in that variant. `FRB` is the measured background-worker span per frame (zero for non-state modes); it overlaps `FR` and is not additive to `FR` or `FRC`, and a worker span is not a CPU-occupancy measurement. `FRW` is the firmware's API-submission-plus-explicit-wait interval. Exact timing boundaries, checksum work, and yield handling are build-specific; compare source identities before comparing timings. `FRI` is the firmware-reported interval between completed presents and may include scheduler yield and instrumentation according to that source revision. End-to-end FPS is calculated as 1,000,000 / mean raw `FRI` interval; it is not the reciprocal of the median. `FRW` is not pure wire time, and these records do not measure CPU occupancy.

## Inter-present intervals

| cohort | scene | strategy | mode | rows | dual_gen | background_sim | interpresent_n | interpresent_min_us | interpresent_median_us | interpresent_p95_us | interpresent_p99_us | interpresent_max_us | interpresent_mean_us | end_to_end_fps_mean_interval |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| post-endurance | cellular | 0 | 5 | 8 | 0 | 1 | 120 | 35000 | 35000 | 35000 | 35000 | 35000 | 35000.000 | 28.571 |
| post-endurance | cellular | 1 | 5 | 8 | 0 | 1 | 120 | 32000 | 32000 | 32000 | 32000 | 32000 | 32000.000 | 31.250 |
| post-endurance | feedback | 0 | 5 | 8 | 0 | 1 | 120 | 33999 | 33999 | 34001 | 34001 | 34001 | 34000.000 | 29.412 |
| post-endurance | feedback | 1 | 5 | 8 | 0 | 1 | 120 | 31999 | 32000 | 32001 | 32001 | 32001 | 32000.000 | 31.250 |
| post-endurance | interference | 0 | 5 | 8 | 0 | 1 | 120 | 40000 | 40000 | 40000 | 40000 | 40000 | 40000.000 | 25.000 |
| post-endurance | interference | 1 | 5 | 8 | 0 | 1 | 120 | 32000 | 32000 | 32000 | 32000 | 32000 | 32000.000 | 31.250 |
| post-endurance | plasma | 0 | 5 | 8 | 0 | 1 | 120 | 39996 | 40000 | 40000 | 40000 | 40004 | 40000.000 | 25.000 |
| post-endurance | plasma | 1 | 5 | 8 | 0 | 1 | 120 | 32000 | 32000 | 32000 | 32000 | 32000 | 32000.000 | 31.250 |

## Isolated kernels

| cohort | kernel | size_index | n | min_us | median_us | p95_us | p99_us | max_us | mean_us |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| baseline | blend-rgb565-4bit | 0 | 768 | 155 | 155 | 155 | 155 | 156 | 155.004 |
| baseline | blend-rgb565-4bit | 1 | 768 | 619 | 619 | 619 | 619 | 626 | 619.027 |
| baseline | cellular-byte | 0 | 768 | 796 | 796 | 798 | 799 | 807 | 796.535 |
| baseline | cellular-byte | 1 | 768 | 3175 | 3177 | 3185 | 3190 | 3194 | 3178.301 |
| baseline | cellular-packed | 0 | 768 | 1481 | 1496 | 1499 | 1500 | 1500 | 1494.926 |
| baseline | cellular-packed | 1 | 768 | 5890 | 5958 | 5964 | 5965 | 5965 | 5951.410 |
| baseline | feedback-stencil | 0 | 768 | 625 | 625 | 636 | 636 | 636 | 628.372 |
| baseline | feedback-stencil | 1 | 768 | 2491 | 2509 | 2513 | 2513 | 2513 | 2507.578 |
| baseline | interference-lut | 0 | 768 | 134 | 134 | 134 | 134 | 149 | 134.048 |
| baseline | interference-lut | 1 | 768 | 536 | 536 | 536 | 536 | 540 | 536.016 |
| baseline | oscillator-float | 0 | 768 | 109 | 109 | 127 | 128 | 129 | 114.129 |
| baseline | oscillator-float | 1 | 768 | 583 | 609 | 632 | 634 | 635 | 608.910 |
| baseline | oscillator-q15 | 0 | 768 | 11 | 11 | 11 | 11 | 19 | 11.031 |
| baseline | oscillator-q15 | 1 | 768 | 41 | 41 | 41 | 41 | 53 | 41.047 |
| baseline | palette-expand-4-interp | 0 | 768 | 329 | 329 | 329 | 329 | 336 | 329.027 |
| baseline | palette-expand-4-interp | 1 | 768 | 1319 | 1319 | 1320 | 1320 | 1320 | 1319.500 |
| baseline | palette-expand-8 | 0 | 768 | 43 | 43 | 43 | 43 | 47 | 43.016 |
| baseline | palette-expand-8 | 1 | 768 | 171 | 171 | 171 | 171 | 182 | 171.043 |
| baseline | rgb565-direct-trig | 0 | 768 | 2415 | 2841 | 2972 | 2982 | 2983 | 2822.430 |
| baseline | rgb565-direct-trig | 1 | 768 | 9753 | 11361 | 11904 | 11944 | 11949 | 11301.992 |
| baseline | rgb565-lut-q15 | 0 | 768 | 118 | 118 | 118 | 118 | 130 | 118.036 |
| baseline | rgb565-lut-q15 | 1 | 768 | 471 | 471 | 471 | 471 | 486 | 471.059 |

Kernel timings are raw `KR` samples pooled across repetitions within each cohort. `size_index` distinguishes the two firmware workload sizes; consult each capture's `KERNEL_CONTEXT` and source revision for dimensions and workload parameters.

## Single-core and dual-core rendering kernel

| cohort | mode | n | median_us | p95_us | p99_us | max_us |
| --- | --- | --- | --- | --- | --- | --- |
| baseline | dual | 144 | 1005 | 1005 | 1005 | 1005 |
| baseline | single | 144 | 1890 | 1890 | 1897 | 1901 |

`COR` is a compute-only 320×64 render comparison. The dual-core interval includes worker notification and join; it does not measure displayed-frame speedup or per-core occupancy.

## Full-frame LCD transfer sweep

| cohort | strategy | strip_rows | strip_bytes | full_frame_bytes | n | min_us | median_us | p95_us | p99_us | max_us | mean_us | effective_payload_MB_s |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| baseline | push-dma | 120 | 76800 | 153600 | 36 | 31103 | 31103 | 31147 | — | 31162 | 31106.167 | 4.938 |
| baseline | push-dma | 12 | 7680 | 153600 | 36 | 31210 | 31213 | 31258 | — | 31268 | 31215.694 | 4.921 |
| baseline | push-dma | 16 | 10240 | 153600 | 36 | 31193 | 31200 | 31247 | — | 31260 | 31202.778 | 4.923 |
| baseline | push-dma | 1 | 640 | 153600 | 36 | 31717 | 31722 | 31769 | — | 31776 | 31724.667 | 4.842 |
| baseline | push-dma | 24 | 15360 | 153600 | 36 | 31173 | 31173 | 31228 | — | 31236 | 31176.417 | 4.927 |
| baseline | push-dma | 2 | 1280 | 153600 | 36 | 31444 | 31444 | 31491 | — | 31510 | 31447.417 | 4.884 |
| baseline | push-dma | 32 | 20480 | 153600 | 36 | 31168 | 31173 | 31208 | — | 31230 | 31175.417 | 4.927 |
| baseline | push-dma | 48 | 30720 | 153600 | 36 | 31157 | 31157 | 31200 | — | 31220 | 31159.972 | 4.929 |
| baseline | push-dma | 4 | 2560 | 153600 | 36 | 31304 | 31307 | 31357 | — | 31365 | 31309.917 | 4.906 |
| baseline | push-dma | 60 | 38400 | 153600 | 36 | 31138 | 31142 | 31189 | — | 31217 | 31145.278 | 4.932 |
| baseline | push-dma | 80 | 51200 | 153600 | 36 | 31130 | 31134 | 31175 | — | 31191 | 31136.611 | 4.933 |
| baseline | push-dma | 8 | 5120 | 153600 | 36 | 31238 | 31238 | 31282 | — | 31307 | 31241.472 | 4.917 |
| baseline | push-sync | 120 | 76800 | 153600 | 36 | 31103 | 31103 | 31153 | — | 31175 | 31106.472 | 4.938 |
| baseline | push-sync | 12 | 7680 | 153600 | 36 | 31210 | 31213 | 31258 | — | 31267 | 31215.667 | 4.921 |
| baseline | push-sync | 16 | 10240 | 153600 | 36 | 31193 | 31200 | 31247 | — | 31259 | 31202.750 | 4.923 |
| baseline | push-sync | 1 | 640 | 153600 | 36 | 31716 | 31722 | 31775 | — | 31775 | 31724.778 | 4.842 |
| baseline | push-sync | 24 | 15360 | 153600 | 36 | 31173 | 31173 | 31228 | — | 31236 | 31176.417 | 4.927 |
| baseline | push-sync | 2 | 1280 | 153600 | 36 | 31444 | 31444 | 31491 | — | 31509 | 31447.389 | 4.884 |
| baseline | push-sync | 32 | 20480 | 153600 | 36 | 31169 | 31173 | 31219 | — | 31229 | 31175.722 | 4.927 |
| baseline | push-sync | 48 | 30720 | 153600 | 36 | 31158 | 31158 | 31200 | — | 31220 | 31160.889 | 4.929 |
| baseline | push-sync | 4 | 2560 | 153600 | 36 | 31304 | 31307 | 31357 | — | 31365 | 31309.917 | 4.906 |
| baseline | push-sync | 60 | 38400 | 153600 | 36 | 31138 | 31142 | 31189 | — | 31216 | 31145.250 | 4.932 |
| baseline | push-sync | 80 | 51200 | 153600 | 36 | 31130 | 31134 | 31175 | — | 31190 | 31136.583 | 4.933 |
| baseline | push-sync | 8 | 5120 | 153600 | 36 | 31238 | 31238 | 31282 | — | 31307 | 31241.472 | 4.917 |
| wire-lcd | push-dma | 120 | 76800 | 153600 | 36 | 31096 | 31103 | 31128 | — | 31129 | 31103.556 | 4.938 |
| wire-lcd | push-dma | 12 | 7680 | 153600 | 36 | 31208 | 31214 | 31242 | — | 31242 | 31215.389 | 4.921 |
| wire-lcd | push-dma | 16 | 10240 | 153600 | 36 | 31197 | 31201 | 31219 | — | 31220 | 31201.917 | 4.923 |
| wire-lcd | push-dma | 1 | 640 | 153600 | 36 | 31716 | 31722 | 31735 | — | 31747 | 31722.889 | 4.842 |
| wire-lcd | push-dma | 24 | 15360 | 153600 | 36 | 31173 | 31173 | 31200 | — | 31201 | 31174.528 | 4.927 |
| wire-lcd | push-dma | 2 | 1280 | 153600 | 36 | 31444 | 31444 | 31475 | — | 31475 | 31446.000 | 4.885 |
| wire-lcd | push-dma | 32 | 20480 | 153600 | 36 | 31171 | 31173 | 31200 | — | 31201 | 31174.472 | 4.927 |
| wire-lcd | push-dma | 48 | 30720 | 153600 | 36 | 31153 | 31158 | 31183 | — | 31184 | 31159.278 | 4.930 |
| wire-lcd | push-dma | 4 | 2560 | 153600 | 36 | 31304 | 31308 | 31345 | — | 31346 | 31309.972 | 4.906 |
| wire-lcd | push-dma | 60 | 38400 | 153600 | 36 | 31142 | 31143 | 31170 | — | 31171 | 31144.500 | 4.932 |
| wire-lcd | push-dma | 80 | 51200 | 153600 | 36 | 31129 | 31134 | 31160 | — | 31161 | 31135.333 | 4.933 |
| wire-lcd | push-dma | 8 | 5120 | 153600 | 36 | 31238 | 31243 | 31268 | — | 31269 | 31247.833 | 4.916 |
| wire-lcd | push-sync | 120 | 76800 | 153600 | 36 | 31096 | 31103 | 31125 | — | 31126 | 31102.056 | 4.939 |
| wire-lcd | push-sync | 12 | 7680 | 153600 | 36 | 31208 | 31214 | 31237 | — | 31238 | 31215.139 | 4.921 |
| wire-lcd | push-sync | 16 | 10240 | 153600 | 36 | 31201 | 31201 | 31224 | — | 31224 | 31202.333 | 4.923 |
| wire-lcd | push-sync | 1 | 640 | 153600 | 36 | 31714 | 31722 | 31739 | — | 31743 | 31722.833 | 4.842 |
| wire-lcd | push-sync | 24 | 15360 | 153600 | 36 | 31173 | 31173 | 31209 | — | 31210 | 31175.028 | 4.927 |
| wire-lcd | push-sync | 2 | 1280 | 153600 | 36 | 31444 | 31444 | 31484 | — | 31484 | 31446.528 | 4.884 |
| wire-lcd | push-sync | 32 | 20480 | 153600 | 36 | 31168 | 31173 | 31196 | — | 31197 | 31174.167 | 4.927 |
| wire-lcd | push-sync | 48 | 30720 | 153600 | 36 | 31153 | 31158 | 31179 | — | 31180 | 31159.056 | 4.930 |
| wire-lcd | push-sync | 4 | 2560 | 153600 | 36 | 31304 | 31308 | 31341 | — | 31341 | 31309.722 | 4.906 |
| wire-lcd | push-sync | 60 | 38400 | 153600 | 36 | 31142 | 31143 | 31166 | — | 31167 | 31144.278 | 4.932 |
| wire-lcd | push-sync | 80 | 51200 | 153600 | 36 | 31129 | 31134 | 31164 | — | 31165 | 31135.556 | 4.933 |
| wire-lcd | push-sync | 8 | 5120 | 153600 | 36 | 31238 | 31238 | 31273 | — | 31274 | 31247.222 | 4.916 |
| wire-lcd | wire-dma | 120 | 76800 | 153600 | 36 | 30742 | 30742 | 30785 | — | 30786 | 30744.417 | 4.996 |
| wire-lcd | wire-dma | 12 | 7680 | 153600 | 36 | 30818 | 30818 | 30868 | — | 30868 | 30820.806 | 4.984 |
| wire-lcd | wire-dma | 16 | 10240 | 153600 | 36 | 30797 | 30797 | 30840 | — | 30841 | 30799.417 | 4.987 |
| wire-lcd | wire-dma | 1 | 640 | 153600 | 36 | 31717 | 31725 | 31760 | — | 31768 | 31726.944 | 4.841 |
| wire-lcd | wire-dma | 24 | 15360 | 153600 | 36 | 30776 | 30776 | 30819 | — | 30820 | 30778.417 | 4.991 |
| wire-lcd | wire-dma | 2 | 1280 | 153600 | 36 | 31235 | 31236 | 31276 | — | 31279 | 31238.278 | 4.917 |
| wire-lcd | wire-dma | 32 | 20480 | 153600 | 36 | 30767 | 30768 | 30811 | — | 30811 | 30770.361 | 4.992 |
| wire-lcd | wire-dma | 48 | 30720 | 153600 | 36 | 30754 | 30755 | 30798 | — | 30799 | 30757.389 | 4.994 |
| wire-lcd | wire-dma | 4 | 2560 | 153600 | 36 | 30982 | 30982 | 31025 | — | 31025 | 30984.417 | 4.957 |
| wire-lcd | wire-dma | 60 | 38400 | 153600 | 36 | 30750 | 30751 | 30794 | — | 30794 | 30753.361 | 4.995 |
| wire-lcd | wire-dma | 80 | 51200 | 153600 | 36 | 30747 | 30747 | 30789 | — | 30790 | 30749.361 | 4.995 |
| wire-lcd | wire-dma | 8 | 5120 | 153600 | 36 | 30862 | 30862 | 30905 | — | 30905 | 30864.389 | 4.977 |

Each LCD sample is a full-frame call path using the listed strip height and strategy. `strip_bytes` is the bytes in one strip; `full_frame_bytes` is the reported frame payload. Effective payload MB/s is derived as full-frame bytes / mean elapsed microseconds; it includes API and completion overhead and is not a separately measured SPI wire rate.

## Partial display updates

| cohort | width | height | bytes | n | min_us | median_us | p95_us | p99_us | max_us | mean_us |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| baseline | 160 | 120 | 38400 | 40 | 7786 | 7786 | 7786 | — | 7787 | 7786.025 |
| baseline | 320 | 1 | 640 | 40 | 156 | 156 | 156 | — | 176 | 156.500 |
| baseline | 320 | 16 | 10240 | 40 | 2109 | 2109 | 2109 | — | 2113 | 2109.100 |
| baseline | 320 | 8 | 5120 | 40 | 1076 | 1076 | 1076 | — | 1076 | 1076.000 |
| baseline | 40 | 30 | 2400 | 40 | 515 | 515 | 515 | — | 522 | 515.175 |
| baseline | 80 | 60 | 9600 | 40 | 1977 | 1977 | 1977 | — | 1988 | 1977.275 |

## Hardware scroll command timing

| cohort | command | scroll_height | step_px | n | median_us | p95_us | p99_us | max_us |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| baseline | VSCRSADD | 320 | 2 | 160 | 12 | 12 | 12 | 16 |

`SCR` measures ILI9341 scroll-register command completion. It does not establish visible scroll smoothness or general panel scanout timing.

## Sustained workload checkpoints

| cohort | record | scene | frames | render_us | elapsed_s | avg_fps | stopped | free | largest | lowwater | heap_free | heap_largest | heap_lowwater | stack_free_bytes |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| baseline | STRESS | plasma | 1622 | — | 60 | 27.03 | — | 251788 | 110580 | 157128 | — | — | — | 4908 |
| baseline | STRESS | interference | 3201 | — | 120 | 26.67 | — | 251788 | 110580 | 157128 | — | — | — | 4908 |
| baseline | STRESS | cellular | 4505 | — | 180 | 25.02 | — | 246956 | 110580 | 157128 | — | — | — | 4908 |
| baseline | STRESS | plasma | 6127 | — | 240 | 25.52 | — | 251788 | 110580 | 157128 | — | — | — | 4908 |
| baseline | STRESS | interference | 7749 | — | 300 | 25.83 | — | 251788 | 110580 | 157128 | — | — | — | 4908 |
| baseline | STRESS | cellular | 9328 | — | 360 | 25.91 | — | 246956 | 110580 | 157128 | — | — | — | 4908 |
| baseline | STRESS | feedback | 10633 | — | 420 | 25.31 | — | 208524 | 110580 | 157128 | — | — | — | 4908 |
| baseline | STRESS | plasma | 12255 | — | 480 | 25.53 | — | 251788 | 110580 | 157128 | — | — | — | 4908 |
| baseline | STRESS | interference | 13877 | — | 540 | 25.69 | — | 251788 | 110580 | 157128 | — | — | — | 4908 |
| baseline | STRESS_END | — | 15450 | — | 600 | 25.75 | 0 | — | — | — | 251788 | 110580 | 157128 | — |
| endurance-O2 | STRESS | plasma | 1875 | — | 60 | 31.25 | — | 248560 | 110580 | 168380 | — | — | — | 5472 |
| endurance-O2 | STRESS | interference | 3750 | — | 120 | 31.25 | — | 248560 | 110580 | 168380 | — | — | — | 5472 |
| endurance-O2 | STRESS | cellular | 5625 | — | 180 | 31.25 | — | 243728 | 110580 | 168380 | — | — | — | 5472 |
| endurance-O2 | STRESS | plasma | 7500 | — | 240 | 31.25 | — | 248560 | 110580 | 168380 | — | — | — | 5472 |
| endurance-O2 | STRESS_END | — | 9374 | — | 300 | 31.24 | 0 | — | — | — | 248560 | 110580 | 168380 | — |
| endurance-O2 | STRESS_SCENE | plasma | 3750 | 116965914 | — | — | — | — | — | — | — | — | — | — |
| endurance-O2 | STRESS_SCENE | interference | 1875 | 58524006 | — | — | — | — | — | — | — | — | — | — |
| endurance-O2 | STRESS_SCENE | cellular | 1875 | 58181873 | — | — | — | — | — | — | — | — | — | — |
| endurance-O2 | STRESS_SCENE | feedback | 1874 | 58108178 | — | — | — | — | — | — | — | — | — | — |
| endurance-O3 | STRESS | plasma | 1875 | — | 60 | 31.25 | — | 248560 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | interference | 3750 | — | 120 | 31.25 | — | 248560 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | cellular | 5625 | — | 180 | 31.25 | — | 243728 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | plasma | 7500 | — | 240 | 31.25 | — | 248560 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | interference | 9375 | — | 300 | 31.25 | — | 248560 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | cellular | 11250 | — | 360 | 31.25 | — | 243728 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | feedback | 13125 | — | 420 | 31.25 | — | 205296 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | plasma | 15000 | — | 480 | 31.25 | — | 248560 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | interference | 16875 | — | 540 | 31.25 | — | 248560 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | cellular | 18750 | — | 600 | 31.25 | — | 243728 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | feedback | 20625 | — | 660 | 31.25 | — | 205296 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | plasma | 22500 | — | 720 | 31.25 | — | 248560 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | interference | 24375 | — | 780 | 31.25 | — | 248560 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | cellular | 26250 | — | 840 | 31.25 | — | 243728 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | feedback | 28125 | — | 900 | 31.25 | — | 205296 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | plasma | 30000 | — | 960 | 31.25 | — | 248560 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | interference | 31875 | — | 1020 | 31.25 | — | 248560 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | cellular | 33750 | — | 1080 | 31.25 | — | 243728 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | feedback | 35625 | — | 1140 | 31.25 | — | 205296 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | plasma | 37500 | — | 1200 | 31.25 | — | 248560 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | interference | 39375 | — | 1260 | 31.25 | — | 248560 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | cellular | 41250 | — | 1320 | 31.25 | — | 243728 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | feedback | 43125 | — | 1380 | 31.25 | — | 205296 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | plasma | 45000 | — | 1440 | 31.25 | — | 248560 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | interference | 46875 | — | 1500 | 31.25 | — | 248560 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | cellular | 48750 | — | 1560 | 31.25 | — | 243728 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | feedback | 50625 | — | 1620 | 31.25 | — | 205296 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | plasma | 52500 | — | 1680 | 31.25 | — | 248560 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS | interference | 54375 | — | 1740 | 31.25 | — | 248560 | 110580 | 168380 | — | — | — | 5456 |
| endurance-O3 | STRESS_END | — | 56238 | — | 1800 | 31.24 | 0 | — | — | — | 248560 | 110580 | 168380 | — |
| endurance-O3 | STRESS_SCENE | plasma | 14998 | 467805931 | — | — | — | — | — | — | — | — | — | — |
| endurance-O3 | STRESS_SCENE | interference | 14998 | 468134732 | — | — | — | — | — | — | — | — | — | — |
| endurance-O3 | STRESS_SCENE | cellular | 13122 | 407338678 | — | — | — | — | — | — | — | — | — | — |
| endurance-O3 | STRESS_SCENE | feedback | 13120 | 406970686 | — | — | — | — | — | — | — | — | — | — |

Stress `STRESS` rows are cumulative checkpoints; `STRESS_END` is the final cumulative result. Reported heap and stack values are the values captured at those checkpoints. `STRESS_SCENE` rows preserve each scene's completed-frame count and accumulated render time when emitted.

## Memory capability and fragmentation records

Raw `HEAP`, `FRAGMENT`, `HEAP_INTEGRITY`, and `MEM_CONTEXT` records are retained in [`resources.csv`](resources.csv). These include requested capability flags and sampled free/largest/minimum values; they describe each probe window, not a general allocation guarantee.

## Timing CSV

All timing scopes and pooled raw-sample summaries are in [`timing_summary.csv`](timing_summary.csv). Specialized tables are in [`scene_frames.csv`](scene_frames.csv), [`interpresent.csv`](interpresent.csv), [`scenes.csv`](scenes.csv), [`kernels.csv`](kernels.csv), [`cores.csv`](cores.csv), [`lcd.csv`](lcd.csv), [`partial.csv`](partial.csv), [`scroll.csv`](scroll.csv), and [`stress.csv`](stress.csv). The scene comparison figure is [`scene-comparison.png`](scene-comparison.png).

## Receipt exclusions

No incomplete cohorts were supplied.

## Method limitations

This report summarizes exact serial timing samples; it does not infer CPU cycles, core utilization, display scanout timing, or physical wire occupancy. Different firmware/source identities remain separate cohort rows. Keep each receipt, raw capture, binary identity, and source digest with the report.
