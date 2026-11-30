# Physical envelope campaign report

Raw timings are parsed from SHA-256-verified `serial-rx.bin` captures whose receipt status is `complete`. Repetitions are pooled only within the same cohort and workload scope. The raw timing summary covers the capture analyzer scopes `KR`, `LCR`, `FR`, `FRC`, `FRB`, `FRW`, `FRI`, `COR`, `SCR`, and `PRAW`; p99 is reported only when pooled n ≥ 100.

`mode`, `rows`, `dual_gen`, and `background_sim` come from the effective `MODE` and `SCENE_CONTEXT` records within each raw `BEGIN,SCENES` block. Missing raw context remains blank; cohort labels and pre-reboot identity records are not used to infer scene settings. A cohort with SCENES blocks carrying different configurations is rejected to avoid pooling unlike workloads.

## Cohorts

| cohort | model | revision | mode | rows | dual_gen | background_sim | cpu_mhz | flash_bytes | flash_hz | psram_api_bytes | display | opt | firmware_sha256 | serial_rx_sha256 | source_digest | build |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| baseline | ESP32-D0WD-V3 | 3 | — | 16 | — | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O2 | a8ddfc09e9c28c1314c43e7c1939f914b5ca86dcc690ceb50a29b9a5f0c8f80e | 6a14cfda560d55e36e63df526236a4803fce3beb2e8ded725bcf087527a14d13 | f3d7ebbdafefc6ff1c31612ec625483adb671fd46c186c07bc7753d909e59f5a | Nov 30 2026 16:46:43 |
| ref-v3 | ESP32-D0WD-V3 | 3 | 0 | 16 | 0 | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O2 | 92e053178a6badd9f7ab8675d7eee21cd0ef501873eec3e7c516061693b3f567 | be315f6e8421d2cff970db2d86955e5c5a2e7d071c975e44fc1d9495900a845c | 17214d8eae3c8be7f4470439266eb27b821a8b3d7570c78d83237a811ed5b4fb | Nov 30 2026 17:03:10 |
| fast-convert-v3 | ESP32-D0WD-V3 | 3 | 1 | 16 | 0 | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O2 | 92e053178a6badd9f7ab8675d7eee21cd0ef501873eec3e7c516061693b3f567 | e5de6c03b4e8781e5a5ee93df7b48cb46da26d0a230d2e01caaf17a16e8f1266 | 17214d8eae3c8be7f4470439266eb27b821a8b3d7570c78d83237a811ed5b4fb | Nov 30 2026 17:03:10 |
| wire-v3 | ESP32-D0WD-V3 | 3 | 2 | 16 | 0 | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O2 | 92e053178a6badd9f7ab8675d7eee21cd0ef501873eec3e7c516061693b3f567 | 3fef6bf82f70a05966ae9d4f8886976cdb9c5f7d43c37fb0a4bb6deb42c358ea | 17214d8eae3c8be7f4470439266eb27b821a8b3d7570c78d83237a811ed5b4fb | Nov 30 2026 17:03:10 |
| dual-v3 | ESP32-D0WD-V3 | 3 | 3 | 16 | 1 | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O2 | 92e053178a6badd9f7ab8675d7eee21cd0ef501873eec3e7c516061693b3f567 | 080e5eb522514609b425446391f8b20dd80b048a657bb1c0a05f6152e94a6d98 | 17214d8eae3c8be7f4470439266eb27b821a8b3d7570c78d83237a811ed5b4fb | Nov 30 2026 17:03:10 |
| wire8-v3 | ESP32-D0WD-V3 | 3 | 4 | 8 | 0 | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O2 | 92e053178a6badd9f7ab8675d7eee21cd0ef501873eec3e7c516061693b3f567 | 76a309454d82677290f2876641b65a9f19f0a216e7df713c9b98cf10631b2081 | 17214d8eae3c8be7f4470439266eb27b821a8b3d7570c78d83237a811ed5b4fb | Nov 30 2026 17:03:10 |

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
| ref-v3 | cellular | 0 | 0 | 16 | 0 | — | 120 | 47890 | 47911 | 47913 | 47914 | 47914 | 47906.708 | 16461 | — | 31409 |
| ref-v3 | cellular | 1 | 0 | 16 | 0 | — | 120 | 44877 | 44879 | 44884 | 44893 | 44893 | 44880.025 | 16467 | — | 28375 |
| ref-v3 | feedback | 0 | 0 | 16 | 0 | — | 120 | 38791 | 38813 | 38813 | 38825 | 38827 | 38810.525 | 7369 | — | 31407 |
| ref-v3 | feedback | 1 | 0 | 16 | 0 | — | 120 | 35769 | 35785 | 35787 | 35799 | 35799 | 35781.008 | 7371 | — | 28371 |
| ref-v3 | interference | 0 | 0 | 16 | 0 | — | 120 | 39529 | 39530 | 39530 | 39534 | 39535 | 39529.633 | 8090 | — | 31405 |
| ref-v3 | interference | 1 | 0 | 16 | 0 | — | 120 | 36506 | 36513 | 36513 | 36513 | 36513 | 36512.875 | 8085 | — | 28391 |
| ref-v3 | plasma | 0 | 0 | 16 | 0 | — | 120 | 38561 | 38561 | 38561 | 38566 | 38573 | 38561.150 | 7129 | — | 31393 |
| ref-v3 | plasma | 1 | 0 | 16 | 0 | — | 120 | 35533 | 35540 | 35540 | 35540 | 35545 | 35539.925 | 7122 | — | 28380 |
| fast-convert-v3 | cellular | 0 | 1 | 16 | 0 | — | 120 | 42274 | 42279 | 42279 | 42279 | 42288 | 42279.008 | 10828 | — | 31400 |
| fast-convert-v3 | cellular | 1 | 1 | 16 | 0 | — | 120 | 39258 | 39258 | 39258 | 39274 | 39274 | 39258.275 | 10828 | — | 28387 |
| fast-convert-v3 | feedback | 0 | 1 | 16 | 0 | — | 120 | 41082 | 41097 | 41106 | 41106 | 41106 | 41095.008 | 9648 | — | 31408 |
| fast-convert-v3 | feedback | 1 | 1 | 16 | 0 | — | 120 | 38051 | 38081 | 38089 | 38089 | 38089 | 38076.617 | 9639 | — | 28406 |
| fast-convert-v3 | interference | 0 | 1 | 16 | 0 | — | 120 | 43727 | 43733 | 43733 | 43733 | 43741 | 43733.017 | 12292 | — | 31402 |
| fast-convert-v3 | interference | 1 | 1 | 16 | 0 | — | 120 | 40699 | 40699 | 40699 | 40706 | 40712 | 40699.225 | 12292 | — | 28368 |
| fast-convert-v3 | plasma | 0 | 1 | 16 | 0 | — | 120 | 40503 | 40503 | 40503 | 40521 | 40522 | 40503.308 | 9075 | — | 31395 |
| fast-convert-v3 | plasma | 1 | 1 | 16 | 0 | — | 120 | 37492 | 37503 | 37503 | 37508 | 37510 | 37503.008 | 9082 | — | 28377 |
| wire-v3 | cellular | 0 | 2 | 16 | 0 | — | 120 | 41667 | 41687 | 41688 | 41688 | 41688 | 41687.333 | 10829 | — | 30815 |
| wire-v3 | cellular | 1 | 2 | 16 | 0 | — | 120 | 31998 | 32006 | 32006 | 32006 | 32006 | 32005.817 | 10836 | — | 21125 |
| wire-v3 | feedback | 0 | 2 | 16 | 0 | — | 120 | 40486 | 40498 | 40505 | 40506 | 40506 | 40498.042 | 9655 | — | 30806 |
| wire-v3 | feedback | 1 | 2 | 16 | 0 | — | 120 | 35312 | 35330 | 35335 | 35337 | 35337 | 35326.925 | 9658 | — | 25632 |
| wire-v3 | interference | 0 | 2 | 16 | 0 | — | 120 | 43135 | 43136 | 43136 | 43142 | 43149 | 43135.900 | 12293 | — | 30806 |
| wire-v3 | interference | 1 | 2 | 16 | 0 | — | 120 | 31649 | 31649 | 31649 | 31655 | 31655 | 31649.150 | 12291 | — | 19321 |
| wire-v3 | plasma | 0 | 2 | 16 | 0 | — | 120 | 39916 | 39916 | 39916 | 39923 | 39923 | 39916.175 | 9074 | — | 30806 |
| wire-v3 | plasma | 1 | 2 | 16 | 0 | — | 120 | 31442 | 31442 | 31442 | 31442 | 31448 | 31442.050 | 9063 | — | 22342 |
| dual-v3 | cellular | 0 | 3 | 16 | 1 | — | 120 | 36897 | 36917 | 36918 | 36918 | 36918 | 36916.592 | 6051 | — | 30822 |
| dual-v3 | cellular | 1 | 3 | 16 | 1 | — | 120 | 31680 | 31680 | 31681 | 31687 | 31687 | 31680.250 | 6045 | — | 25594 |
| dual-v3 | feedback | 0 | 3 | 16 | 1 | — | 120 | 38130 | 38143 | 38145 | 38145 | 38146 | 38139.042 | 7294 | — | 30807 |
| dual-v3 | feedback | 1 | 3 | 16 | 1 | — | 120 | 35156 | 35170 | 35175 | 35179 | 35179 | 35170.867 | 7301 | — | 27833 |
| dual-v3 | interference | 0 | 3 | 16 | 1 | — | 120 | 37381 | 37382 | 37382 | 37390 | 37420 | 37382.042 | 6538 | — | 30808 |
| dual-v3 | interference | 1 | 3 | 16 | 1 | — | 120 | 31272 | 31276 | 31276 | 31276 | 31276 | 31275.908 | 6547 | — | 24688 |
| dual-v3 | plasma | 0 | 3 | 16 | 1 | — | 120 | 35776 | 35782 | 35782 | 35782 | 35792 | 35781.983 | 4940 | — | 30801 |
| dual-v3 | plasma | 1 | 3 | 16 | 1 | — | 120 | 31162 | 31169 | 31169 | 31169 | 31169 | 31168.825 | 4951 | — | 26181 |
| wire8-v3 | cellular | 0 | 4 | 8 | 0 | — | 120 | 41804 | 41804 | 41804 | 41811 | 41811 | 41804.167 | 10832 | — | 30903 |
| wire8-v3 | cellular | 1 | 4 | 8 | 0 | — | 120 | 31748 | 31748 | 31748 | 31755 | 31755 | 31748.175 | 10821 | — | 20855 |
| wire8-v3 | feedback | 0 | 4 | 8 | 0 | — | 120 | 40602 | 40613 | 40626 | 40628 | 40628 | 40616.425 | 9658 | — | 30892 |
| wire8-v3 | feedback | 1 | 4 | 8 | 0 | — | 120 | 35228 | 35246 | 35251 | 35251 | 35251 | 35242.592 | 9669 | — | 25509 |
| wire8-v3 | interference | 0 | 4 | 8 | 0 | — | 120 | 43258 | 43265 | 43265 | 43265 | 43265 | 43264.625 | 12311 | — | 30888 |
| wire8-v3 | interference | 1 | 4 | 8 | 0 | — | 120 | 31340 | 31343 | 31343 | 31343 | 31343 | 31342.942 | 12313 | — | 18966 |
| wire8-v3 | plasma | 0 | 4 | 8 | 0 | — | 120 | 40005 | 40005 | 40005 | 40045 | 40045 | 40006.000 | 9030 | — | 30913 |
| wire8-v3 | plasma | 1 | 4 | 8 | 0 | — | 120 | 31233 | 31233 | 31233 | 31241 | 31241 | 31233.175 | 9095 | — | 22077 |

