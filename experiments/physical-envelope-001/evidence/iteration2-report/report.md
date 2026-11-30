# Physical envelope campaign report

Raw timings are parsed from SHA-256-verified `serial-rx.bin` captures whose receipt status is `complete`. Repetitions are pooled only within the same cohort and workload scope. The raw timing summary covers the capture analyzer scopes `KR`, `LCR`, `FR`, `FRC`, `FRB`, `FRW`, `FRI`, `COR`, `SCR`, and `PRAW`; p99 is reported only when pooled n ≥ 100.

`mode`, `rows`, `dual_gen`, and `background_sim` come from the effective `MODE` and `SCENE_CONTEXT` records within each raw `BEGIN,SCENES` block. Missing raw context remains blank; cohort labels and pre-reboot identity records are not used to infer scene settings. A cohort with SCENES blocks carrying different configurations is rejected to avoid pooling unlike workloads.

## Cohorts

| cohort | model | revision | mode | rows | dual_gen | background_sim | cpu_mhz | flash_bytes | flash_hz | psram_api_bytes | display | opt | firmware_sha256 | serial_rx_sha256 | source_digest | build |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| ref-v4 | ESP32-D0WD-V3 | 3 | 0 | 16 | 0 | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O2 | 218b06d178960c9c89f7f01689d1243d5430864217d7c7e4d0530cf54e42c661 | fd0d156ab54bbd84ed726bcf7a2eea6bb2b02ecc4986ffacaac6f81420a63cc4 | c1af05aaf88c8bd44cbb6f02746c1804ba1cc9f6fbd93e68fb1d3208cd4803bc | Nov 30 2026 17:18:48 |
| fast-convert-v4 | ESP32-D0WD-V3 | 3 | 1 | 16 | 0 | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O2 | 218b06d178960c9c89f7f01689d1243d5430864217d7c7e4d0530cf54e42c661 | 683302469a45877c24e91c68a728df3d70849faf76cccce8db8df5968a04c266 | c1af05aaf88c8bd44cbb6f02746c1804ba1cc9f6fbd93e68fb1d3208cd4803bc | Nov 30 2026 17:18:48 |
| wire-v4 | ESP32-D0WD-V3 | 3 | 2 | 16 | 0 | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O2 | 218b06d178960c9c89f7f01689d1243d5430864217d7c7e4d0530cf54e42c661 | 660382ec5a1705b64e59664b47080af119b5f70f0f372446d0f2e4bc45842b4a | c1af05aaf88c8bd44cbb6f02746c1804ba1cc9f6fbd93e68fb1d3208cd4803bc | Nov 30 2026 17:18:48 |
| dual-v4 | ESP32-D0WD-V3 | 3 | 3 | 16 | 1 | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O2 | 218b06d178960c9c89f7f01689d1243d5430864217d7c7e4d0530cf54e42c661 | f78df635f61c1be1da5e356e1f42f27861e89de1c7c99e0ce225bb5e0904885c | c1af05aaf88c8bd44cbb6f02746c1804ba1cc9f6fbd93e68fb1d3208cd4803bc | Nov 30 2026 17:18:48 |
| wire8-v4 | ESP32-D0WD-V3 | 3 | 4 | 8 | 0 | — | 240 | 4194304 | 40000000 | 0 | ILI9341 | O2 | 218b06d178960c9c89f7f01689d1243d5430864217d7c7e4d0530cf54e42c661 | e5341fa54d604c4f203e95b599e1c8c5f6dba631c8517d2acca90beb0cd706c9 | c1af05aaf88c8bd44cbb6f02746c1804ba1cc9f6fbd93e68fb1d3208cd4803bc | Nov 30 2026 17:18:48 |

## Scene frame-call timings

