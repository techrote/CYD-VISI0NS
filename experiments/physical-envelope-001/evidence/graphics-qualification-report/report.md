# Physical envelope campaign report

Raw timings are parsed from SHA-256-verified `serial-rx.bin` captures whose receipt status is `complete`. Repetitions are pooled only within the same cohort and workload scope. The raw timing summary covers the capture analyzer scopes `KR`, `LCR`, `FR`, `FRC`, `FRB`, `FRW`, `FRI`, `COR`, `SCR`, and `PRAW`; p99 is reported only when pooled n ≥ 100.

`mode`, `rows`, `dual_gen`, and `background_sim` come from the effective `MODE` and `SCENE_CONTEXT` records within each raw `BEGIN,SCENES` block. Missing raw context remains blank; cohort labels and pre-reboot identity records are not used to infer scene settings. A cohort with SCENES blocks carrying different configurations is rejected to avoid pooling unlike workloads.

## Cohorts

| cohort | model | revision | mode | rows | dual_gen | background_sim | cpu_mhz | flash_bytes | flash_hz | psram_api_bytes | display | opt | firmware_sha256 | serial_rx_sha256 | source_digest | build |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| composite-o3-rows8-r0 | ESP32-D0WD-V3 | 3 | — | — | — | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O3 | cce58da2b69c78239878d17d642c7f7ef04b13bc9fa23c41f4e4d727ef78d3e3 | 562e2b73c943b078523f71e3874fc418e82d4b14541896e11506a5401badf596 | e40ff070a4a61e926d62d646dc20c5677406cb383459c3cad9bd3b693ffb6771 | Nov 30 2026 18:59:23 |
| composite-single-stress180 | ESP32-D0WD-V3 | 3 | — | — | — | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O3 | cce58da2b69c78239878d17d642c7f7ef04b13bc9fa23c41f4e4d727ef78d3e3 | 7631a7e070b0a99fc19ea26d847545fb2dbc871013efce8e6b49267b3fbc7816 | e40ff070a4a61e926d62d646dc20c5677406cb383459c3cad9bd3b693ffb6771 | Nov 30 2026 18:59:23 |
| graphics-core-smoke-o3 | ESP32-D0WD-V3 | 3 | — | — | — | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O3 | defa46cb7a1e567a10c057b9b23b79f0ee683f451e1adf880e699b713300bcdd | 5555a5d0fdbab4d6f0389ceae98215b6aab34ede5f9feaba86d4a393b6ecc693 | d136faace0b60c40c7de20b3c447ae7ef69446bde3f3b8c358dac4abe252ed0d | Nov 30 2026 19:29:18 |
| core-control-o3-m2-rows8-r0 | ESP32-D0WD-V3 | 3 | — | — | — | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O3 | defa46cb7a1e567a10c057b9b23b79f0ee683f451e1adf880e699b713300bcdd | 95c002e076b24d4509df8e6761f1c9acbe37b943a9aeb8ce6fb72b6cfdb81828 | d136faace0b60c40c7de20b3c447ae7ef69446bde3f3b8c358dac4abe252ed0d | Nov 30 2026 19:29:18 |
| core-repeat-o3-m3-rows8-r0 | ESP32-D0WD-V3 | 3 | — | — | — | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O3 | defa46cb7a1e567a10c057b9b23b79f0ee683f451e1adf880e699b713300bcdd | 4683f237e7d897d92783c7445a7345809945d07ca7df6c6c9f0b394909cf11cd | d136faace0b60c40c7de20b3c447ae7ef69446bde3f3b8c358dac4abe252ed0d | Nov 30 2026 19:29:18 |
| core-repeat-o3-m3-rows8-r1 | ESP32-D0WD-V3 | 3 | — | — | — | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O3 | defa46cb7a1e567a10c057b9b23b79f0ee683f451e1adf880e699b713300bcdd | 8c6fa8b767a7655086ea621f36e0ecad559685094f56d70d8835da6295c07136 | d136faace0b60c40c7de20b3c447ae7ef69446bde3f3b8c358dac4abe252ed0d | Nov 30 2026 19:29:18 |
| graphics-core-endurance | ESP32-D0WD-V3 | 3 | — | — | — | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O3 | defa46cb7a1e567a10c057b9b23b79f0ee683f451e1adf880e699b713300bcdd | 7e59528c1a33cbd9650d990db054fc1f1fe7640777b300b0107659644642ce55 | d136faace0b60c40c7de20b3c447ae7ef69446bde3f3b8c358dac4abe252ed0d | Nov 30 2026 19:29:18 |
| graphics-post-endurance | ESP32-D0WD-V3 | 3 | 5 | 8 | 0 | 1 | 240 | 4194304 | 40000000 | 0 | ILI9341 | O3 | defa46cb7a1e567a10c057b9b23b79f0ee683f451e1adf880e699b713300bcdd | 03632cf89a62607f22b47461d708a8c84fcc32150bc29da74a6ff62b54f37836 | d136faace0b60c40c7de20b3c447ae7ef69446bde3f3b8c358dac4abe252ed0d | Nov 30 2026 19:29:18 |

