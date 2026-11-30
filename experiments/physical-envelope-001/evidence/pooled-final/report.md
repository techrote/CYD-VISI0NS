# Pooled physical envelope report

Each group pools only distinct, complete, SHA-verified captures with one fresh REBOOT before SCENES and no STRESS before SCENES. Firmware SHA, source digest, CPU/flash identity, and full raw MODE/SCENE_CONTEXT must match within a group. Different group labels remain separate versions.

Timing percentiles use nearest rank; p99 is blank until n ≥ 100. Scene FPS is 1,000,000 divided by the pooled mean FRI interval. FRB background span overlaps the retained frame and is not additive or a CPU occupancy measure.

## Groups and provenance

| group | capture_count | boot_count | firmware_sha256 | source_digest | model | revision | cores | cpu_mhz | flash_bytes | flash_hz | mode | rows | dual_gen | background_sim |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| O2-reference | 1 | 1 | 53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 0 | 16 | 0 | 0 |
| O2-wire | 1 | 1 | 53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 2 | 16 | 0 | 0 |
| O2-split | 1 | 1 | 53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 3 | 16 | 1 | 0 |
| O2-rows8 | 1 | 1 | 53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 4 | 8 | 0 | 0 |
| O2-prefetch16 | 1 | 1 | 53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 5 | 16 | 0 | 1 |
| O2-prefetch8 | 3 | 3 | 53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 5 | 8 | 0 | 1 |
| O2-prefetch4 | 1 | 1 | 53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 5 | 4 | 0 | 1 |
| O3-reference | 1 | 1 | 7cc486fafaf64b618f4401c3b86d2607979aab838814d68a419e3d78f06a1ea0 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 0 | 16 | 0 | 0 |
| O3-wire | 1 | 1 | 7cc486fafaf64b618f4401c3b86d2607979aab838814d68a419e3d78f06a1ea0 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 2 | 16 | 0 | 0 |
| O3-split | 1 | 1 | 7cc486fafaf64b618f4401c3b86d2607979aab838814d68a419e3d78f06a1ea0 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 3 | 16 | 1 | 0 |
| O3-rows8 | 1 | 1 | 7cc486fafaf64b618f4401c3b86d2607979aab838814d68a419e3d78f06a1ea0 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 4 | 8 | 0 | 0 |
| O3-prefetch16 | 1 | 1 | 7cc486fafaf64b618f4401c3b86d2607979aab838814d68a419e3d78f06a1ea0 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 5 | 16 | 0 | 1 |
| O3-prefetch8 | 3 | 3 | 7cc486fafaf64b618f4401c3b86d2607979aab838814d68a419e3d78f06a1ea0 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 5 | 8 | 0 | 1 |

## Scene timings

