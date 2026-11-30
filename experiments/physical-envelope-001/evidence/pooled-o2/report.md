# Pooled physical envelope report

Each group pools only distinct, complete, SHA-verified captures with one fresh REBOOT before SCENES and no STRESS before SCENES. Firmware SHA, source digest, CPU/flash identity, and full raw MODE/SCENE_CONTEXT must match within a group. Different group labels remain separate versions.

Timing percentiles use nearest rank; p99 is blank until n ≥ 100. Scene FPS is 1,000,000 divided by the pooled mean FRI interval. FRB background span overlaps the retained frame and is not additive or a CPU occupancy measure.

## Groups and provenance

| group | capture_count | boot_count | firmware_sha256 | source_digest | model | revision | cores | cpu_mhz | flash_bytes | flash_hz | mode | rows | dual_gen | background_sim |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Reference-O2 | 1 | 1 | 53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 0 | 16 | 0 | 0 |
| Wire-O2 | 1 | 1 | 53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 2 | 16 | 0 | 0 |
| Dual-O2 | 1 | 1 | 53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 3 | 16 | 1 | 0 |
| Prefetch16-O2 | 1 | 1 | 53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 5 | 16 | 0 | 1 |
| Prefetch8-O2 | 3 | 3 | 53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 5 | 8 | 0 | 1 |
| Prefetch4-O2 | 1 | 1 | 53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 5 | 4 | 0 | 1 |

## Scene timings