## Scene frame-call timings

| cohort | scene | strategy | mode | rows | dual_gen | background_sim | frame_n | frame_min_us | frame_median_us | frame_p95_us | frame_p99_us | frame_max_us | frame_mean_us | compute_median_us | background_median_us | submit_wait_median_us |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| graphics-post-endurance | cellular | 0 | 5 | 8 | 0 | 1 | 120 | 33660 | 33661 | 33661 | 33661 | 33661 | 33660.992 | 2705 | 453 | 30892 |
| graphics-post-endurance | cellular | 1 | 5 | 8 | 0 | 1 | 120 | 31038 | 31038 | 31038 | 31038 | 31038 | 31038.000 | 2701 | 453 | 28258 |
| graphics-post-endurance | feedback | 0 | 5 | 8 | 0 | 1 | 120 | 32935 | 32935 | 32937 | 32937 | 32937 | 32935.642 | 1980 | 2619 | 30891 |
| graphics-post-endurance | feedback | 1 | 5 | 8 | 0 | 1 | 120 | 31008 | 31008 | 31008 | 31008 | 31008 | 31008.000 | 1971 | 2620 | 28968 |
| graphics-post-endurance | interference | 0 | 5 | 8 | 0 | 1 | 120 | 39394 | 39394 | 39394 | 39394 | 39394 | 39394.000 | 8435 | 0 | 30899 |
| graphics-post-endurance | interference | 1 | 5 | 8 | 0 | 1 | 120 | 31220 | 31220 | 31220 | 31220 | 31220 | 31220.000 | 8450 | 0 | 22705 |
| graphics-post-endurance | plasma | 0 | 5 | 8 | 0 | 1 | 120 | 38738 | 38739 | 38739 | 38739 | 38739 | 38738.992 | 7788 | 0 | 30885 |
| graphics-post-endurance | plasma | 1 | 5 | 8 | 0 | 1 | 120 | 31192 | 31192 | 31192 | 31192 | 31192 | 31192.000 | 7784 | 0 | 23342 |

`FR` is the retained frame-call time and includes the worker join in the next-state prefetch variant. `FRC` measures main-thread generation plus initial preparation in that variant. `FRB` is the measured background-worker span per frame (zero for non-state modes); it overlaps `FR` and is not additive to `FR` or `FRC`, and a worker span is not a CPU-occupancy measurement. `FRW` is the firmware's API-submission-plus-explicit-wait interval. Exact timing boundaries, checksum work, and yield handling are build-specific; compare source identities before comparing timings. `FRI` is the firmware-reported interval between completed presents and may include scheduler yield and instrumentation according to that source revision. End-to-end FPS is calculated as 1,000,000 / mean raw `FRI` interval; it is not the reciprocal of the median. `FRW` is not pure wire time, and these records do not measure CPU occupancy.

## Inter-present intervals

| cohort | scene | strategy | mode | rows | dual_gen | background_sim | interpresent_n | interpresent_min_us | interpresent_median_us | interpresent_p95_us | interpresent_p99_us | interpresent_max_us | interpresent_mean_us | end_to_end_fps_mean_interval |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| graphics-post-endurance | cellular | 0 | 5 | 8 | 0 | 1 | 120 | 34999 | 35000 | 35000 | 35000 | 35001 | 35000.000 | 28.571 |
| graphics-post-endurance | cellular | 1 | 5 | 8 | 0 | 1 | 120 | 32000 | 32000 | 32000 | 32000 | 32000 | 32000.000 | 31.250 |
| graphics-post-endurance | feedback | 0 | 5 | 8 | 0 | 1 | 120 | 33999 | 33999 | 34001 | 34001 | 34001 | 34000.000 | 29.412 |
| graphics-post-endurance | feedback | 1 | 5 | 8 | 0 | 1 | 120 | 32000 | 32000 | 32000 | 32000 | 32000 | 32000.000 | 31.250 |
| graphics-post-endurance | interference | 0 | 5 | 8 | 0 | 1 | 120 | 41000 | 41000 | 41000 | 41000 | 41000 | 41000.000 | 24.390 |
| graphics-post-endurance | interference | 1 | 5 | 8 | 0 | 1 | 120 | 32000 | 32000 | 32000 | 32000 | 32000 | 32000.000 | 31.250 |
| graphics-post-endurance | plasma | 0 | 5 | 8 | 0 | 1 | 120 | 39996 | 40000 | 40000 | 40000 | 40004 | 40000.000 | 25.000 |
| graphics-post-endurance | plasma | 1 | 5 | 8 | 0 | 1 | 120 | 31999 | 32000 | 32001 | 32001 | 32001 | 31999.992 | 31.250 |