| group | scene | strategy | capture_count | boot_count | frame_n | frame_median_us | frame_p95_us | compute_median_us | background_median_us | submit_wait_median_us | interpresent_n | interpresent_mean_us | end_to_end_fps_mean_interval |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| O2-reference | cellular | wait-each | 1 | 1 | 120 | 47912 | 47914 | 16461 | 0 | 31411 | 120 | 48999.833 | 20.408 |
| O2-reference | cellular | pipeline | 1 | 1 | 120 | 44881 | 44886 | 16468 | 0 | 28375 | 120 | 45999.942 | 21.739 |
| O2-reference | feedback | wait-each | 1 | 1 | 120 | 38814 | 38814 | 7367 | 0 | 31405 | 120 | 39999.425 | 25.000 |
| O2-reference | feedback | pipeline | 1 | 1 | 120 | 35789 | 35791 | 7372 | 0 | 28376 | 120 | 36999.500 | 27.027 |
| O2-reference | interference | wait-each | 1 | 1 | 120 | 39531 | 39531 | 8092 | 0 | 31403 | 120 | 41000.000 | 24.390 |
| O2-reference | interference | pipeline | 1 | 1 | 120 | 36515 | 36515 | 8086 | 0 | 28393 | 120 | 38000.000 | 26.316 |
| O2-reference | plasma | wait-each | 1 | 1 | 120 | 38562 | 38562 | 7127 | 0 | 31397 | 120 | 40000.000 | 25.000 |
| O2-reference | plasma | pipeline | 1 | 1 | 120 | 35541 | 35541 | 7125 | 0 | 28383 | 120 | 37000.000 | 27.027 |
| O2-wire | cellular | wait-each | 1 | 1 | 120 | 33896 | 33896 | 3053 | 0 | 30808 | 120 | 35000.000 | 28.571 |
| O2-wire | cellular | pipeline | 1 | 1 | 120 | 31454 | 31454 | 3054 | 0 | 28365 | 120 | 33000.000 | 30.303 |
| O2-wire | feedback | wait-each | 1 | 1 | 120 | 35802 | 35813 | 4952 | 0 | 30805 | 120 | 36999.075 | 27.028 |
| O2-wire | feedback | pipeline | 1 | 1 | 120 | 33961 | 33973 | 4941 | 0 | 28979 | 120 | 34999.050 | 28.572 |
| O2-wire | interference | wait-each | 1 | 1 | 120 | 39268 | 39268 | 8421 | 0 | 30805 | 120 | 40000.000 | 25.000 |
| O2-wire | interference | pipeline | 1 | 1 | 120 | 31392 | 31393 | 8428 | 0 | 22926 | 120 | 33000.000 | 30.303 |
| O2-wire | plasma | wait-each | 1 | 1 | 120 | 38600 | 38600 | 7758 | 0 | 30809 | 120 | 40000.000 | 25.000 |
| O2-wire | plasma | pipeline | 1 | 1 | 120 | 31349 | 31349 | 7778 | 0 | 23532 | 120 | 32999.983 | 30.303 |
| O2-split | cellular | wait-each | 1 | 1 | 120 | 33020 | 33021 | 2180 | 0 | 30799 | 120 | 33999.992 | 29.412 |
| O2-split | cellular | pipeline | 1 | 1 | 120 | 31397 | 31397 | 2174 | 0 | 29183 | 120 | 33000.000 | 30.303 |
| O2-split | feedback | wait-each | 1 | 1 | 120 | 35251 | 35257 | 4393 | 0 | 30806 | 120 | 35999.050 | 27.779 |
| O2-split | feedback | pipeline | 1 | 1 | 120 | 33926 | 33937 | 4396 | 0 | 29486 | 120 | 34999.150 | 28.572 |
| O2-split | interference | wait-each | 1 | 1 | 120 | 35473 | 35473 | 4625 | 0 | 30810 | 120 | 37000.033 | 27.027 |
| O2-split | interference | pipeline | 1 | 1 | 120 | 31142 | 31142 | 4649 | 0 | 26454 | 120 | 32000.000 | 31.250 |
| O2-split | plasma | wait-each | 1 | 1 | 120 | 35138 | 35138 | 4294 | 0 | 30807 | 120 | 36000.000 | 27.778 |
| O2-split | plasma | pipeline | 1 | 1 | 120 | 31120 | 31120 | 4277 | 0 | 26803 | 120 | 32000.000 | 31.250 |
| O2-rows8 | cellular | wait-each | 1 | 1 | 120 | 34019 | 34019 | 3066 | 0 | 30895 | 120 | 35000.000 | 28.571 |
| O2-rows8 | cellular | pipeline | 1 | 1 | 120 | 31468 | 31468 | 3065 | 0 | 28340 | 120 | 33000.000 | 30.303 |
| O2-rows8 | feedback | wait-each | 1 | 1 | 120 | 35925 | 35937 | 4967 | 0 | 30889 | 120 | 36999.242 | 27.028 |
| O2-rows8 | feedback | pipeline | 1 | 1 | 120 | 34004 | 34008 | 4962 | 0 | 28971 | 120 | 34999.225 | 28.572 |
| O2-rows8 | interference | wait-each | 1 | 1 | 120 | 39392 | 39393 | 8441 | 0 | 30889 | 120 | 41000.000 | 24.390 |
| O2-rows8 | interference | pipeline | 1 | 1 | 120 | 31220 | 31220 | 8446 | 0 | 22702 | 120 | 32000.000 | 31.250 |
| O2-rows8 | plasma | wait-each | 1 | 1 | 120 | 38737 | 38737 | 7797 | 0 | 30889 | 120 | 40000.008 | 25.000 |
| O2-rows8 | plasma | pipeline | 1 | 1 | 120 | 31191 | 31191 | 7781 | 0 | 23342 | 120 | 32000.000 | 31.250 |
| O2-prefetch16 | cellular | wait-each | 1 | 1 | 120 | 33456 | 33456 | 2609 | 456 | 30805 | 120 | 35000.000 | 28.571 |
| O2-prefetch16 | cellular | pipeline | 1 | 1 | 120 | 31014 | 31014 | 2605 | 457 | 28370 | 120 | 32000.008 | 31.250 |
| O2-prefetch16 | feedback | wait-each | 1 | 1 | 120 | 32810 | 32810 | 1963 | 2992 | 30805 | 120 | 34000.000 | 29.412 |
| O2-prefetch16 | feedback | pipeline | 1 | 1 | 120 | 30971 | 30971 | 1952 | 2994 | 28979 | 120 | 32000.000 | 31.250 |
| O2-prefetch16 | interference | wait-each | 1 | 1 | 120 | 39268 | 39268 | 8424 | 0 | 30804 | 120 | 40000.000 | 25.000 |
| O2-prefetch16 | interference | pipeline | 1 | 1 | 120 | 31393 | 31393 | 8429 | 0 | 22926 | 120 | 33000.000 | 30.303 |
| O2-prefetch16 | plasma | wait-each | 1 | 1 | 120 | 38601 | 38601 | 7758 | 0 | 30804 | 120 | 40000.000 | 25.000 |
| O2-prefetch16 | plasma | pipeline | 1 | 1 | 120 | 31349 | 31349 | 7778 | 0 | 23534 | 120 | 33000.000 | 30.303 |
| O2-prefetch8 | cellular | wait-each | 3 | 3 | 360 | 33579 | 33579 | 2613 | 455 | 30890 | 360 | 35000.003 | 28.571 |
| O2-prefetch8 | cellular | pipeline | 3 | 3 | 360 | 31035 | 31035 | 2615 | 455 | 28351 | 360 | 32000.006 | 31.250 |
| O2-prefetch8 | feedback | wait-each | 3 | 3 | 360 | 32935 | 32935 | 1980 | 2992 | 30891 | 360 | 34000.000 | 29.412 |
| O2-prefetch8 | feedback | pipeline | 3 | 3 | 360 | 31008 | 31008 | 1971 | 2993 | 28969 | 360 | 32000.000 | 31.250 |
| O2-prefetch8 | interference | wait-each | 3 | 3 | 360 | 39392 | 39393 | 8438 | 0 | 30891 | 360 | 41000.000 | 24.390 |
| O2-prefetch8 | interference | pipeline | 3 | 3 | 360 | 31220 | 31220 | 8449 | 0 | 22701 | 360 | 32000.000 | 31.250 |
| O2-prefetch8 | plasma | wait-each | 3 | 3 | 360 | 38738 | 38738 | 7783 | 0 | 30896 | 360 | 40000.003 | 25.000 |
| O2-prefetch8 | plasma | pipeline | 3 | 3 | 360 | 31191 | 31192 | 7786 | 0 | 23343 | 360 | 32000.000 | 31.250 |
| O2-prefetch4 | cellular | wait-each | 1 | 1 | 120 | 33823 | 33823 | 2651 | 455 | 31046 | 120 | 35000.000 | 28.571 |
| O2-prefetch4 | cellular | pipeline | 1 | 1 | 120 | 31180 | 31180 | 2653 | 455 | 28405 | 120 | 32000.000 | 31.250 |
| O2-prefetch4 | feedback | wait-each | 1 | 1 | 120 | 33190 | 33191 | 2021 | 2992 | 31053 | 120 | 34000.000 | 29.412 |
| O2-prefetch4 | feedback | pipeline | 1 | 1 | 120 | 31169 | 31169 | 2009 | 2992 | 29049 | 120 | 32000.000 | 31.250 |
| O2-prefetch4 | interference | wait-each | 1 | 1 | 120 | 39656 | 39656 | 8480 | 0 | 31061 | 120 | 41000.000 | 24.390 |
| O2-prefetch4 | interference | pipeline | 1 | 1 | 120 | 31269 | 31269 | 8469 | 0 | 22683 | 120 | 32000.000 | 31.250 |
| O2-prefetch4 | plasma | wait-each | 1 | 1 | 120 | 38980 | 38980 | 7810 | 0 | 31049 | 120 | 40000.000 | 25.000 |
| O2-prefetch4 | plasma | pipeline | 1 | 1 | 120 | 31267 | 31267 | 7795 | 0 | 23352 | 120 | 32000.000 | 31.250 |
| O3-reference | cellular | wait-each | 1 | 1 | 120 | 47104 | 47106 | 15667 | 0 | 31403 | 120 | 47999.992 | 20.833 |
| O3-reference | cellular | pipeline | 1 | 1 | 120 | 44080 | 44086 | 15659 | 0 | 28383 | 120 | 45000.042 | 22.222 |
| O3-reference | feedback | wait-each | 1 | 1 | 120 | 38822 | 38824 | 7376 | 0 | 31406 | 120 | 40000.300 | 25.000 |
| O3-reference | feedback | pipeline | 1 | 1 | 120 | 35807 | 35807 | 7382 | 0 | 28384 | 120 | 37000.525 | 27.027 |
| O3-reference | interference | wait-each | 1 | 1 | 120 | 41300 | 41300 | 9740 | 0 | 31522 | 120 | 42000.000 | 23.810 |
| O3-reference | interference | pipeline | 1 | 1 | 120 | 38289 | 38289 | 9754 | 0 | 28495 | 120 | 39000.000 | 25.641 |
| O3-reference | plasma | wait-each | 1 | 1 | 120 | 40159 | 40159 | 8716 | 0 | 31411 | 120 | 41000.000 | 24.390 |
| O3-reference | plasma | pipeline | 1 | 1 | 120 | 37149 | 37149 | 8719 | 0 | 28393 | 120 | 38000.000 | 26.316 |
| O3-wire | cellular | wait-each | 1 | 1 | 120 | 33967 | 33968 | 3126 | 0 | 30808 | 120 | 35000.000 | 28.571 |
| O3-wire | cellular | pipeline | 1 | 1 | 120 | 31457 | 31457 | 3133 | 0 | 28292 | 120 | 32000.000 | 31.250 |
| O3-wire | feedback | wait-each | 1 | 1 | 120 | 35795 | 35796 | 4944 | 0 | 30815 | 120 | 36999.992 | 27.027 |
| O3-wire | feedback | pipeline | 1 | 1 | 120 | 33955 | 33955 | 4941 | 0 | 28980 | 120 | 34999.983 | 28.571 |
| O3-wire | interference | wait-each | 1 | 1 | 120 | 39267 | 39268 | 8427 | 0 | 30806 | 120 | 40000.000 | 25.000 |
| O3-wire | interference | pipeline | 1 | 1 | 120 | 31392 | 31392 | 8430 | 0 | 22928 | 120 | 32000.000 | 31.250 |
| O3-wire | plasma | wait-each | 1 | 1 | 120 | 38600 | 38600 | 7758 | 0 | 30807 | 120 | 39000.000 | 25.641 |
| O3-wire | plasma | pipeline | 1 | 1 | 120 | 31348 | 31348 | 7777 | 0 | 23537 | 120 | 32000.000 | 31.250 |
| O3-split | cellular | wait-each | 1 | 1 | 120 | 33056 | 33056 | 2203 | 0 | 30812 | 120 | 34000.000 | 29.412 |
| O3-split | cellular | pipeline | 1 | 1 | 120 | 31397 | 31397 | 2210 | 0 | 29148 | 120 | 32000.000 | 31.250 |
| O3-split | feedback | wait-each | 1 | 1 | 120 | 35227 | 35227 | 4384 | 0 | 30806 | 120 | 35999.975 | 27.778 |
| O3-split | feedback | pipeline | 1 | 1 | 120 | 33911 | 33911 | 4384 | 0 | 29490 | 120 | 34999.992 | 28.571 |
| O3-split | interference | wait-each | 1 | 1 | 120 | 35534 | 35537 | 4691 | 0 | 30803 | 120 | 35999.925 | 27.778 |
| O3-split | interference | pipeline | 1 | 1 | 120 | 31150 | 31151 | 4673 | 0 | 26444 | 120 | 32000.000 | 31.250 |
| O3-split | plasma | wait-each | 1 | 1 | 120 | 35129 | 35129 | 4286 | 0 | 30803 | 120 | 36000.000 | 27.778 |
| O3-split | plasma | pipeline | 1 | 1 | 120 | 31119 | 31119 | 4295 | 0 | 26789 | 120 | 32000.000 | 31.250 |
| O3-rows8 | cellular | wait-each | 1 | 1 | 120 | 34098 | 34098 | 3142 | 0 | 30889 | 120 | 35000.000 | 28.571 |
| O3-rows8 | cellular | pipeline | 1 | 1 | 120 | 31469 | 31469 | 3144 | 0 | 28259 | 120 | 32000.025 | 31.250 |
| O3-rows8 | feedback | wait-each | 1 | 1 | 120 | 35918 | 35919 | 4964 | 0 | 30889 | 120 | 37000.000 | 27.027 |
| O3-rows8 | feedback | pipeline | 1 | 1 | 120 | 33991 | 33997 | 4957 | 0 | 28972 | 120 | 35000.000 | 28.571 |
| O3-rows8 | interference | wait-each | 1 | 1 | 120 | 39392 | 39392 | 8442 | 0 | 30888 | 120 | 40000.000 | 25.000 |
| O3-rows8 | interference | pipeline | 1 | 1 | 120 | 31219 | 31219 | 8447 | 0 | 22702 | 120 | 32000.000 | 31.250 |
| O3-rows8 | plasma | wait-each | 1 | 1 | 120 | 38737 | 38738 | 7782 | 0 | 30885 | 120 | 40000.000 | 25.000 |
| O3-rows8 | plasma | pipeline | 1 | 1 | 120 | 31191 | 31191 | 7784 | 0 | 23343 | 120 | 32000.000 | 31.250 |
| O3-prefetch16 | cellular | wait-each | 1 | 1 | 120 | 33547 | 33547 | 2689 | 449 | 30812 | 120 | 34000.000 | 29.412 |
| O3-prefetch16 | cellular | pipeline | 1 | 1 | 120 | 31031 | 31031 | 2688 | 450 | 28301 | 120 | 32000.000 | 31.250 |
| O3-prefetch16 | feedback | wait-each | 1 | 1 | 120 | 32822 | 32823 | 1970 | 2614 | 30807 | 120 | 34000.000 | 29.412 |
| O3-prefetch16 | feedback | pipeline | 1 | 1 | 120 | 30983 | 30983 | 1964 | 2615 | 28975 | 120 | 32000.200 | 31.250 |
| O3-prefetch16 | interference | wait-each | 1 | 1 | 120 | 39268 | 39269 | 8425 | 0 | 30802 | 120 | 40000.000 | 25.000 |
| O3-prefetch16 | interference | pipeline | 1 | 1 | 120 | 31393 | 31393 | 8429 | 0 | 22924 | 120 | 32000.000 | 31.250 |
| O3-prefetch16 | plasma | wait-each | 1 | 1 | 120 | 38601 | 38601 | 7757 | 0 | 30804 | 120 | 39000.000 | 25.641 |
| O3-prefetch16 | plasma | pipeline | 1 | 1 | 120 | 31349 | 31349 | 7777 | 0 | 23534 | 120 | 32000.000 | 31.250 |
| O3-prefetch8 | cellular | wait-each | 3 | 3 | 360 | 33671 | 33671 | 2707 | 447 | 30895 | 360 | 35000.003 | 28.571 |
| O3-prefetch8 | cellular | pipeline | 3 | 3 | 360 | 31042 | 31043 | 2706 | 448 | 28267 | 360 | 32000.000 | 31.250 |
| O3-prefetch8 | feedback | wait-each | 3 | 3 | 360 | 32946 | 32947 | 1983 | 2613 | 30894 | 360 | 33999.983 | 29.412 |
| O3-prefetch8 | feedback | pipeline | 3 | 3 | 360 | 31018 | 31019 | 1975 | 2614 | 28973 | 360 | 32000.003 | 31.250 |
| O3-prefetch8 | interference | wait-each | 3 | 3 | 360 | 39393 | 39393 | 8439 | 0 | 30889 | 360 | 40000.000 | 25.000 |
| O3-prefetch8 | interference | pipeline | 3 | 3 | 360 | 31219 | 31220 | 8448 | 0 | 22707 | 360 | 32000.000 | 31.250 |
| O3-prefetch8 | plasma | wait-each | 3 | 3 | 360 | 38738 | 38738 | 7791 | 0 | 30892 | 360 | 40000.000 | 25.000 |
| O3-prefetch8 | plasma | pipeline | 3 | 3 | 360 | 31192 | 31192 | 7786 | 0 | 23345 | 360 | 32000.000 | 31.250 |

