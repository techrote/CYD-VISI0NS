# Pooled physical envelope report

Each group pools only distinct, complete, SHA-verified captures with one fresh REBOOT before SCENES and no STRESS before SCENES. Firmware SHA, source digest, CPU/flash identity, and full raw MODE/SCENE_CONTEXT must match within a group. Different group labels remain separate versions.

Timing percentiles use nearest rank; p99 is blank until n ≥ 100. Scene FPS is 1,000,000 divided by the pooled mean FRI interval. FRB background span overlaps the retained frame and is not additive or a CPU occupancy measure.

## Groups and provenance

| group | capture_count | boot_count | firmware_sha256 | source_digest | model | revision | cores | cpu_mhz | flash_bytes | flash_hz | mode | rows | dual_gen | background_sim |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| wireO2 | 2 | 2 | 53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315 | dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5 | ESP32-D0WD-V3 | 3 | 2 | 240 | 4194304 | 40000000 | 5 | 8 | 0 | 1 |

## Scene timings

| group | scene | strategy | capture_count | boot_count | frame_n | frame_median_us | frame_p95_us | compute_median_us | background_median_us | submit_wait_median_us | interpresent_n | interpresent_mean_us | end_to_end_fps_mean_interval |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| wireO2 | cellular | wait-each | 2 | 2 | 240 | 33578 | 33579 | 2613 | 455 | 30880 | 240 | 35000.000 | 28.571 |
| wireO2 | cellular | pipeline | 2 | 2 | 240 | 31034 | 31035 | 2614 | 455 | 28351 | 240 | 32000.008 | 31.250 |
| wireO2 | feedback | wait-each | 2 | 2 | 240 | 32934 | 32935 | 1980 | 2992 | 30891 | 240 | 34000.000 | 29.412 |
| wireO2 | feedback | pipeline | 2 | 2 | 240 | 31007 | 31008 | 1971 | 2993 | 28970 | 240 | 32000.000 | 31.250 |
| wireO2 | interference | wait-each | 2 | 2 | 240 | 39392 | 39393 | 8439 | 0 | 30893 | 240 | 41000.000 | 24.390 |
| wireO2 | interference | pipeline | 2 | 2 | 240 | 31220 | 31220 | 8447 | 0 | 22701 | 240 | 32000.000 | 31.250 |
| wireO2 | plasma | wait-each | 2 | 2 | 240 | 38737 | 38738 | 7783 | 0 | 30878 | 240 | 40000.004 | 25.000 |
| wireO2 | plasma | pipeline | 2 | 2 | 240 | 31191 | 31192 | 7785 | 0 | 23342 | 240 | 32000.000 | 31.250 |

## Pooled isolated kernels

| group | kernel | size_index | rep | n | median_us | p95_us | p99_us |
| --- | --- | --- | --- | --- | --- | --- | --- |
| wireO2 | blend-packed | 0 | 0 | 1536 | 118 | 118 | 118 |
| wireO2 | blend-packed | 1 | 0 | 1536 | 470 | 470 | 470 |
| wireO2 | blend-reference | 0 | 0 | 1536 | 155 | 156 | 156 |
| wireO2 | blend-reference | 1 | 0 | 1536 | 620 | 620 | 620 |
| wireO2 | cellular-bits | 0 | 0 | 1536 | 80 | 80 | 80 |
| wireO2 | cellular-bits | 1 | 0 | 1536 | 292 | 292 | 292 |
| wireO2 | cellular-packed-matched | 0 | 0 | 1536 | 1493 | 1495 | 1496 |
| wireO2 | cellular-packed-matched | 1 | 0 | 1536 | 5965 | 5981 | 5983 |
| wireO2 | feedback-reference | 0 | 0 | 1536 | 636 | 664 | 664 |
| wireO2 | feedback-reference | 1 | 0 | 1536 | 2532 | 2644 | 2644 |
| wireO2 | feedback-rolling | 0 | 0 | 1536 | 440 | 486 | 486 |
| wireO2 | feedback-rolling | 1 | 0 | 1536 | 1738 | 1925 | 1925 |
| wireO2 | rgb565-fast | 0 | 0 | 1536 | 129 | 129 | 129 |
| wireO2 | rgb565-fast | 1 | 0 | 1536 | 515 | 515 | 515 |
| wireO2 | rgb565-reference | 0 | 0 | 1536 | 118 | 119 | 119 |
| wireO2 | rgb565-reference | 1 | 0 | 1536 | 471 | 472 | 472 |
| wireO2 | rgb565-wire | 0 | 0 | 1536 | 129 | 129 | 129 |
| wireO2 | rgb565-wire | 1 | 0 | 1536 | 515 | 515 | 515 |

The full pooled scope summaries are in `scenes.csv` and `kernels.csv`. `pipeline-cadence.png` plots mean-interval FPS for pipeline strategy across plasma, interference, cellular, and feedback.