| cohort | scene | strategy | mode | rows | dual_gen | background_sim | frame_n | frame_min_us | frame_median_us | frame_p95_us | frame_p99_us | frame_max_us | frame_mean_us | compute_median_us | background_median_us | submit_wait_median_us |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| ref-v4 | cellular | 0 | 0 | 16 | 0 | — | 120 | 47918 | 47936 | 47950 | 47950 | 47950 | 47938.450 | 16471 | — | 31417 |
| ref-v4 | cellular | 1 | 0 | 16 | 0 | — | 120 | 44906 | 44917 | 44928 | 44928 | 44928 | 44918.533 | 16471 | — | 28397 |
| ref-v4 | feedback | 0 | 0 | 16 | 0 | — | 120 | 38817 | 38828 | 38840 | 38840 | 38840 | 38831.067 | 7362 | — | 31416 |
| ref-v4 | feedback | 1 | 0 | 16 | 0 | — | 120 | 35794 | 35811 | 35830 | 35830 | 35830 | 35813.708 | 7366 | — | 28406 |
| ref-v4 | interference | 0 | 0 | 16 | 0 | — | 120 | 39543 | 39579 | 39579 | 39579 | 39579 | 39578.100 | 8097 | — | 31434 |
| ref-v4 | interference | 1 | 0 | 16 | 0 | — | 120 | 36527 | 36559 | 36559 | 36559 | 36559 | 36558.200 | 8093 | — | 28412 |
| ref-v4 | plasma | 0 | 0 | 16 | 0 | — | 120 | 38572 | 38590 | 38590 | 38590 | 38590 | 38589.550 | 7123 | — | 31409 |
| ref-v4 | plasma | 1 | 0 | 16 | 0 | — | 120 | 35572 | 35579 | 35579 | 35579 | 35579 | 35578.825 | 7124 | — | 28400 |
| fast-convert-v4 | cellular | 0 | 1 | 16 | 0 | — | 120 | 34565 | 34591 | 34591 | 34591 | 34591 | 34590.350 | 3127 | — | 31414 |
| fast-convert-v4 | cellular | 1 | 1 | 16 | 0 | — | 120 | 32061 | 32086 | 32086 | 32086 | 32086 | 32085.375 | 3117 | — | 28910 |
| fast-convert-v4 | feedback | 0 | 1 | 16 | 0 | — | 120 | 36399 | 36410 | 36440 | 36440 | 36440 | 36420.350 | 4949 | — | 31412 |
| fast-convert-v4 | feedback | 1 | 1 | 16 | 0 | — | 120 | 34568 | 34573 | 34583 | 34583 | 34583 | 34575.642 | 4952 | — | 29569 |
| fast-convert-v4 | interference | 0 | 1 | 16 | 0 | — | 120 | 39869 | 39886 | 39886 | 39886 | 39886 | 39885.575 | 8431 | — | 31406 |
| fast-convert-v4 | interference | 1 | 1 | 16 | 0 | — | 120 | 36852 | 36872 | 36872 | 36872 | 36872 | 36871.500 | 8433 | — | 28395 |
| fast-convert-v4 | plasma | 0 | 1 | 16 | 0 | — | 120 | 39216 | 39232 | 39232 | 39232 | 39232 | 39231.600 | 7771 | — | 31413 |
| fast-convert-v4 | plasma | 1 | 1 | 16 | 0 | — | 120 | 36191 | 36202 | 36202 | 36202 | 36202 | 36201.725 | 7766 | — | 28396 |
| wire-v4 | cellular | 0 | 2 | 16 | 0 | — | 120 | 33976 | 34003 | 34003 | 34003 | 34003 | 34002.325 | 3134 | — | 30820 |
| wire-v4 | cellular | 1 | 2 | 16 | 0 | — | 120 | 31467 | 31483 | 31483 | 31483 | 31483 | 31482.600 | 3142 | — | 28294 |
| wire-v4 | feedback | 0 | 2 | 16 | 0 | — | 120 | 35805 | 35821 | 35836 | 35836 | 35836 | 35823.467 | 4950 | — | 30817 |
| wire-v4 | feedback | 1 | 2 | 16 | 0 | — | 120 | 33965 | 33981 | 34003 | 34003 | 34003 | 33985.600 | 4946 | — | 28985 |
| wire-v4 | interference | 0 | 2 | 16 | 0 | — | 120 | 39275 | 39298 | 39298 | 39298 | 39298 | 39297.425 | 8435 | — | 30817 |
| wire-v4 | interference | 1 | 2 | 16 | 0 | — | 120 | 31400 | 31416 | 31416 | 31416 | 31416 | 31415.600 | 8429 | — | 22937 |
| wire-v4 | plasma | 0 | 2 | 16 | 0 | — | 120 | 38608 | 38630 | 38630 | 38630 | 38630 | 38629.450 | 7758 | — | 30820 |
| wire-v4 | plasma | 1 | 2 | 16 | 0 | — | 120 | 31356 | 31372 | 31372 | 31372 | 31372 | 31371.600 | 7777 | — | 23547 |
| dual-v4 | cellular | 0 | 3 | 16 | 1 | — | 120 | 33063 | 33070 | 33071 | 33071 | 33071 | 33070.300 | 2203 | — | 30821 |
| dual-v4 | cellular | 1 | 3 | 16 | 1 | — | 120 | 31407 | 31423 | 31423 | 31423 | 31423 | 31422.600 | 2212 | — | 29160 |
| dual-v4 | feedback | 0 | 3 | 16 | 1 | — | 120 | 35253 | 35264 | 35280 | 35280 | 35280 | 35267.858 | 4393 | — | 30819 |
| dual-v4 | feedback | 1 | 3 | 16 | 1 | — | 120 | 33928 | 33946 | 33960 | 33960 | 33960 | 33947.633 | 4392 | — | 29501 |
| dual-v4 | interference | 0 | 3 | 16 | 1 | — | 120 | 35550 | 35567 | 35567 | 35567 | 35568 | 35566.025 | 4695 | — | 30823 |
| dual-v4 | interference | 1 | 3 | 16 | 1 | — | 120 | 31166 | 31175 | 31175 | 31175 | 31175 | 31174.775 | 4694 | — | 26430 |
| dual-v4 | plasma | 0 | 3 | 16 | 1 | — | 120 | 35141 | 35156 | 35156 | 35156 | 35156 | 35155.625 | 4284 | — | 30823 |
| dual-v4 | plasma | 1 | 3 | 16 | 1 | — | 120 | 31128 | 31144 | 31144 | 31144 | 31144 | 31143.600 | 4276 | — | 26816 |
| wire8-v4 | cellular | 0 | 4 | 8 | 0 | — | 120 | 34108 | 34130 | 34130 | 34130 | 34130 | 34129.450 | 3141 | — | 30914 |
| wire8-v4 | cellular | 1 | 4 | 8 | 0 | — | 120 | 31479 | 31502 | 31502 | 31502 | 31502 | 31501.425 | 3146 | — | 28279 |
| wire8-v4 | feedback | 0 | 4 | 8 | 0 | — | 120 | 35929 | 35945 | 35954 | 35954 | 35954 | 35945.750 | 4965 | — | 30902 |
| wire8-v4 | feedback | 1 | 4 | 8 | 0 | — | 120 | 34009 | 34018 | 34039 | 34039 | 34039 | 34022.483 | 4958 | — | 28979 |
| wire8-v4 | interference | 0 | 4 | 8 | 0 | — | 120 | 39401 | 39423 | 39424 | 39424 | 39424 | 39422.650 | 8446 | — | 30901 |
| wire8-v4 | interference | 1 | 4 | 8 | 0 | — | 120 | 31221 | 31237 | 31237 | 31237 | 31237 | 31236.600 | 8449 | — | 22705 |
| wire8-v4 | plasma | 0 | 4 | 8 | 0 | — | 120 | 38746 | 38755 | 38755 | 38755 | 38755 | 38754.775 | 7779 | — | 30907 |
| wire8-v4 | plasma | 1 | 4 | 8 | 0 | — | 120 | 31199 | 31221 | 31222 | 31222 | 31222 | 31220.783 | 7785 | — | 23361 |

