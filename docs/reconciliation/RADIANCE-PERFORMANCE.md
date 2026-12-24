# Radiance performance review

The [original recovery report](MAIN-20261223.md) and its file hashes refer to the initial transplant. This follow-up measures renderer revision `d75f86837e2dc9aca471bdf393086d6a0a5499c4`. The nine-scene proposals remain unbuilt.

The renderer now computes four glow contexts per cache column and 160 projected heights per frame. A synchronous worker can share the 64 independent columns. Both halves finish before reconstruction reads adjacent columns. The 320-byte height table is stack storage. The 480-byte row lookup and 512 bytes of light responses are immutable. Each packed interpolation lane needs nine bits because the maximum rounded numerator is 465. The independent scalar reconstruction oracle remains in the tests.

## Host results

Windows x64 Release, compute off, default controls. Each comparison used ABBA then BAAB with 30 warmup frames and 96 measured frames per run. Table values are median simulation plus raster microseconds over 384 samples per build per preset. The gain column compares against the steering build. Across nine medians the candidate saved 25.6% against `afe5ec75` and 32.56% against the earlier integrated transplant `917b4092` in separate runs.

| Family | Preset | Palette | Steering build | Candidate | Time saved |
|---|---:|---:|---:|---:|---:|
| radiance-polar | 0 | 7 | 1500.0 | 1122.5 | 25.17% |
| radiance-polar | 1 | 3 | 1618.5 | 1202.5 | 25.7% |
| radiance-polar | 2 | 2 | 1413.0 | 983.0 | 30.43% |
| radiance-nebula | 0 | 1 | 1483.0 | 1108.0 | 25.29% |
| radiance-nebula | 1 | 5 | 1566.0 | 1194.0 | 23.75% |
| radiance-nebula | 2 | 2 | 1628.0 | 1269.0 | 22.05% |
| radiance-expeditions | 0 | 7 | 1565.0 | 1119.0 | 28.5% |
| radiance-expeditions | 1 | 5 | 1547.0 | 1103.0 | 28.7% |
| radiance-expeditions | 2 | 1 | 1535.0 | 1142.0 | 25.6% |

All 864 corresponding sampled frame hashes matched both references, including repeats. Native replay with compute enabled matched all 27 recorded COM19 Radiance frame and state pairs from `34844ccf`. The 96 targeted tests passed, including all nine Radiance cohorts and 81 Prism cases. The experimental classic ESP32 build `cyd-serial-ota-pr-scenes-028-036` used 1,096,377 program bytes and 42,876 static RAM bytes.

## Physical qualification outstanding

The prior COM19 measurement on `34844ccf` was 13.04 firmware FPS and 1,561 lost steps over 2,592 Radiance intervals. The new implementation has no physical timing yet. Repeat the same nine presets, compare lost steps and interval tails, check stack headroom on both cores and repeat continuous playback before promotion. Host timings exclude panel transfer.
