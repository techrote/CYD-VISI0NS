# Pooled physical envelope report

Each group pools only distinct, complete, SHA-verified captures with one fresh REBOOT before SCENES and no STRESS before SCENES. Firmware SHA, source digest, CPU/flash identity, and full raw MODE/SCENE_CONTEXT must match within a group. Different group labels remain separate versions.

Timing percentiles use nearest rank; p99 is blank until n ≥ 100. Scene FPS is 1,000,000 divided by the pooled mean FRI interval. FRB background span overlaps the retained frame and is not additive or a CPU occupancy measure.

## Groups and provenance

| group | capture_count | boot_count | firmware_sha256 | source_digest | model | revision | cores | cpu_mhz | flash_bytes | flash_hz | mode | rows | dual_gen | background_sim |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| final-a | 1 | 1 | 53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 5 | 16 | 0 | 1 |

## Scene timings

| group | scene | strategy | capture_count | boot_count | frame_n | frame_median_us | frame_p95_us | compute_median_us | background_median_us | submit_wait_median_us | interpresent_n | interpresent_mean_us | end_to_end_fps_mean_interval |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| final-a | cellular | wait-each | 1 | 1 | 120 | 33456 | 33456 | 2609 | 456 | 30805 | 120 | 35000.000 | 28.571 |
| final-a | cellular | pipeline | 1 | 1 | 120 | 31014 | 31014 | 2605 | 457 | 28370 | 120 | 32000.008 | 31.250 |
| final-a | feedback | wait-each | 1 | 1 | 120 | 32810 | 32810 | 1963 | 2992 | 30805 | 120 | 34000.000 | 29.412 |
| final-a | feedback | pipeline | 1 | 1 | 120 | 30971 | 30971 | 1952 | 2994 | 28979 | 120 | 32000.000 | 31.250 |
| final-a | interference | wait-each | 1 | 1 | 120 | 39268 | 39268 | 8424 | 0 | 30804 | 120 | 40000.000 | 25.000 |
| final-a | interference | pipeline | 1 | 1 | 120 | 31393 | 31393 | 8429 | 0 | 22926 | 120 | 33000.000 | 30.303 |
| final-a | plasma | wait-each | 1 | 1 | 120 | 38601 | 38601 | 7758 | 0 | 30804 | 120 | 40000.000 | 25.000 |
| final-a | plasma | pipeline | 1 | 1 | 120 | 31349 | 31349 | 7778 | 0 | 23534 | 120 | 33000.000 | 30.303 |

## Pooled isolated kernels

| group | kernel | size_index | rep | n | median_us | p95_us | p99_us |
| --- | --- | --- | --- | --- | --- | --- | --- |
| final-a | blend-packed | 0 | 0 | 768 | 118 | 118 | 118 |
| final-a | blend-packed | 1 | 0 | 768 | 470 | 470 | 470 |
| final-a | blend-reference | 0 | 0 | 768 | 155 | 155 | 155 |
| final-a | blend-reference | 1 | 0 | 768 | 619 | 619 | 619 |
| final-a | cellular-bits | 0 | 0 | 768 | 80 | 80 | 80 |
| final-a | cellular-bits | 1 | 0 | 768 | 292 | 292 | 292 |
| final-a | cellular-packed-matched | 0 | 0 | 768 | 1493 | 1495 | 1496 |
| final-a | cellular-packed-matched | 1 | 0 | 768 | 5965 | 5982 | 5983 |
| final-a | feedback-reference | 0 | 0 | 768 | 636 | 663 | 663 |
| final-a | feedback-reference | 1 | 0 | 768 | 2532 | 2644 | 2644 |
| final-a | feedback-rolling | 0 | 0 | 768 | 441 | 486 | 486 |
| final-a | feedback-rolling | 1 | 0 | 768 | 1738 | 1925 | 1925 |
| final-a | rgb565-fast | 0 | 0 | 768 | 129 | 129 | 129 |
| final-a | rgb565-fast | 1 | 0 | 768 | 514 | 514 | 514 |
| final-a | rgb565-reference | 0 | 0 | 768 | 118 | 118 | 118 |
| final-a | rgb565-reference | 1 | 0 | 768 | 471 | 471 | 471 |
| final-a | rgb565-wire | 0 | 0 | 768 | 129 | 129 | 129 |
| final-a | rgb565-wire | 1 | 0 | 768 | 514 | 514 | 514 |

The full pooled scope summaries are in `scenes.csv` and `kernels.csv`. `pipeline-cadence.png` plots mean-interval FPS for pipeline strategy across plasma, interference, cellular, and feedback.