`FR` is the retained frame-call time and includes the worker join in the next-state prefetch variant. `FRC` measures main-thread generation plus initial preparation in that variant. `FRB` is the measured background-worker span per frame (zero for non-state modes); it overlaps `FR` and is not additive to `FR` or `FRC`, and a worker span is not a CPU-occupancy measurement. `FRW` is the firmware's API-submission-plus-explicit-wait interval. Exact timing boundaries, checksum work, and yield handling are build-specific; compare source identities before comparing timings. `FRI` is the firmware-reported interval between completed presents and may include scheduler yield and instrumentation according to that source revision. End-to-end FPS is calculated as 1,000,000 / mean raw `FRI` interval; it is not the reciprocal of the median. `FRW` is not pure wire time, and these records do not measure CPU occupancy.

## Inter-present intervals

| cohort | scene | strategy | mode | rows | dual_gen | background_sim | interpresent_n | interpresent_min_us | interpresent_median_us | interpresent_p95_us | interpresent_p99_us | interpresent_max_us | interpresent_mean_us | end_to_end_fps_mean_interval |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| ref-v4 | cellular | 0 | 0 | 16 | 0 | — | 120 | 48990 | 49000 | 49005 | 49013 | 49015 | 49000.267 | 20.408 |
| ref-v4 | cellular | 1 | 0 | 16 | 0 | — | 120 | 45998 | 46000 | 46001 | 46008 | 46012 | 46000.167 | 21.739 |
| ref-v4 | feedback | 0 | 0 | 16 | 0 | — | 120 | 39992 | 40000 | 40001 | 40013 | 40013 | 39999.850 | 25.000 |
| ref-v4 | feedback | 1 | 0 | 16 | 0 | — | 120 | 36982 | 37000 | 37000 | 37018 | 37018 | 37000.000 | 27.027 |
| ref-v4 | interference | 0 | 0 | 16 | 0 | — | 120 | 41000 | 41000 | 41000 | 41033 | 41033 | 41000.825 | 24.390 |
| ref-v4 | interference | 1 | 0 | 16 | 0 | — | 120 | 38000 | 38000 | 38000 | 38029 | 38029 | 38000.775 | 26.315 |
| ref-v4 | plasma | 0 | 0 | 16 | 0 | — | 120 | 40000 | 40000 | 40000 | 40015 | 40015 | 40000.375 | 25.000 |
| ref-v4 | plasma | 1 | 0 | 16 | 0 | — | 120 | 37000 | 37000 | 37000 | 37010 | 37010 | 37000.325 | 27.027 |
| fast-convert-v4 | cellular | 0 | 1 | 16 | 0 | — | 120 | 36000 | 36000 | 36000 | 36023 | 36023 | 36000.700 | 27.777 |
| fast-convert-v4 | cellular | 1 | 1 | 16 | 0 | — | 120 | 33000 | 33000 | 33000 | 33020 | 33020 | 33000.750 | 30.302 |
| fast-convert-v4 | feedback | 0 | 1 | 16 | 0 | — | 120 | 37985 | 38000 | 38000 | 38016 | 38016 | 37999.725 | 26.316 |
| fast-convert-v4 | feedback | 1 | 1 | 16 | 0 | — | 120 | 35993 | 36000 | 36001 | 36007 | 36007 | 35999.850 | 27.778 |
| fast-convert-v4 | interference | 0 | 1 | 16 | 0 | — | 120 | 41000 | 41000 | 41000 | 41012 | 41012 | 41000.350 | 24.390 |
| fast-convert-v4 | interference | 1 | 1 | 16 | 0 | — | 120 | 38000 | 38000 | 38000 | 38017 | 38017 | 38000.425 | 26.315 |
| fast-convert-v4 | plasma | 0 | 1 | 16 | 0 | — | 120 | 40000 | 40000 | 40000 | 40013 | 40013 | 40000.375 | 25.000 |
| fast-convert-v4 | plasma | 1 | 1 | 16 | 0 | — | 120 | 37000 | 37000 | 37000 | 37006 | 37006 | 37000.150 | 27.027 |
| wire-v4 | cellular | 0 | 2 | 16 | 0 | — | 120 | 35000 | 35000 | 35000 | 35022 | 35022 | 35000.650 | 28.571 |
| wire-v4 | cellular | 1 | 2 | 16 | 0 | — | 120 | 33000 | 33000 | 33000 | 33012 | 33012 | 33000.400 | 30.303 |
| wire-v4 | feedback | 0 | 2 | 16 | 0 | — | 120 | 36996 | 37000 | 37001 | 37012 | 37012 | 36999.617 | 27.027 |
| wire-v4 | feedback | 1 | 2 | 16 | 0 | — | 120 | 34989 | 34999 | 35007 | 35018 | 35018 | 34999.625 | 28.572 |
| wire-v4 | interference | 0 | 2 | 16 | 0 | — | 120 | 39999 | 40000 | 40001 | 40018 | 40018 | 40000.550 | 25.000 |
| wire-v4 | interference | 1 | 2 | 16 | 0 | — | 120 | 33000 | 33000 | 33000 | 33012 | 33012 | 33000.400 | 30.303 |
| wire-v4 | plasma | 0 | 2 | 16 | 0 | — | 120 | 40000 | 40000 | 40000 | 40019 | 40019 | 40000.575 | 25.000 |
| wire-v4 | plasma | 1 | 2 | 16 | 0 | — | 120 | 33000 | 33000 | 33000 | 33012 | 33012 | 33000.400 | 30.303 |
| dual-v4 | cellular | 0 | 3 | 16 | 1 | — | 120 | 34000 | 34000 | 34000 | 34004 | 34004 | 34000.175 | 29.412 |
| dual-v4 | cellular | 1 | 3 | 16 | 1 | — | 120 | 32999 | 33000 | 33001 | 33012 | 33012 | 33000.417 | 30.303 |
| dual-v4 | feedback | 0 | 3 | 16 | 1 | — | 120 | 35992 | 36000 | 36003 | 36011 | 36011 | 35999.750 | 27.778 |
| dual-v4 | feedback | 1 | 3 | 16 | 1 | — | 120 | 34991 | 35000 | 35003 | 35012 | 35012 | 34999.583 | 28.572 |
| dual-v4 | interference | 0 | 3 | 16 | 1 | — | 120 | 36988 | 37000 | 37005 | 37017 | 37018 | 37000.208 | 27.027 |
| dual-v4 | interference | 1 | 3 | 16 | 1 | — | 120 | 32000 | 32000 | 32000 | 32011 | 32011 | 32000.375 | 31.250 |
| dual-v4 | plasma | 0 | 3 | 16 | 1 | — | 120 | 36000 | 36000 | 36000 | 36011 | 36011 | 36000.525 | 27.777 |
| dual-v4 | plasma | 1 | 3 | 16 | 1 | — | 120 | 32000 | 32000 | 32000 | 32012 | 32012 | 32000.400 | 31.250 |
| wire8-v4 | cellular | 0 | 4 | 8 | 0 | — | 120 | 35000 | 35000 | 35000 | 35018 | 35018 | 35000.550 | 28.571 |
| wire8-v4 | cellular | 1 | 4 | 8 | 0 | — | 120 | 33000 | 33000 | 33000 | 33018 | 33018 | 33000.558 | 30.303 |
| wire8-v4 | feedback | 0 | 4 | 8 | 0 | — | 120 | 36995 | 37000 | 37001 | 37005 | 37006 | 36999.625 | 27.027 |
| wire8-v4 | feedback | 1 | 4 | 8 | 0 | — | 120 | 34992 | 35000 | 35001 | 35019 | 35019 | 34999.775 | 28.572 |
| wire8-v4 | interference | 0 | 4 | 8 | 0 | — | 120 | 41000 | 41000 | 41000 | 41018 | 41018 | 41000.575 | 24.390 |
| wire8-v4 | interference | 1 | 4 | 8 | 0 | — | 120 | 32000 | 32000 | 32000 | 32011 | 32011 | 32000.275 | 31.250 |
| wire8-v4 | plasma | 0 | 4 | 8 | 0 | — | 120 | 40000 | 40000 | 40000 | 40005 | 40005 | 40000.250 | 25.000 |
| wire8-v4 | plasma | 1 | 4 | 8 | 0 | — | 120 | 31999 | 32000 | 32001 | 32018 | 32018 | 32000.558 | 31.249 |