## Isolated kernels

| cohort | kernel | size_index | n | min_us | median_us | p95_us | p99_us | max_us | mean_us |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| — | — | — | — | — | — | — | — | — | — |

Kernel timings are raw `KR` samples pooled across repetitions within each cohort. `size_index` distinguishes the two firmware workload sizes; consult each capture's `KERNEL_CONTEXT` and source revision for dimensions and workload parameters.

## Single-core and dual-core rendering kernel

| cohort | mode | n | median_us | p95_us | p99_us | max_us |
| --- | --- | --- | --- | --- | --- | --- |
| — | — | — | — | — | — | — |

`COR` is a compute-only 320×64 render comparison. The dual-core interval includes worker notification and join; it does not measure displayed-frame speedup or per-core occupancy.

## Full-frame LCD transfer sweep

| cohort | strategy | strip_rows | strip_bytes | full_frame_bytes | n | min_us | median_us | p95_us | p99_us | max_us | mean_us | effective_payload_MB_s |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| — | — | — | — | — | — | — | — | — | — | — | — | — |

Each LCD sample is a full-frame call path using the listed strip height and strategy. `strip_bytes` is the bytes in one strip; `full_frame_bytes` is the reported frame payload. Effective payload MB/s is derived as full-frame bytes / mean elapsed microseconds; it includes API and completion overhead and is not a separately measured SPI wire rate.

## Partial display updates

| cohort | width | height | bytes | n | min_us | median_us | p95_us | p99_us | max_us | mean_us |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| — | — | — | — | — | — | — | — | — | — | — |

## Hardware scroll command timing

| cohort | command | scroll_height | step_px | n | median_us | p95_us | p99_us | max_us |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| — | — | — | — | — | — | — | — | — |

`SCR` measures ILI9341 scroll-register command completion. It does not establish visible scroll smoothness or general panel scanout timing.

## Sustained workload checkpoints

| cohort | record | scene | frames | render_us | elapsed_s | avg_fps | stopped | free | largest | lowwater | heap_free | heap_largest | heap_lowwater | stack_free_bytes |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| graphics-post-endurance | STRESS | plasma | 1875 | — | 60 | 31.25 | — | 248472 | 110580 | 156916 | — | — | — | 5148 |
| graphics-post-endurance | STRESS | interference | 3750 | — | 120 | 31.25 | — | 248472 | 110580 | 156916 | — | — | — | 5148 |
| graphics-post-endurance | STRESS | cellular | 5625 | — | 180 | 31.25 | — | 243640 | 110580 | 156916 | — | — | — | 5148 |
| graphics-post-endurance | STRESS_END | — | 7499 | — | 240 | 31.24 | 0 | — | — | — | 205208 | 110580 | 156916 | — |
| graphics-post-endurance | STRESS_SCENE | plasma | 1875 | 58482172 | — | — | — | — | — | — | — | — | — | — |
| graphics-post-endurance | STRESS_SCENE | interference | 1875 | 58523211 | — | — | — | — | — | — | — | — | — | — |
| graphics-post-endurance | STRESS_SCENE | cellular | 1875 | 58183644 | — | — | — | — | — | — | — | — | — | — |
| graphics-post-endurance | STRESS_SCENE | feedback | 1874 | 58108403 | — | — | — | — | — | — | — | — | — | — |

Stress `STRESS` rows are cumulative checkpoints; `STRESS_END` is the final cumulative result. Reported heap and stack values are the values captured at those checkpoints. `STRESS_SCENE` rows preserve each scene's completed-frame count and accumulated render time when emitted.

## Memory capability and fragmentation records

Raw `HEAP`, `FRAGMENT`, `HEAP_INTEGRITY`, and `MEM_CONTEXT` records are retained in [`resources.csv`](resources.csv). These include requested capability flags and sampled free/largest/minimum values; they describe each probe window, not a general allocation guarantee.

## Timing CSV

All timing scopes and pooled raw-sample summaries are in [`timing_summary.csv`](timing_summary.csv). Specialized tables are in [`scene_frames.csv`](scene_frames.csv), [`interpresent.csv`](interpresent.csv), [`scenes.csv`](scenes.csv), [`kernels.csv`](kernels.csv), [`cores.csv`](cores.csv), [`lcd.csv`](lcd.csv), [`partial.csv`](partial.csv), [`scroll.csv`](scroll.csv), and [`stress.csv`](stress.csv). The scene comparison figure is [`scene-comparison.png`](scene-comparison.png).

## Receipt exclusions

No incomplete cohorts were supplied.

## Method limitations

This report summarizes exact serial timing samples; it does not infer CPU cycles, core utilization, display scanout timing, or physical wire occupancy. Different firmware/source identities remain separate cohort rows. Keep each receipt, raw capture, binary identity, and source digest with the report.