`FR` is the retained frame-call time and includes the worker join in the next-state prefetch variant. `FRC` measures main-thread generation plus initial preparation in that variant. `FRB` is the measured background-worker span per frame (zero for non-state modes); it overlaps `FR` and is not additive to `FR` or `FRC`, and a worker span is not a CPU-occupancy measurement. `FRW` is the firmware's API-submission-plus-explicit-wait interval. Exact timing boundaries, checksum work, and yield handling are build-specific; compare source identities before comparing timings. `FRI` is the firmware-reported interval between completed presents and may include scheduler yield and instrumentation according to that source revision. End-to-end FPS is calculated as 1,000,000 / mean raw `FRI` interval; it is not the reciprocal of the median. `FRW` is not pure wire time, and these records do not measure CPU occupancy.

## Inter-present intervals

| cohort | scene | strategy | mode | rows | dual_gen | background_sim | interpresent_n | interpresent_min_us | interpresent_median_us | interpresent_p95_us | interpresent_p99_us | interpresent_max_us | interpresent_mean_us | end_to_end_fps_mean_interval |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| ref-v3 | cellular | 0 | 0 | 16 | 0 | — | 120 | 48337 | 49000 | 49001 | 49333 | 49344 | 48991.525 | 20.412 |
| ref-v3 | cellular | 1 | 0 | 16 | 0 | — | 120 | 45315 | 46000 | 46001 | 46297 | 46319 | 45990.533 | 21.744 |
| ref-v3 | feedback | 0 | 0 | 16 | 0 | — | 120 | 39252 | 40000 | 40000 | 40000 | 40280 | 39977.233 | 25.014 |
| ref-v3 | feedback | 1 | 0 | 16 | 0 | — | 120 | 36234 | 37000 | 37000 | 37000 | 37000 | 36973.025 | 27.047 |
| ref-v3 | interference | 0 | 0 | 16 | 0 | — | 120 | 39968 | 41000 | 41000 | 41000 | 41000 | 40969.775 | 24.408 |
| ref-v3 | interference | 1 | 0 | 16 | 0 | — | 120 | 36941 | 38000 | 38000 | 38000 | 38000 | 37969.583 | 26.337 |
| ref-v3 | plasma | 0 | 0 | 16 | 0 | — | 120 | 39000 | 40000 | 40000 | 40000 | 40000 | 39968.008 | 25.020 |
| ref-v3 | plasma | 1 | 0 | 16 | 0 | — | 120 | 35969 | 37000 | 37000 | 37000 | 37000 | 36971.858 | 27.048 |
| fast-convert-v3 | cellular | 0 | 1 | 16 | 0 | — | 120 | 42709 | 44000 | 44000 | 44000 | 44000 | 43958.208 | 22.749 |
| fast-convert-v3 | cellular | 1 | 1 | 16 | 0 | — | 120 | 39688 | 41000 | 41000 | 41000 | 41000 | 40944.508 | 24.423 |
| fast-convert-v3 | feedback | 0 | 1 | 16 | 0 | — | 120 | 41533 | 42000 | 42000 | 42793 | 42818 | 42005.125 | 23.807 |
| fast-convert-v3 | feedback | 1 | 1 | 16 | 0 | — | 120 | 38502 | 39000 | 39001 | 39007 | 39007 | 38983.550 | 25.652 |
| fast-convert-v3 | interference | 0 | 1 | 16 | 0 | — | 120 | 44161 | 45000 | 45000 | 45051 | 45318 | 44981.900 | 22.231 |
| fast-convert-v3 | interference | 1 | 1 | 16 | 0 | — | 120 | 41141 | 42000 | 42000 | 42000 | 42106 | 41978.825 | 23.822 |
| fast-convert-v3 | plasma | 0 | 1 | 16 | 0 | — | 120 | 40931 | 42000 | 42000 | 42017 | 42086 | 41972.300 | 23.825 |
| fast-convert-v3 | plasma | 1 | 1 | 16 | 0 | — | 120 | 37920 | 39000 | 39000 | 39039 | 39119 | 38974.917 | 25.658 |
| wire-v3 | cellular | 0 | 2 | 16 | 0 | — | 120 | 42102 | 43000 | 43000 | 43000 | 43000 | 42972.750 | 23.271 |
| wire-v3 | cellular | 1 | 2 | 16 | 0 | — | 120 | 32433 | 33000 | 33000 | 33000 | 33000 | 32982.283 | 30.319 |
| wire-v3 | feedback | 0 | 2 | 16 | 0 | — | 120 | 40931 | 42000 | 42000 | 42000 | 42229 | 41967.733 | 23.828 |
| wire-v3 | feedback | 1 | 2 | 16 | 0 | — | 120 | 35765 | 37000 | 37000 | 37086 | 37086 | 36970.725 | 27.048 |
| wire-v3 | interference | 0 | 2 | 16 | 0 | — | 120 | 43570 | 44000 | 44000 | 44560 | 44560 | 43998.833 | 22.728 |
| wire-v3 | interference | 1 | 2 | 16 | 0 | — | 120 | 32083 | 33000 | 33000 | 33115 | 33115 | 32979.283 | 30.322 |
| wire-v3 | plasma | 0 | 2 | 16 | 0 | — | 120 | 40350 | 41000 | 41000 | 41322 | 41439 | 40983.567 | 24.400 |
| wire-v3 | plasma | 1 | 2 | 16 | 0 | — | 120 | 31870 | 33000 | 33000 | 33129 | 33145 | 32967.567 | 30.333 |
| dual-v3 | cellular | 0 | 3 | 16 | 1 | — | 120 | 37326 | 38000 | 38000 | 38476 | 38485 | 37994.392 | 26.320 |
| dual-v3 | cellular | 1 | 3 | 16 | 1 | — | 120 | 32115 | 33000 | 33000 | 33120 | 33125 | 32980.858 | 30.321 |
| dual-v3 | feedback | 0 | 3 | 16 | 1 | — | 120 | 38578 | 39000 | 39009 | 39647 | 39656 | 39005.208 | 25.638 |
| dual-v3 | feedback | 1 | 3 | 16 | 1 | — | 120 | 35607 | 36000 | 36000 | 36566 | 36567 | 36003.867 | 27.775 |
| dual-v3 | interference | 0 | 3 | 16 | 1 | — | 120 | 37808 | 39000 | 39000 | 39000 | 39133 | 38959.817 | 25.667 |
| dual-v3 | interference | 1 | 3 | 16 | 1 | — | 120 | 31707 | 33000 | 33000 | 33000 | 33000 | 32957.475 | 30.342 |
| dual-v3 | plasma | 0 | 3 | 16 | 1 | — | 120 | 36204 | 37000 | 37000 | 37129 | 37201 | 36982.017 | 27.040 |
| dual-v3 | plasma | 1 | 3 | 16 | 1 | — | 120 | 31590 | 32000 | 32000 | 32051 | 32052 | 31990.375 | 31.259 |
| wire8-v3 | cellular | 0 | 4 | 8 | 0 | — | 120 | 42025 | 43000 | 43000 | 43107 | 43123 | 42977.267 | 23.268 |
| wire8-v3 | cellular | 1 | 4 | 8 | 0 | — | 120 | 31969 | 33000 | 33001 | 33210 | 33281 | 32980.075 | 30.321 |
| wire8-v3 | feedback | 0 | 4 | 8 | 0 | — | 120 | 40843 | 42000 | 42000 | 42000 | 42000 | 41963.750 | 23.830 |
| wire8-v3 | feedback | 1 | 4 | 8 | 0 | — | 120 | 35468 | 36000 | 36000 | 36000 | 36000 | 35985.892 | 27.789 |
| wire8-v3 | interference | 0 | 4 | 8 | 0 | — | 120 | 43473 | 44000 | 44000 | 44000 | 44302 | 43986.992 | 22.734 |
| wire8-v3 | interference | 1 | 4 | 8 | 0 | — | 120 | 31555 | 32000 | 32000 | 32691 | 32691 | 32005.400 | 31.245 |
| wire8-v3 | plasma | 0 | 4 | 8 | 0 | — | 120 | 40260 | 41000 | 41000 | 41000 | 41070 | 40978.750 | 24.403 |
| wire8-v3 | plasma | 1 | 4 | 8 | 0 | — | 120 | 31453 | 32000 | 32000 | 32373 | 32373 | 31995.658 | 31.254 |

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
| ref-v3 | cellular-bits | 0 | 768 | 80 | 80 | 80 | 80 | 80 | 80.000 |
| ref-v3 | cellular-bits | 1 | 768 | 292 | 292 | 292 | 292 | 299 | 292.009 |
| ref-v3 | cellular-packed-matched | 0 | 768 | 1475 | 1493 | 1495 | 1496 | 1496 | 1492.392 |
| ref-v3 | cellular-packed-matched | 1 | 768 | 5891 | 5965 | 5981 | 5983 | 5984 | 5960.642 |
| ref-v3 | rgb565-fast | 0 | 768 | 150 | 151 | 151 | 151 | 158 | 151.008 |
| ref-v3 | rgb565-fast | 1 | 768 | 600 | 601 | 601 | 601 | 607 | 601.007 |
| ref-v3 | rgb565-wire | 0 | 768 | 151 | 151 | 151 | 151 | 151 | 151.000 |
| ref-v3 | rgb565-wire | 1 | 768 | 601 | 601 | 601 | 601 | 608 | 601.017 |
| fast-convert-v3 | cellular-bits | 0 | 768 | 80 | 80 | 80 | 80 | 80 | 80.000 |
| fast-convert-v3 | cellular-bits | 1 | 768 | 292 | 292 | 292 | 292 | 298 | 292.008 |
| fast-convert-v3 | cellular-packed-matched | 0 | 768 | 1475 | 1494 | 1495 | 1496 | 1496 | 1492.676 |
| fast-convert-v3 | cellular-packed-matched | 1 | 768 | 5892 | 5965 | 5982 | 5983 | 5984 | 5961.033 |
| fast-convert-v3 | rgb565-fast | 0 | 768 | 151 | 151 | 151 | 151 | 157 | 151.008 |
| fast-convert-v3 | rgb565-fast | 1 | 768 | 601 | 601 | 601 | 601 | 608 | 601.009 |
| fast-convert-v3 | rgb565-wire | 0 | 768 | 150 | 151 | 151 | 151 | 151 | 150.996 |
| fast-convert-v3 | rgb565-wire | 1 | 768 | 601 | 601 | 601 | 601 | 608 | 601.017 |
| wire-v3 | cellular-bits | 0 | 768 | 80 | 80 | 80 | 80 | 80 | 80.000 |
| wire-v3 | cellular-bits | 1 | 768 | 292 | 292 | 292 | 292 | 299 | 292.009 |
| wire-v3 | cellular-packed-matched | 0 | 768 | 1475 | 1493 | 1495 | 1496 | 1496 | 1492.495 |
| wire-v3 | cellular-packed-matched | 1 | 768 | 5892 | 5965 | 5982 | 5983 | 5984 | 5960.802 |
| wire-v3 | rgb565-fast | 0 | 768 | 151 | 151 | 151 | 151 | 157 | 151.008 |
| wire-v3 | rgb565-fast | 1 | 768 | 601 | 601 | 601 | 601 | 608 | 601.009 |
| wire-v3 | rgb565-wire | 0 | 768 | 151 | 151 | 151 | 151 | 151 | 151.000 |
| wire-v3 | rgb565-wire | 1 | 768 | 601 | 601 | 601 | 601 | 608 | 601.018 |
| dual-v3 | cellular-bits | 0 | 768 | 80 | 80 | 80 | 80 | 80 | 80.000 |
| dual-v3 | cellular-bits | 1 | 768 | 292 | 292 | 292 | 292 | 299 | 292.009 |
| dual-v3 | cellular-packed-matched | 0 | 768 | 1475 | 1493 | 1495 | 1495 | 1496 | 1492.120 |
| dual-v3 | cellular-packed-matched | 1 | 768 | 5891 | 5965 | 5981 | 5983 | 5983 | 5960.376 |
| dual-v3 | rgb565-fast | 0 | 768 | 150 | 150 | 150 | 150 | 157 | 150.012 |
| dual-v3 | rgb565-fast | 1 | 768 | 600 | 600 | 600 | 600 | 607 | 600.012 |
| dual-v3 | rgb565-wire | 0 | 768 | 150 | 150 | 150 | 150 | 151 | 150.004 |
| dual-v3 | rgb565-wire | 1 | 768 | 600 | 600 | 600 | 600 | 607 | 600.018 |
| wire8-v3 | cellular-bits | 0 | 768 | 80 | 80 | 80 | 80 | 80 | 80.000 |
| wire8-v3 | cellular-bits | 1 | 768 | 292 | 292 | 292 | 292 | 299 | 292.009 |
| wire8-v3 | cellular-packed-matched | 0 | 768 | 1475 | 1494 | 1496 | 1496 | 1496 | 1492.866 |
| wire8-v3 | cellular-packed-matched | 1 | 768 | 5892 | 5966 | 5982 | 5983 | 5984 | 5961.211 |
| wire8-v3 | rgb565-fast | 0 | 768 | 150 | 151 | 151 | 151 | 157 | 151.007 |
| wire8-v3 | rgb565-fast | 1 | 768 | 600 | 601 | 601 | 601 | 607 | 601.007 |
| wire8-v3 | rgb565-wire | 0 | 768 | 151 | 151 | 151 | 151 | 151 | 151.000 |
| wire8-v3 | rgb565-wire | 1 | 768 | 601 | 601 | 601 | 601 | 607 | 601.016 |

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