## Isolated kernels

| cohort | kernel | size_index | n | min_us | median_us | p95_us | p99_us | max_us | mean_us |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| ref-v4 | blend-packed | 0 | 768 | 118 | 118 | 118 | 118 | 118 | 118.000 |
| ref-v4 | blend-packed | 1 | 768 | 470 | 470 | 470 | 470 | 471 | 470.001 |
| ref-v4 | blend-reference | 0 | 768 | 155 | 155 | 155 | 155 | 166 | 155.017 |
| ref-v4 | blend-reference | 1 | 768 | 619 | 619 | 619 | 619 | 626 | 619.027 |
| ref-v4 | cellular-bits | 0 | 768 | 80 | 80 | 80 | 80 | 80 | 80.000 |
| ref-v4 | cellular-bits | 1 | 768 | 292 | 292 | 292 | 292 | 292 | 292.000 |
| ref-v4 | cellular-packed-matched | 0 | 768 | 1475 | 1493 | 1495 | 1496 | 1496 | 1492.605 |
| ref-v4 | cellular-packed-matched | 1 | 768 | 5892 | 5965 | 5982 | 5983 | 5984 | 5960.910 |
| ref-v4 | feedback-reference | 0 | 768 | 625 | 636 | 663 | 663 | 664 | 645.216 |
| ref-v4 | feedback-reference | 1 | 768 | 2502 | 2532 | 2644 | 2644 | 2651 | 2567.934 |
| ref-v4 | feedback-rolling | 0 | 768 | 423 | 441 | 486 | 486 | 486 | 456.285 |
| ref-v4 | feedback-rolling | 1 | 768 | 1689 | 1738 | 1925 | 1925 | 1932 | 1798.281 |
| ref-v4 | rgb565-fast | 0 | 768 | 129 | 129 | 129 | 129 | 141 | 129.016 |
| ref-v4 | rgb565-fast | 1 | 768 | 514 | 515 | 515 | 515 | 515 | 514.997 |
| ref-v4 | rgb565-reference | 0 | 768 | 119 | 119 | 119 | 119 | 126 | 119.009 |
| ref-v4 | rgb565-reference | 1 | 768 | 472 | 472 | 472 | 472 | 478 | 472.008 |
| ref-v4 | rgb565-wire | 0 | 768 | 129 | 129 | 129 | 129 | 129 | 129.000 |
| ref-v4 | rgb565-wire | 1 | 768 | 514 | 515 | 515 | 515 | 515 | 514.996 |
| fast-convert-v4 | blend-packed | 0 | 768 | 118 | 118 | 118 | 118 | 118 | 118.000 |
| fast-convert-v4 | blend-packed | 1 | 768 | 470 | 470 | 470 | 470 | 470 | 470.000 |
| fast-convert-v4 | blend-reference | 0 | 768 | 156 | 156 | 156 | 156 | 166 | 156.013 |
| fast-convert-v4 | blend-reference | 1 | 768 | 620 | 620 | 620 | 620 | 626 | 620.023 |
| fast-convert-v4 | cellular-bits | 0 | 768 | 80 | 80 | 80 | 80 | 80 | 80.000 |
| fast-convert-v4 | cellular-bits | 1 | 768 | 292 | 292 | 292 | 292 | 292 | 292.000 |
| fast-convert-v4 | cellular-packed-matched | 0 | 768 | 1475 | 1494 | 1495 | 1496 | 1496 | 1492.656 |
| fast-convert-v4 | cellular-packed-matched | 1 | 768 | 5892 | 5965 | 5982 | 5983 | 5984 | 5960.984 |
| fast-convert-v4 | feedback-reference | 0 | 768 | 625 | 636 | 664 | 664 | 664 | 645.688 |
| fast-convert-v4 | feedback-reference | 1 | 768 | 2502 | 2532 | 2644 | 2644 | 2651 | 2567.980 |
| fast-convert-v4 | feedback-rolling | 0 | 768 | 423 | 441 | 486 | 486 | 487 | 456.310 |
| fast-convert-v4 | feedback-rolling | 1 | 768 | 1689 | 1738 | 1925 | 1925 | 1932 | 1798.293 |
| fast-convert-v4 | rgb565-fast | 0 | 768 | 129 | 129 | 129 | 129 | 141 | 129.016 |
| fast-convert-v4 | rgb565-fast | 1 | 768 | 514 | 515 | 515 | 515 | 515 | 514.997 |
| fast-convert-v4 | rgb565-reference | 0 | 768 | 119 | 119 | 119 | 119 | 126 | 119.009 |
| fast-convert-v4 | rgb565-reference | 1 | 768 | 472 | 472 | 472 | 472 | 478 | 472.008 |
| fast-convert-v4 | rgb565-wire | 0 | 768 | 129 | 129 | 129 | 129 | 129 | 129.000 |
| fast-convert-v4 | rgb565-wire | 1 | 768 | 514 | 515 | 515 | 515 | 515 | 514.999 |
| wire-v4 | blend-packed | 0 | 768 | 118 | 118 | 118 | 118 | 118 | 118.000 |
| wire-v4 | blend-packed | 1 | 768 | 470 | 470 | 470 | 470 | 470 | 470.000 |
| wire-v4 | blend-reference | 0 | 768 | 155 | 155 | 155 | 155 | 165 | 155.013 |
| wire-v4 | blend-reference | 1 | 768 | 619 | 619 | 619 | 619 | 626 | 619.027 |
| wire-v4 | cellular-bits | 0 | 768 | 80 | 80 | 80 | 80 | 81 | 80.001 |
| wire-v4 | cellular-bits | 1 | 768 | 292 | 292 | 292 | 292 | 292 | 292.000 |
| wire-v4 | cellular-packed-matched | 0 | 768 | 1475 | 1493 | 1495 | 1495 | 1496 | 1492.092 |
| wire-v4 | cellular-packed-matched | 1 | 768 | 5891 | 5965 | 5981 | 5983 | 5983 | 5960.374 |
| wire-v4 | feedback-reference | 0 | 768 | 625 | 635 | 663 | 663 | 663 | 644.930 |
| wire-v4 | feedback-reference | 1 | 768 | 2502 | 2531 | 2644 | 2644 | 2651 | 2567.478 |
| wire-v4 | feedback-rolling | 0 | 768 | 422 | 440 | 486 | 486 | 486 | 455.938 |
| wire-v4 | feedback-rolling | 1 | 768 | 1688 | 1738 | 1925 | 1925 | 1931 | 1797.625 |
| wire-v4 | rgb565-fast | 0 | 768 | 129 | 129 | 129 | 129 | 141 | 129.018 |
| wire-v4 | rgb565-fast | 1 | 768 | 514 | 514 | 514 | 514 | 515 | 514.003 |
| wire-v4 | rgb565-reference | 0 | 768 | 118 | 118 | 118 | 118 | 126 | 118.010 |
| wire-v4 | rgb565-reference | 1 | 768 | 471 | 471 | 471 | 471 | 479 | 471.010 |
| wire-v4 | rgb565-wire | 0 | 768 | 129 | 129 | 129 | 129 | 130 | 129.003 |
| wire-v4 | rgb565-wire | 1 | 768 | 514 | 514 | 514 | 514 | 515 | 514.001 |
| dual-v4 | blend-packed | 0 | 768 | 118 | 118 | 118 | 118 | 118 | 118.000 |
| dual-v4 | blend-packed | 1 | 768 | 470 | 470 | 470 | 470 | 470 | 470.000 |
| dual-v4 | blend-reference | 0 | 768 | 156 | 156 | 156 | 156 | 166 | 156.013 |
| dual-v4 | blend-reference | 1 | 768 | 620 | 620 | 620 | 620 | 626 | 620.023 |
| dual-v4 | cellular-bits | 0 | 768 | 80 | 80 | 80 | 80 | 80 | 80.000 |
| dual-v4 | cellular-bits | 1 | 768 | 292 | 292 | 292 | 292 | 292 | 292.000 |
| dual-v4 | cellular-packed-matched | 0 | 768 | 1475 | 1494 | 1496 | 1496 | 1496 | 1492.801 |
| dual-v4 | cellular-packed-matched | 1 | 768 | 5892 | 5966 | 5982 | 5983 | 5984 | 5961.129 |
| dual-v4 | feedback-reference | 0 | 768 | 625 | 636 | 664 | 664 | 664 | 645.742 |
| dual-v4 | feedback-reference | 1 | 768 | 2502 | 2532 | 2645 | 2645 | 2651 | 2568.103 |
| dual-v4 | feedback-rolling | 0 | 768 | 423 | 441 | 487 | 487 | 487 | 456.827 |
| dual-v4 | feedback-rolling | 1 | 768 | 1689 | 1738 | 1925 | 1925 | 1932 | 1798.391 |
| dual-v4 | rgb565-fast | 0 | 768 | 129 | 130 | 130 | 130 | 141 | 130.012 |
| dual-v4 | rgb565-fast | 1 | 768 | 514 | 515 | 515 | 515 | 515 | 514.997 |
| dual-v4 | rgb565-reference | 0 | 768 | 119 | 119 | 119 | 119 | 126 | 119.009 |
| dual-v4 | rgb565-reference | 1 | 768 | 472 | 472 | 472 | 472 | 478 | 472.008 |
| dual-v4 | rgb565-wire | 0 | 768 | 129 | 130 | 130 | 130 | 130 | 129.997 |
| dual-v4 | rgb565-wire | 1 | 768 | 514 | 515 | 515 | 515 | 515 | 514.999 |
| wire8-v4 | blend-packed | 0 | 768 | 118 | 118 | 118 | 118 | 119 | 118.001 |
| wire8-v4 | blend-packed | 1 | 768 | 470 | 470 | 470 | 470 | 470 | 470.000 |
| wire8-v4 | blend-reference | 0 | 768 | 156 | 156 | 156 | 156 | 166 | 156.013 |
| wire8-v4 | blend-reference | 1 | 768 | 620 | 620 | 620 | 620 | 626 | 620.023 |
| wire8-v4 | cellular-bits | 0 | 768 | 80 | 80 | 80 | 80 | 80 | 80.000 |
| wire8-v4 | cellular-bits | 1 | 768 | 292 | 292 | 292 | 292 | 292 | 292.000 |
| wire8-v4 | cellular-packed-matched | 0 | 768 | 1475 | 1494 | 1496 | 1496 | 1496 | 1492.703 |
| wire8-v4 | cellular-packed-matched | 1 | 768 | 5892 | 5966 | 5982 | 5983 | 5984 | 5961.078 |
| wire8-v4 | feedback-reference | 0 | 768 | 625 | 636 | 664 | 664 | 664 | 645.707 |
| wire8-v4 | feedback-reference | 1 | 768 | 2502 | 2532 | 2644 | 2644 | 2651 | 2568.012 |
| wire8-v4 | feedback-rolling | 0 | 768 | 423 | 441 | 486 | 486 | 487 | 456.350 |
| wire8-v4 | feedback-rolling | 1 | 768 | 1689 | 1738 | 1925 | 1925 | 1932 | 1798.348 |
| wire8-v4 | rgb565-fast | 0 | 768 | 129 | 129 | 129 | 129 | 141 | 129.016 |
| wire8-v4 | rgb565-fast | 1 | 768 | 514 | 515 | 515 | 515 | 515 | 514.997 |
| wire8-v4 | rgb565-reference | 0 | 768 | 119 | 119 | 119 | 119 | 126 | 119.009 |
| wire8-v4 | rgb565-reference | 1 | 768 | 472 | 472 | 472 | 472 | 478 | 472.008 |
| wire8-v4 | rgb565-wire | 0 | 768 | 129 | 129 | 129 | 129 | 129 | 129.000 |
| wire8-v4 | rgb565-wire | 1 | 768 | 514 | 515 | 515 | 515 | 515 | 514.999 |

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
| — | — | — | — | — | — | — | — | — | — | — | — | — | — | — |