## Pooled isolated kernels

| group | kernel | size_index | rep | n | median_us | p95_us | p99_us |
| --- | --- | --- | --- | --- | --- | --- | --- |
| O2-reference | blend-packed | 0 | 0 | 768 | 118 | 118 | 118 |
| O2-reference | blend-packed | 1 | 0 | 768 | 470 | 470 | 470 |
| O2-reference | blend-reference | 0 | 0 | 768 | 156 | 156 | 156 |
| O2-reference | blend-reference | 1 | 0 | 768 | 620 | 620 | 620 |
| O2-reference | cellular-bits | 0 | 0 | 768 | 80 | 80 | 80 |
| O2-reference | cellular-bits | 1 | 0 | 768 | 292 | 292 | 292 |
| O2-reference | cellular-packed-matched | 0 | 0 | 768 | 1494 | 1496 | 1496 |
| O2-reference | cellular-packed-matched | 1 | 0 | 768 | 5966 | 5982 | 5983 |
| O2-reference | feedback-reference | 0 | 0 | 768 | 636 | 664 | 664 |
| O2-reference | feedback-reference | 1 | 0 | 768 | 2532 | 2644 | 2645 |
| O2-reference | feedback-rolling | 0 | 0 | 768 | 441 | 487 | 487 |
| O2-reference | feedback-rolling | 1 | 0 | 768 | 1738 | 1925 | 1925 |
| O2-reference | rgb565-fast | 0 | 0 | 768 | 130 | 130 | 130 |
| O2-reference | rgb565-fast | 1 | 0 | 768 | 515 | 515 | 515 |
| O2-reference | rgb565-reference | 0 | 0 | 768 | 119 | 119 | 119 |
| O2-reference | rgb565-reference | 1 | 0 | 768 | 472 | 472 | 472 |
| O2-reference | rgb565-wire | 0 | 0 | 768 | 130 | 130 | 130 |
| O2-reference | rgb565-wire | 1 | 0 | 768 | 515 | 515 | 515 |
| O2-wire | blend-packed | 0 | 0 | 768 | 118 | 118 | 118 |
| O2-wire | blend-packed | 1 | 0 | 768 | 470 | 470 | 470 |
| O2-wire | blend-reference | 0 | 0 | 768 | 155 | 155 | 155 |
| O2-wire | blend-reference | 1 | 0 | 768 | 619 | 619 | 619 |
| O2-wire | cellular-bits | 0 | 0 | 768 | 80 | 80 | 80 |
| O2-wire | cellular-bits | 1 | 0 | 768 | 292 | 292 | 292 |
| O2-wire | cellular-packed-matched | 0 | 0 | 768 | 1493 | 1495 | 1496 |
| O2-wire | cellular-packed-matched | 1 | 0 | 768 | 5965 | 5981 | 5983 |
| O2-wire | feedback-reference | 0 | 0 | 768 | 636 | 663 | 663 |
| O2-wire | feedback-reference | 1 | 0 | 768 | 2532 | 2644 | 2644 |
| O2-wire | feedback-rolling | 0 | 0 | 768 | 440 | 486 | 486 |
| O2-wire | feedback-rolling | 1 | 0 | 768 | 1738 | 1925 | 1925 |
| O2-wire | rgb565-fast | 0 | 0 | 768 | 129 | 129 | 129 |
| O2-wire | rgb565-fast | 1 | 0 | 768 | 514 | 514 | 514 |
| O2-wire | rgb565-reference | 0 | 0 | 768 | 118 | 118 | 118 |
| O2-wire | rgb565-reference | 1 | 0 | 768 | 471 | 471 | 471 |
| O2-wire | rgb565-wire | 0 | 0 | 768 | 129 | 129 | 129 |
| O2-wire | rgb565-wire | 1 | 0 | 768 | 514 | 514 | 514 |
| O2-split | blend-packed | 0 | 0 | 768 | 118 | 118 | 118 |
| O2-split | blend-packed | 1 | 0 | 768 | 470 | 470 | 470 |
| O2-split | blend-reference | 0 | 0 | 768 | 156 | 156 | 156 |
| O2-split | blend-reference | 1 | 0 | 768 | 620 | 620 | 620 |
| O2-split | cellular-bits | 0 | 0 | 768 | 80 | 80 | 80 |
| O2-split | cellular-bits | 1 | 0 | 768 | 292 | 292 | 292 |
| O2-split | cellular-packed-matched | 0 | 0 | 768 | 1494 | 1495 | 1496 |
| O2-split | cellular-packed-matched | 1 | 0 | 768 | 5965 | 5982 | 5983 |
| O2-split | feedback-reference | 0 | 0 | 768 | 636 | 664 | 664 |
| O2-split | feedback-reference | 1 | 0 | 768 | 2532 | 2644 | 2644 |
| O2-split | feedback-rolling | 0 | 0 | 768 | 441 | 486 | 486 |
| O2-split | feedback-rolling | 1 | 0 | 768 | 1738 | 1925 | 1925 |
| O2-split | rgb565-fast | 0 | 0 | 768 | 129 | 129 | 129 |
| O2-split | rgb565-fast | 1 | 0 | 768 | 515 | 515 | 515 |
| O2-split | rgb565-reference | 0 | 0 | 768 | 119 | 119 | 119 |
| O2-split | rgb565-reference | 1 | 0 | 768 | 472 | 472 | 472 |
| O2-split | rgb565-wire | 0 | 0 | 768 | 129 | 129 | 129 |
| O2-split | rgb565-wire | 1 | 0 | 768 | 515 | 515 | 515 |
| O2-rows8 | blend-packed | 0 | 0 | 768 | 118 | 118 | 118 |
| O2-rows8 | blend-packed | 1 | 0 | 768 | 470 | 470 | 470 |
| O2-rows8 | blend-reference | 0 | 0 | 768 | 155 | 155 | 155 |
| O2-rows8 | blend-reference | 1 | 0 | 768 | 619 | 619 | 619 |
| O2-rows8 | cellular-bits | 0 | 0 | 768 | 80 | 80 | 80 |
| O2-rows8 | cellular-bits | 1 | 0 | 768 | 292 | 292 | 292 |
| O2-rows8 | cellular-packed-matched | 0 | 0 | 768 | 1493 | 1495 | 1495 |
| O2-rows8 | cellular-packed-matched | 1 | 0 | 768 | 5965 | 5981 | 5983 |
| O2-rows8 | feedback-reference | 0 | 0 | 768 | 635 | 663 | 663 |
| O2-rows8 | feedback-reference | 1 | 0 | 768 | 2531 | 2644 | 2644 |
| O2-rows8 | feedback-rolling | 0 | 0 | 768 | 440 | 486 | 486 |
| O2-rows8 | feedback-rolling | 1 | 0 | 768 | 1738 | 1925 | 1925 |
| O2-rows8 | rgb565-fast | 0 | 0 | 768 | 129 | 129 | 129 |
| O2-rows8 | rgb565-fast | 1 | 0 | 768 | 514 | 514 | 514 |
| O2-rows8 | rgb565-reference | 0 | 0 | 768 | 118 | 118 | 118 |
| O2-rows8 | rgb565-reference | 1 | 0 | 768 | 471 | 471 | 471 |
| O2-rows8 | rgb565-wire | 0 | 0 | 768 | 129 | 129 | 129 |
| O2-rows8 | rgb565-wire | 1 | 0 | 768 | 514 | 514 | 514 |
| O2-prefetch16 | blend-packed | 0 | 0 | 768 | 118 | 118 | 118 |
| O2-prefetch16 | blend-packed | 1 | 0 | 768 | 470 | 470 | 470 |
| O2-prefetch16 | blend-reference | 0 | 0 | 768 | 155 | 155 | 155 |
| O2-prefetch16 | blend-reference | 1 | 0 | 768 | 619 | 619 | 619 |
| O2-prefetch16 | cellular-bits | 0 | 0 | 768 | 80 | 80 | 80 |
| O2-prefetch16 | cellular-bits | 1 | 0 | 768 | 292 | 292 | 292 |
| O2-prefetch16 | cellular-packed-matched | 0 | 0 | 768 | 1493 | 1495 | 1496 |
| O2-prefetch16 | cellular-packed-matched | 1 | 0 | 768 | 5965 | 5982 | 5983 |
| O2-prefetch16 | feedback-reference | 0 | 0 | 768 | 636 | 663 | 663 |
| O2-prefetch16 | feedback-reference | 1 | 0 | 768 | 2532 | 2644 | 2644 |
| O2-prefetch16 | feedback-rolling | 0 | 0 | 768 | 441 | 486 | 486 |
| O2-prefetch16 | feedback-rolling | 1 | 0 | 768 | 1738 | 1925 | 1925 |
| O2-prefetch16 | rgb565-fast | 0 | 0 | 768 | 129 | 129 | 129 |
| O2-prefetch16 | rgb565-fast | 1 | 0 | 768 | 514 | 514 | 514 |
| O2-prefetch16 | rgb565-reference | 0 | 0 | 768 | 118 | 118 | 118 |
| O2-prefetch16 | rgb565-reference | 1 | 0 | 768 | 471 | 471 | 471 |
| O2-prefetch16 | rgb565-wire | 0 | 0 | 768 | 129 | 129 | 129 |
| O2-prefetch16 | rgb565-wire | 1 | 0 | 768 | 514 | 514 | 514 |
| O2-prefetch8 | blend-packed | 0 | 0 | 2304 | 118 | 118 | 118 |
| O2-prefetch8 | blend-packed | 1 | 0 | 2304 | 470 | 470 | 470 |
| O2-prefetch8 | blend-reference | 0 | 0 | 2304 | 155 | 156 | 156 |
| O2-prefetch8 | blend-reference | 1 | 0 | 2304 | 619 | 620 | 620 |
| O2-prefetch8 | cellular-bits | 0 | 0 | 2304 | 80 | 80 | 80 |
| O2-prefetch8 | cellular-bits | 1 | 0 | 2304 | 292 | 292 | 292 |
| O2-prefetch8 | cellular-packed-matched | 0 | 0 | 2304 | 1493 | 1495 | 1496 |
| O2-prefetch8 | cellular-packed-matched | 1 | 0 | 2304 | 5965 | 5981 | 5983 |
| O2-prefetch8 | feedback-reference | 0 | 0 | 2304 | 636 | 664 | 664 |
| O2-prefetch8 | feedback-reference | 1 | 0 | 2304 | 2532 | 2644 | 2644 |
| O2-prefetch8 | feedback-rolling | 0 | 0 | 2304 | 440 | 486 | 486 |
| O2-prefetch8 | feedback-rolling | 1 | 0 | 2304 | 1738 | 1925 | 1925 |
| O2-prefetch8 | rgb565-fast | 0 | 0 | 2304 | 129 | 129 | 129 |
| O2-prefetch8 | rgb565-fast | 1 | 0 | 2304 | 515 | 515 | 515 |
| O2-prefetch8 | rgb565-reference | 0 | 0 | 2304 | 118 | 119 | 119 |
| O2-prefetch8 | rgb565-reference | 1 | 0 | 2304 | 472 | 472 | 472 |
| O2-prefetch8 | rgb565-wire | 0 | 0 | 2304 | 129 | 129 | 129 |
| O2-prefetch8 | rgb565-wire | 1 | 0 | 2304 | 515 | 515 | 515 |
| O2-prefetch4 | blend-packed | 0 | 0 | 768 | 118 | 118 | 118 |
| O2-prefetch4 | blend-packed | 1 | 0 | 768 | 470 | 470 | 470 |
| O2-prefetch4 | blend-reference | 0 | 0 | 768 | 156 | 156 | 156 |
| O2-prefetch4 | blend-reference | 1 | 0 | 768 | 620 | 620 | 620 |
| O2-prefetch4 | cellular-bits | 0 | 0 | 768 | 80 | 80 | 80 |
| O2-prefetch4 | cellular-bits | 1 | 0 | 768 | 292 | 292 | 292 |
| O2-prefetch4 | cellular-packed-matched | 0 | 0 | 768 | 1494 | 1495 | 1496 |
| O2-prefetch4 | cellular-packed-matched | 1 | 0 | 768 | 5965 | 5982 | 5983 |
| O2-prefetch4 | feedback-reference | 0 | 0 | 768 | 636 | 664 | 664 |
| O2-prefetch4 | feedback-reference | 1 | 0 | 768 | 2532 | 2644 | 2644 |
| O2-prefetch4 | feedback-rolling | 0 | 0 | 768 | 441 | 486 | 486 |
| O2-prefetch4 | feedback-rolling | 1 | 0 | 768 | 1738 | 1925 | 1925 |
| O2-prefetch4 | rgb565-fast | 0 | 0 | 768 | 129 | 129 | 129 |
| O2-prefetch4 | rgb565-fast | 1 | 0 | 768 | 515 | 515 | 515 |
| O2-prefetch4 | rgb565-reference | 0 | 0 | 768 | 119 | 119 | 119 |
| O2-prefetch4 | rgb565-reference | 1 | 0 | 768 | 472 | 472 | 472 |
| O2-prefetch4 | rgb565-wire | 0 | 0 | 768 | 129 | 129 | 129 |
| O2-prefetch4 | rgb565-wire | 1 | 0 | 768 | 515 | 515 | 515 |
| O3-reference | blend-packed | 0 | 0 | 768 | 118 | 118 | 118 |
| O3-reference | blend-packed | 1 | 0 | 768 | 470 | 470 | 470 |
| O3-reference | blend-reference | 0 | 0 | 768 | 155 | 155 | 155 |
| O3-reference | blend-reference | 1 | 0 | 768 | 619 | 619 | 619 |
| O3-reference | cellular-bits | 0 | 0 | 768 | 80 | 80 | 80 |
| O3-reference | cellular-bits | 1 | 0 | 768 | 291 | 291 | 291 |
| O3-reference | cellular-packed-matched | 0 | 0 | 768 | 1491 | 1493 | 1494 |
| O3-reference | cellular-packed-matched | 1 | 0 | 768 | 5961 | 5978 | 5979 |
| O3-reference | feedback-reference | 0 | 0 | 768 | 633 | 637 | 637 |
| O3-reference | feedback-reference | 1 | 0 | 768 | 2527 | 2537 | 2537 |
| O3-reference | feedback-rolling | 0 | 0 | 768 | 449 | 459 | 459 |
| O3-reference | feedback-rolling | 1 | 0 | 768 | 1778 | 1809 | 1810 |
| O3-reference | rgb565-fast | 0 | 0 | 768 | 129 | 129 | 129 |
| O3-reference | rgb565-fast | 1 | 0 | 768 | 514 | 514 | 514 |
| O3-reference | rgb565-reference | 0 | 0 | 768 | 118 | 118 | 118 |
| O3-reference | rgb565-reference | 1 | 0 | 768 | 471 | 471 | 471 |
| O3-reference | rgb565-wire | 0 | 0 | 768 | 129 | 129 | 129 |
| O3-reference | rgb565-wire | 1 | 0 | 768 | 514 | 514 | 514 |
| O3-wire | blend-packed | 0 | 0 | 768 | 118 | 118 | 118 |
| O3-wire | blend-packed | 1 | 0 | 768 | 470 | 470 | 470 |
| O3-wire | blend-reference | 0 | 0 | 768 | 156 | 156 | 156 |
| O3-wire | blend-reference | 1 | 0 | 768 | 620 | 620 | 620 |
| O3-wire | cellular-bits | 0 | 0 | 768 | 80 | 80 | 80 |
| O3-wire | cellular-bits | 1 | 0 | 768 | 291 | 291 | 291 |
| O3-wire | cellular-packed-matched | 0 | 0 | 768 | 1492 | 1494 | 1494 |
| O3-wire | cellular-packed-matched | 1 | 0 | 768 | 5962 | 5978 | 5980 |
| O3-wire | feedback-reference | 0 | 0 | 768 | 634 | 638 | 638 |
| O3-wire | feedback-reference | 1 | 0 | 768 | 2527 | 2538 | 2538 |
| O3-wire | feedback-rolling | 0 | 0 | 768 | 450 | 460 | 460 |
| O3-wire | feedback-rolling | 1 | 0 | 768 | 1779 | 1810 | 1811 |
| O3-wire | rgb565-fast | 0 | 0 | 768 | 130 | 130 | 130 |
| O3-wire | rgb565-fast | 1 | 0 | 768 | 515 | 515 | 515 |
| O3-wire | rgb565-reference | 0 | 0 | 768 | 119 | 119 | 119 |
| O3-wire | rgb565-reference | 1 | 0 | 768 | 472 | 472 | 472 |
| O3-wire | rgb565-wire | 0 | 0 | 768 | 130 | 130 | 130 |
| O3-wire | rgb565-wire | 1 | 0 | 768 | 515 | 515 | 515 |
| O3-split | blend-packed | 0 | 0 | 768 | 118 | 118 | 118 |
| O3-split | blend-packed | 1 | 0 | 768 | 470 | 470 | 470 |
| O3-split | blend-reference | 0 | 0 | 768 | 155 | 155 | 155 |
| O3-split | blend-reference | 1 | 0 | 768 | 619 | 619 | 619 |
| O3-split | cellular-bits | 0 | 0 | 768 | 80 | 80 | 80 |
| O3-split | cellular-bits | 1 | 0 | 768 | 291 | 291 | 291 |
| O3-split | cellular-packed-matched | 0 | 0 | 768 | 1491 | 1493 | 1494 |
| O3-split | cellular-packed-matched | 1 | 0 | 768 | 5961 | 5978 | 5979 |
| O3-split | feedback-reference | 0 | 0 | 768 | 633 | 637 | 637 |
| O3-split | feedback-reference | 1 | 0 | 768 | 2527 | 2537 | 2537 |
| O3-split | feedback-rolling | 0 | 0 | 768 | 449 | 459 | 459 |
| O3-split | feedback-rolling | 1 | 0 | 768 | 1778 | 1809 | 1810 |
| O3-split | rgb565-fast | 0 | 0 | 768 | 129 | 129 | 129 |
| O3-split | rgb565-fast | 1 | 0 | 768 | 514 | 514 | 514 |
| O3-split | rgb565-reference | 0 | 0 | 768 | 118 | 118 | 118 |
| O3-split | rgb565-reference | 1 | 0 | 768 | 471 | 471 | 471 |
| O3-split | rgb565-wire | 0 | 0 | 768 | 129 | 129 | 129 |
| O3-split | rgb565-wire | 1 | 0 | 768 | 514 | 514 | 514 |
| O3-rows8 | blend-packed | 0 | 0 | 768 | 118 | 118 | 118 |
| O3-rows8 | blend-packed | 1 | 0 | 768 | 470 | 470 | 470 |
| O3-rows8 | blend-reference | 0 | 0 | 768 | 156 | 156 | 156 |
| O3-rows8 | blend-reference | 1 | 0 | 768 | 620 | 620 | 620 |
| O3-rows8 | cellular-bits | 0 | 0 | 768 | 80 | 80 | 80 |
| O3-rows8 | cellular-bits | 1 | 0 | 768 | 291 | 291 | 291 |
| O3-rows8 | cellular-packed-matched | 0 | 0 | 768 | 1492 | 1494 | 1494 |
| O3-rows8 | cellular-packed-matched | 1 | 0 | 768 | 5962 | 5978 | 5980 |
| O3-rows8 | feedback-reference | 0 | 0 | 768 | 634 | 638 | 638 |
| O3-rows8 | feedback-reference | 1 | 0 | 768 | 2527 | 2538 | 2538 |
| O3-rows8 | feedback-rolling | 0 | 0 | 768 | 450 | 460 | 460 |
| O3-rows8 | feedback-rolling | 1 | 0 | 768 | 1779 | 1810 | 1811 |
| O3-rows8 | rgb565-fast | 0 | 0 | 768 | 130 | 130 | 130 |
| O3-rows8 | rgb565-fast | 1 | 0 | 768 | 515 | 515 | 515 |
| O3-rows8 | rgb565-reference | 0 | 0 | 768 | 119 | 119 | 119 |
| O3-rows8 | rgb565-reference | 1 | 0 | 768 | 472 | 472 | 472 |
| O3-rows8 | rgb565-wire | 0 | 0 | 768 | 130 | 130 | 130 |
| O3-rows8 | rgb565-wire | 1 | 0 | 768 | 515 | 515 | 515 |
| O3-prefetch16 | blend-packed | 0 | 0 | 768 | 118 | 118 | 118 |
| O3-prefetch16 | blend-packed | 1 | 0 | 768 | 470 | 470 | 470 |
| O3-prefetch16 | blend-reference | 0 | 0 | 768 | 156 | 156 | 156 |
| O3-prefetch16 | blend-reference | 1 | 0 | 768 | 620 | 620 | 620 |
| O3-prefetch16 | cellular-bits | 0 | 0 | 768 | 80 | 80 | 80 |
| O3-prefetch16 | cellular-bits | 1 | 0 | 768 | 291 | 291 | 291 |
| O3-prefetch16 | cellular-packed-matched | 0 | 0 | 768 | 1492 | 1494 | 1494 |
| O3-prefetch16 | cellular-packed-matched | 1 | 0 | 768 | 5962 | 5978 | 5980 |
| O3-prefetch16 | feedback-reference | 0 | 0 | 768 | 634 | 638 | 638 |
| O3-prefetch16 | feedback-reference | 1 | 0 | 768 | 2527 | 2538 | 2538 |
| O3-prefetch16 | feedback-rolling | 0 | 0 | 768 | 449 | 460 | 460 |
| O3-prefetch16 | feedback-rolling | 1 | 0 | 768 | 1779 | 1810 | 1810 |
| O3-prefetch16 | rgb565-fast | 0 | 0 | 768 | 129 | 129 | 129 |
| O3-prefetch16 | rgb565-fast | 1 | 0 | 768 | 515 | 515 | 515 |
| O3-prefetch16 | rgb565-reference | 0 | 0 | 768 | 118 | 118 | 118 |
| O3-prefetch16 | rgb565-reference | 1 | 0 | 768 | 471 | 471 | 471 |
| O3-prefetch16 | rgb565-wire | 0 | 0 | 768 | 129 | 129 | 129 |
| O3-prefetch16 | rgb565-wire | 1 | 0 | 768 | 515 | 515 | 515 |
| O3-prefetch8 | blend-packed | 0 | 0 | 2304 | 118 | 118 | 118 |
| O3-prefetch8 | blend-packed | 1 | 0 | 2304 | 470 | 470 | 470 |
| O3-prefetch8 | blend-reference | 0 | 0 | 2304 | 155 | 155 | 155 |
| O3-prefetch8 | blend-reference | 1 | 0 | 2304 | 619 | 619 | 619 |
| O3-prefetch8 | cellular-bits | 0 | 0 | 2304 | 80 | 80 | 80 |
| O3-prefetch8 | cellular-bits | 1 | 0 | 2304 | 291 | 291 | 291 |
| O3-prefetch8 | cellular-packed-matched | 0 | 0 | 2304 | 1492 | 1494 | 1494 |
| O3-prefetch8 | cellular-packed-matched | 1 | 0 | 2304 | 5962 | 5978 | 5979 |
| O3-prefetch8 | feedback-reference | 0 | 0 | 2304 | 633 | 637 | 638 |
| O3-prefetch8 | feedback-reference | 1 | 0 | 2304 | 2527 | 2537 | 2538 |
| O3-prefetch8 | feedback-rolling | 0 | 0 | 2304 | 449 | 459 | 460 |
| O3-prefetch8 | feedback-rolling | 1 | 0 | 2304 | 1779 | 1809 | 1810 |
| O3-prefetch8 | rgb565-fast | 0 | 0 | 2304 | 129 | 129 | 129 |
| O3-prefetch8 | rgb565-fast | 1 | 0 | 2304 | 514 | 515 | 515 |
| O3-prefetch8 | rgb565-reference | 0 | 0 | 2304 | 118 | 118 | 118 |
| O3-prefetch8 | rgb565-reference | 1 | 0 | 2304 | 471 | 471 | 471 |
| O3-prefetch8 | rgb565-wire | 0 | 0 | 2304 | 129 | 129 | 129 |
| O3-prefetch8 | rgb565-wire | 1 | 0 | 2304 | 514 | 515 | 515 |

The full pooled scope summaries are in `scenes.csv` and `kernels.csv`. `pipeline-cadence.png` plots mean-interval FPS for pipeline strategy across plasma, interference, cellular, and feedback.