| group | scene | strategy | capture_count | boot_count | frame_n | frame_median_us | frame_p95_us | compute_median_us | background_median_us | submit_wait_median_us | interpresent_n | interpresent_mean_us | end_to_end_fps_mean_interval |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Reference-O2 | cellular | wait-each | 1 | 1 | 120 | 47912 | 47914 | 16461 | 0 | 31411 | 120 | 48999.833 | 20.408 |
| Reference-O2 | cellular | pipeline | 1 | 1 | 120 | 44881 | 44886 | 16468 | 0 | 28375 | 120 | 45999.942 | 21.739 |
| Reference-O2 | feedback | wait-each | 1 | 1 | 120 | 38814 | 38814 | 7367 | 0 | 31405 | 120 | 39999.425 | 25.000 |
| Reference-O2 | feedback | pipeline | 1 | 1 | 120 | 35789 | 35791 | 7372 | 0 | 28376 | 120 | 36999.500 | 27.027 |
| Reference-O2 | interference | wait-each | 1 | 1 | 120 | 39531 | 39531 | 8092 | 0 | 31403 | 120 | 41000.000 | 24.390 |
| Reference-O2 | interference | pipeline | 1 | 1 | 120 | 36515 | 36515 | 8086 | 0 | 28393 | 120 | 38000.000 | 26.316 |
| Reference-O2 | plasma | wait-each | 1 | 1 | 120 | 38562 | 38562 | 7127 | 0 | 31397 | 120 | 40000.000 | 25.000 |
| Reference-O2 | plasma | pipeline | 1 | 1 | 120 | 35541 | 35541 | 7125 | 0 | 28383 | 120 | 37000.000 | 27.027 |
| Wire-O2 | cellular | wait-each | 1 | 1 | 120 | 33896 | 33896 | 3053 | 0 | 30808 | 120 | 35000.000 | 28.571 |
| Wire-O2 | cellular | pipeline | 1 | 1 | 120 | 31454 | 31454 | 3054 | 0 | 28365 | 120 | 33000.000 | 30.303 |
| Wire-O2 | feedback | wait-each | 1 | 1 | 120 | 35802 | 35813 | 4952 | 0 | 30805 | 120 | 36999.075 | 27.028 |
| Wire-O2 | feedback | pipeline | 1 | 1 | 120 | 33961 | 33973 | 4941 | 0 | 28979 | 120 | 34999.050 | 28.572 |
| Wire-O2 | interference | wait-each | 1 | 1 | 120 | 39268 | 39268 | 8421 | 0 | 30805 | 120 | 40000.000 | 25.000 |
| Wire-O2 | interference | pipeline | 1 | 1 | 120 | 31392 | 31393 | 8428 | 0 | 22926 | 120 | 33000.000 | 30.303 |
| Wire-O2 | plasma | wait-each | 1 | 1 | 120 | 38600 | 38600 | 7758 | 0 | 30809 | 120 | 40000.000 | 25.000 |
| Wire-O2 | plasma | pipeline | 1 | 1 | 120 | 31349 | 31349 | 7778 | 0 | 23532 | 120 | 32999.983 | 30.303 |
| Dual-O2 | cellular | wait-each | 1 | 1 | 120 | 33020 | 33021 | 2180 | 0 | 30799 | 120 | 33999.992 | 29.412 |
| Dual-O2 | cellular | pipeline | 1 | 1 | 120 | 31397 | 31397 | 2174 | 0 | 29183 | 120 | 33000.000 | 30.303 |
| Dual-O2 | feedback | wait-each | 1 | 1 | 120 | 35251 | 35257 | 4393 | 0 | 30806 | 120 | 35999.050 | 27.779 |
| Dual-O2 | feedback | pipeline | 1 | 1 | 120 | 33926 | 33937 | 4396 | 0 | 29486 | 120 | 34999.150 | 28.572 |
| Dual-O2 | interference | wait-each | 1 | 1 | 120 | 35473 | 35473 | 4625 | 0 | 30810 | 120 | 37000.033 | 27.027 |
| Dual-O2 | interference | pipeline | 1 | 1 | 120 | 31142 | 31142 | 4649 | 0 | 26454 | 120 | 32000.000 | 31.250 |
| Dual-O2 | plasma | wait-each | 1 | 1 | 120 | 35138 | 35138 | 4294 | 0 | 30807 | 120 | 36000.000 | 27.778 |
| Dual-O2 | plasma | pipeline | 1 | 1 | 120 | 31120 | 31120 | 4277 | 0 | 26803 | 120 | 32000.000 | 31.250 |
| Prefetch16-O2 | cellular | wait-each | 1 | 1 | 120 | 33456 | 33456 | 2609 | 456 | 30805 | 120 | 35000.000 | 28.571 |
| Prefetch16-O2 | cellular | pipeline | 1 | 1 | 120 | 31014 | 31014 | 2605 | 457 | 28370 | 120 | 32000.008 | 31.250 |
| Prefetch16-O2 | feedback | wait-each | 1 | 1 | 120 | 32810 | 32810 | 1963 | 2992 | 30805 | 120 | 34000.000 | 29.412 |
| Prefetch16-O2 | feedback | pipeline | 1 | 1 | 120 | 30971 | 30971 | 1952 | 2994 | 28979 | 120 | 32000.000 | 31.250 |
| Prefetch16-O2 | interference | wait-each | 1 | 1 | 120 | 39268 | 39268 | 8424 | 0 | 30804 | 120 | 40000.000 | 25.000 |
| Prefetch16-O2 | interference | pipeline | 1 | 1 | 120 | 31393 | 31393 | 8429 | 0 | 22926 | 120 | 33000.000 | 30.303 |
| Prefetch16-O2 | plasma | wait-each | 1 | 1 | 120 | 38601 | 38601 | 7758 | 0 | 30804 | 120 | 40000.000 | 25.000 |
| Prefetch16-O2 | plasma | pipeline | 1 | 1 | 120 | 31349 | 31349 | 7778 | 0 | 23534 | 120 | 33000.000 | 30.303 |
| Prefetch8-O2 | cellular | wait-each | 3 | 3 | 360 | 33579 | 33579 | 2613 | 455 | 30890 | 360 | 35000.003 | 28.571 |
| Prefetch8-O2 | cellular | pipeline | 3 | 3 | 360 | 31035 | 31035 | 2615 | 455 | 28351 | 360 | 32000.006 | 31.250 |
| Prefetch8-O2 | feedback | wait-each | 3 | 3 | 360 | 32935 | 32935 | 1980 | 2992 | 30891 | 360 | 34000.000 | 29.412 |
| Prefetch8-O2 | feedback | pipeline | 3 | 3 | 360 | 31008 | 31008 | 1971 | 2993 | 28969 | 360 | 32000.000 | 31.250 |
| Prefetch8-O2 | interference | wait-each | 3 | 3 | 360 | 39392 | 39393 | 8438 | 0 | 30891 | 360 | 41000.000 | 24.390 |
| Prefetch8-O2 | interference | pipeline | 3 | 3 | 360 | 31220 | 31220 | 8449 | 0 | 22701 | 360 | 32000.000 | 31.250 |
| Prefetch8-O2 | plasma | wait-each | 3 | 3 | 360 | 38738 | 38738 | 7783 | 0 | 30896 | 360 | 40000.003 | 25.000 |
| Prefetch8-O2 | plasma | pipeline | 3 | 3 | 360 | 31191 | 31192 | 7786 | 0 | 23343 | 360 | 32000.000 | 31.250 |
| Prefetch4-O2 | cellular | wait-each | 1 | 1 | 120 | 33823 | 33823 | 2651 | 455 | 31046 | 120 | 35000.000 | 28.571 |
| Prefetch4-O2 | cellular | pipeline | 1 | 1 | 120 | 31180 | 31180 | 2653 | 455 | 28405 | 120 | 32000.000 | 31.250 |
| Prefetch4-O2 | feedback | wait-each | 1 | 1 | 120 | 33190 | 33191 | 2021 | 2992 | 31053 | 120 | 34000.000 | 29.412 |
| Prefetch4-O2 | feedback | pipeline | 1 | 1 | 120 | 31169 | 31169 | 2009 | 2992 | 29049 | 120 | 32000.000 | 31.250 |
| Prefetch4-O2 | interference | wait-each | 1 | 1 | 120 | 39656 | 39656 | 8480 | 0 | 31061 | 120 | 41000.000 | 24.390 |
| Prefetch4-O2 | interference | pipeline | 1 | 1 | 120 | 31269 | 31269 | 8469 | 0 | 22683 | 120 | 32000.000 | 31.250 |
| Prefetch4-O2 | plasma | wait-each | 1 | 1 | 120 | 38980 | 38980 | 7810 | 0 | 31049 | 120 | 40000.000 | 25.000 |
| Prefetch4-O2 | plasma | pipeline | 1 | 1 | 120 | 31267 | 31267 | 7795 | 0 | 23352 | 120 | 32000.000 | 31.250 |