Stress `STRESS` rows are cumulative checkpoints; `STRESS_END` is the final cumulative result. Reported heap and stack values are the values captured at those checkpoints. `STRESS_SCENE` rows preserve each scene's completed-frame count and accumulated render time when emitted.

## Memory capability and fragmentation records

Raw `HEAP`, `FRAGMENT`, `HEAP_INTEGRITY`, and `MEM_CONTEXT` records are retained in [`resources.csv`](resources.csv). These include requested capability flags and sampled free/largest/minimum values; they describe each probe window, not a general allocation guarantee.

## Timing CSV

All timing scopes and pooled raw-sample summaries are in [`timing_summary.csv`](timing_summary.csv). Specialized tables are in [`scene_frames.csv`](scene_frames.csv), [`interpresent.csv`](interpresent.csv), [`scenes.csv`](scenes.csv), [`kernels.csv`](kernels.csv), [`cores.csv`](cores.csv), [`lcd.csv`](lcd.csv), [`partial.csv`](partial.csv), [`scroll.csv`](scroll.csv), and [`stress.csv`](stress.csv). The scene comparison figure is [`scene-comparison.png`](scene-comparison.png).

## Receipt exclusions

No incomplete cohorts were supplied.

## Method limitations

This report summarizes exact serial timing samples; it does not infer CPU cycles, core utilization, display scanout timing, or physical wire occupancy. Different firmware/source identities remain separate cohort rows. Keep each receipt, raw capture, binary identity, and source digest with the report.