Stress `STRESS` rows are cumulative checkpoints; `STRESS_END` is the final cumulative result. Reported heap and stack values are the values captured at those checkpoints. `STRESS_SCENE` rows preserve each scene's completed-frame count and accumulated render time when emitted.

## Memory capability and fragmentation records

Raw `HEAP`, `FRAGMENT`, `HEAP_INTEGRITY`, and `MEM_CONTEXT` records are retained in [`resources.csv`](resources.csv). These include requested capability flags and sampled free/largest/minimum values; they describe each probe window, not a general allocation guarantee.

## Timing CSV

All timing scopes and pooled raw-sample summaries are in [`timing_summary.csv`](timing_summary.csv). Specialized tables are in [`scene_frames.csv`](scene_frames.csv), [`interpresent.csv`](interpresent.csv), [`scenes.csv`](scenes.csv), [`kernels.csv`](kernels.csv), [`cores.csv`](cores.csv), [`lcd.csv`](lcd.csv), [`partial.csv`](partial.csv), [`scroll.csv`](scroll.csv), and [`stress.csv`](stress.csv). The scene comparison figure is [`scene-comparison.png`](scene-comparison.png).

## Receipt exclusions

No incomplete cohorts were supplied.

## Method limitations

This report summarizes exact serial timing samples; it does not infer CPU cycles, core utilization, display scanout timing, or physical wire occupancy. Different firmware/source identities remain separate cohort rows. Keep each receipt, raw capture, binary identity, and source digest with the report.