## Pooled isolated kernels

| group | kernel | size_index | rep | n | median_us | p95_us | p99_us |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Reference-O2 | blend-packed | 0 | 0 | 768 | 118 | 118 | 118 |
| Reference-O2 | blend-packed | 1 | 0 | 768 | 470 | 470 | 470 |
| Reference-O2 | blend-reference | 0 | 0 | 768 | 156 | 156 | 156 |
| Reference-O2 | blend-reference | 1 | 0 | 768 | 620 | 620 | 620 |
| Reference-O2 | cellular-bits | 0 | 0 | 768 | 80 | 80 | 80 |
| Reference-O2 | cellular-bits | 1 | 0 | 768 | 292 | 292 | 292 |
| Reference-O2 | cellular-packed-matched | 0 | 0 | 768 | 1494 | 1496 | 1496 |
| Reference-O2 | cellular-packed-matched | 1 | 0 | 768 | 5966 | 5982 | 5983 |
| Reference-O2 | feedback-reference | 0 | 0 | 768 | 636 | 664 | 664 |
| Reference-O2 | feedback-reference | 1 | 0 | 768 | 2532 | 2644 | 2645 |
| Reference-O2 | feedback-rolling | 0 | 0 | 768 | 441 | 487 | 487 |
| Reference-O2 | feedback-rolling | 1 | 0 | 768 | 1738 | 1925 | 1925 |
| Reference-O2 | rgb565-fast | 0 | 0 | 768 | 130 | 130 | 130 |
| Reference-O2 | rgb565-fast | 1 | 0 | 768 | 515 | 515 | 515 |
| Reference-O2 | rgb565-reference | 0 | 0 | 768 | 119 | 119 | 119 |
| Reference-O2 | rgb565-reference | 1 | 0 | 768 | 472 | 472 | 472 |
| Reference-O2 | rgb565-wire | 0 | 0 | 768 | 130 | 130 | 130 |
| Reference-O2 | rgb565-wire | 1 | 0 | 768 | 515 | 515 | 515 |
| Wire-O2 | blend-packed | 0 | 0 | 768 | 118 | 118 | 118 |
| Wire-O2 | blend-packed | 1 | 0 | 768 | 470 | 470 | 470 |
| Wire-O2 | blend-reference | 0 | 0 | 768 | 155 | 155 | 155 |
| Wire-O2 | blend-reference | 1 | 0 | 768 | 619 | 619 | 619 |
| Wire-O2 | cellular-bits | 0 | 0 | 768 | 80 | 80 | 80 |
| Wire-O2 | cellular-bits | 1 | 0 | 768 | 292 | 292 | 292 |
| Wire-O2 | cellular-packed-matched | 0 | 0 | 768 | 1493 | 1495 | 1496 |
| Wire-O2 | cellular-packed-matched | 1 | 0 | 768 | 5965 | 5981 | 5983 |
| Wire-O2 | feedback-reference | 0 | 0 | 768 | 636 | 663 | 663 |
| Wire-O2 | feedback-reference | 1 | 0 | 768 | 2532 | 2644 | 2644 |
| Wire-O2 | feedback-rolling | 0 | 0 | 768 | 440 | 486 | 486 |
| Wire-O2 | feedback-rolling | 1 | 0 | 768 | 1738 | 1925 | 1925 |
| Wire-O2 | rgb565-fast | 0 | 0 | 768 | 129 | 129 | 129 |
| Wire-O2 | rgb565-fast | 1 | 0 | 768 | 514 | 514 | 514 |
| Wire-O2 | rgb565-reference | 0 | 0 | 768 | 118 | 118 | 118 |
| Wire-O2 | rgb565-reference | 1 | 0 | 768 | 471 | 471 | 471 |
| Wire-O2 | rgb565-wire | 0 | 0 | 768 | 129 | 129 | 129 |
| Wire-O2 | rgb565-wire | 1 | 0 | 768 | 514 | 514 | 514 |
| Dual-O2 | blend-packed | 0 | 0 | 768 | 118 | 118 | 118 |
| Dual-O2 | blend-packed | 1 | 0 | 768 | 470 | 470 | 470 |
| Dual-O2 | blend-reference | 0 | 0 | 768 | 156 | 156 | 156 |
| Dual-O2 | blend-reference | 1 | 0 | 768 | 620 | 620 | 620 |
| Dual-O2 | cellular-bits | 0 | 0 | 768 | 80 | 80 | 80 |
| Dual-O2 | cellular-bits | 1 | 0 | 768 | 292 | 292 | 292 |
| Dual-O2 | cellular-packed-matched | 0 | 0 | 768 | 1494 | 1495 | 1496 |
| Dual-O2 | cellular-packed-matched | 1 | 0 | 768 | 5965 | 5982 | 5983 |
| Dual-O2 | feedback-reference | 0 | 0 | 768 | 636 | 664 | 664 |
| Dual-O2 | feedback-reference | 1 | 0 | 768 | 2532 | 2644 | 2644 |
| Dual-O2 | feedback-rolling | 0 | 0 | 768 | 441 | 486 | 486 |
| Dual-O2 | feedback-rolling | 1 | 0 | 768 | 1738 | 1925 | 1925 |
| Dual-O2 | rgb565-fast | 0 | 0 | 768 | 129 | 129 | 129 |
| Dual-O2 | rgb565-fast | 1 | 0 | 768 | 515 | 515 | 515 |
| Dual-O2 | rgb565-reference | 0 | 0 | 768 | 119 | 119 | 119 |
| Dual-O2 | rgb565-reference | 1 | 0 | 768 | 472 | 472 | 472 |
| Dual-O2 | rgb565-wire | 0 | 0 | 768 | 129 | 129 | 129 |
| Dual-O2 | rgb565-wire | 1 | 0 | 768 | 515 | 515 | 515 |
| Prefetch16-O2 | blend-packed | 0 | 0 | 768 | 118 | 118 | 118 |
| Prefetch16-O2 | blend-packed | 1 | 0 | 768 | 470 | 470 | 470 |
| Prefetch16-O2 | blend-reference | 0 | 0 | 768 | 155 | 155 | 155 |
| Prefetch16-O2 | blend-reference | 1 | 0 | 768 | 619 | 619 | 619 |
| Prefetch16-O2 | cellular-bits | 0 | 0 | 768 | 80 | 80 | 80 |
| Prefetch16-O2 | cellular-bits | 1 | 0 | 768 | 292 | 292 | 292 |
| Prefetch16-O2 | cellular-packed-matched | 0 | 0 | 768 | 1493 | 1495 | 1496 |
| Prefetch16-O2 | cellular-packed-matched | 1 | 0 | 768 | 5965 | 5982 | 5983 |
| Prefetch16-O2 | feedback-reference | 0 | 0 | 768 | 636 | 663 | 663 |
| Prefetch16-O2 | feedback-reference | 1 | 0 | 768 | 2532 | 2644 | 2644 |
| Prefetch16-O2 | feedback-rolling | 0 | 0 | 768 | 441 | 486 | 486 |
| Prefetch16-O2 | feedback-rolling | 1 | 0 | 768 | 1738 | 1925 | 1925 |
| Prefetch16-O2 | rgb565-fast | 0 | 0 | 768 | 129 | 129 | 129 |
| Prefetch16-O2 | rgb565-fast | 1 | 0 | 768 | 514 | 514 | 514 |
| Prefetch16-O2 | rgb565-reference | 0 | 0 | 768 | 118 | 118 | 118 |
| Prefetch16-O2 | rgb565-reference | 1 | 0 | 768 | 471 | 471 | 471 |
| Prefetch16-O2 | rgb565-wire | 0 | 0 | 768 | 129 | 129 | 129 |
| Prefetch16-O2 | rgb565-wire | 1 | 0 | 768 | 514 | 514 | 514 |
| Prefetch8-O2 | blend-packed | 0 | 0 | 2304 | 118 | 118 | 118 |
| Prefetch8-O2 | blend-packed | 1 | 0 | 2304 | 470 | 470 | 470 |
| Prefetch8-O2 | blend-reference | 0 | 0 | 2304 | 155 | 156 | 156 |
| Prefetch8-O2 | blend-reference | 1 | 0 | 2304 | 619 | 620 | 620 |
| Prefetch8-O2 | cellular-bits | 0 | 0 | 2304 | 80 | 80 | 80 |
| Prefetch8-O2 | cellular-bits | 1 | 0 | 2304 | 292 | 292 | 292 |
| Prefetch8-O2 | cellular-packed-matched | 0 | 0 | 2304 | 1493 | 1495 | 1496 |
| Prefetch8-O2 | cellular-packed-matched | 1 | 0 | 2304 | 5965 | 5981 | 5983 |
| Prefetch8-O2 | feedback-reference | 0 | 0 | 2304 | 636 | 664 | 664 |
| Prefetch8-O2 | feedback-reference | 1 | 0 | 2304 | 2532 | 2644 | 2644 |
| Prefetch8-O2 | feedback-rolling | 0 | 0 | 2304 | 440 | 486 | 486 |
| Prefetch8-O2 | feedback-rolling | 1 | 0 | 2304 | 1738 | 1925 | 1925 |
| Prefetch8-O2 | rgb565-fast | 0 | 0 | 2304 | 129 | 129 | 129 |
| Prefetch8-O2 | rgb565-fast | 1 | 0 | 2304 | 515 | 515 | 515 |
| Prefetch8-O2 | rgb565-reference | 0 | 0 | 2304 | 118 | 119 | 119 |
| Prefetch8-O2 | rgb565-reference | 1 | 0 | 2304 | 472 | 472 | 472 |
| Prefetch8-O2 | rgb565-wire | 0 | 0 | 2304 | 129 | 129 | 129 |
| Prefetch8-O2 | rgb565-wire | 1 | 0 | 2304 | 515 | 515 | 515 |
| Prefetch4-O2 | blend-packed | 0 | 0 | 768 | 118 | 118 | 118 |
| Prefetch4-O2 | blend-packed | 1 | 0 | 768 | 470 | 470 | 470 |
| Prefetch4-O2 | blend-reference | 0 | 0 | 768 | 156 | 156 | 156 |
| Prefetch4-O2 | blend-reference | 1 | 0 | 768 | 620 | 620 | 620 |
| Prefetch4-O2 | cellular-bits | 0 | 0 | 768 | 80 | 80 | 80 |
| Prefetch4-O2 | cellular-bits | 1 | 0 | 768 | 292 | 292 | 292 |
| Prefetch4-O2 | cellular-packed-matched | 0 | 0 | 768 | 1494 | 1495 | 1496 |
| Prefetch4-O2 | cellular-packed-matched | 1 | 0 | 768 | 5965 | 5982 | 5983 |
| Prefetch4-O2 | feedback-reference | 0 | 0 | 768 | 636 | 664 | 664 |
| Prefetch4-O2 | feedback-reference | 1 | 0 | 768 | 2532 | 2644 | 2644 |
| Prefetch4-O2 | feedback-rolling | 0 | 0 | 768 | 441 | 486 | 486 |
| Prefetch4-O2 | feedback-rolling | 1 | 0 | 768 | 1738 | 1925 | 1925 |
| Prefetch4-O2 | rgb565-fast | 0 | 0 | 768 | 129 | 129 | 129 |
| Prefetch4-O2 | rgb565-fast | 1 | 0 | 768 | 515 | 515 | 515 |
| Prefetch4-O2 | rgb565-reference | 0 | 0 | 768 | 119 | 119 | 119 |
| Prefetch4-O2 | rgb565-reference | 1 | 0 | 768 | 472 | 472 | 472 |
| Prefetch4-O2 | rgb565-wire | 0 | 0 | 768 | 129 | 129 | 129 |
| Prefetch4-O2 | rgb565-wire | 1 | 0 | 768 | 515 | 515 | 515 |

The full pooled scope summaries are in `scenes.csv` and `kernels.csv`. `pipeline-cadence.png` plots mean-interval FPS for pipeline strategy across plasma, interference, cellular, and feedback.
