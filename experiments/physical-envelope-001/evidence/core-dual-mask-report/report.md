# Physical 1bpp modifier report

Only complete matching fresh-boot captures with verified raw SHA256, exact unique grids, paired output hashes and full mask check are pooled. captures.json records image/source/identity/configuration and allocation evidence.

Each full 320x240 LSB-first mask plane is 9600 bytes. Active counts 1/2/4/8 reserve 9600/19200/38400/76800 bytes in addition to the fixed 20480-byte two-tile reservation. Allocation/release is outside finite kernel/frame timers; no full RGB framebuffer is used.

MKR: precomputed plasma base plus immutable precomputed planes, rows8/16, scalar versus fast apply, 256 samples x 3 repetitions. MGR: generation of all full planes, 256 samples x 3 repetitions. MFR/MFC/MFU/MFW/MFI: complete frame/compute including full plane fill/fill subset/submission+wait/completion interval including yield, 40 samples x 3 repetitions. MFU is included in MFC and MFR; these spans are not additive CPU occupancy. Completion intervals are not optical scanout.

Full-frame MASKCHECK compares native scalar, fast and actual wire/worker paths at five phases. Timed frame hashes cover only the final tile after DMA drain and native byte-order normalization. All methods and schedules must match. Ordered active mask bits apply invert, channel-floor halfshade, half tint, green XOR, repeating for additional layers.

| Layers | Method | Strategy | n | Frame median us | Compute median us | Fill median us | Submit+wait median us | Mean interval us | FPS |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | mask-fast | wait-each | 240 | 41850 | 10900 | 94 | 30890 | 43503.396 | 22.987 |
| 1 | mask-fast | pipeline | 240 | 31387 | 10907 | 94 | 19880 | 32999.792 | 30.303 |
| 2 | mask-fast | wait-each | 240 | 44585 | 13628 | 185 | 30897 | 45999.971 | 21.739 |
| 2 | mask-fast | pipeline | 240 | 31570 | 13643 | 185 | 17864 | 32999.996 | 30.303 |
| 4 | mask-fast | wait-each | 240 | 51668 | 20486 | 362 | 31120 | 53000.004 | 18.868 |
| 4 | mask-fast | pipeline | 240 | 32085 | 20487 | 362 | 11533 | 32999.992 | 30.303 |
| 8 | mask-fast | wait-each | 240 | 64448 | 32797 | 762 | 31592 | 66000.154 | 15.151 |
| 8 | mask-fast | pipeline | 240 | 34263 | 32417 | 762 | 1780 | 34999.887 | 28.572 |
| 1 | mask-reference | wait-each | 240 | 54793 | 23842 | 94 | 30889 | 56000.0 | 17.857 |
| 1 | mask-reference | pipeline | 240 | 31813 | 23838 | 94 | 7914 | 33000.0 | 30.303 |
| 2 | mask-reference | wait-each | 240 | 61726 | 30776 | 185 | 30890 | 62999.992 | 15.873 |
| 2 | mask-reference | pipeline | 240 | 32140 | 30791 | 185 | 1285 | 33000.008 | 30.303 |
| 4 | mask-reference | wait-each | 240 | 79776 | 48826 | 362 | 30890 | 81000.008 | 12.346 |
| 4 | mask-reference | pipeline | 240 | 50133 | 48843 | 362 | 1224 | 51000.004 | 19.608 |
| 8 | mask-reference | wait-each | 240 | 113240 | 82282 | 762 | 30896 | 114000.004 | 8.772 |
| 8 | mask-reference | pipeline | 240 | 83589 | 82300 | 762 | 1225 | 85000.004 | 11.765 |

## Apply kernels

| Layers | Rows | n/path | Reference median us | Fast median us | Reference/fast |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 8 | 1536 | 444 | 345 | 1.287 |
| 1 | 16 | 1536 | 886 | 689 | 1.286 |
| 2 | 8 | 1536 | 670 | 493 | 1.359 |
| 2 | 16 | 1536 | 1346 | 985 | 1.366 |
| 4 | 8 | 1536 | 1269 | 906 | 1.401 |
| 4 | 16 | 1536 | 2537 | 1818 | 1.395 |
| 8 | 8 | 1536 | 2370 | 1646 | 1.44 |
| 8 | 16 | 1536 | 4739 | 3298 | 1.437 |

## Plane generation

| Layers | Payload bytes | n | Median us | p95 us |
| ---: | ---: | ---: | ---: | ---: |
| 1 | 9600 | 1536 | 94 | 94 |
| 2 | 19200 | 1536 | 185 | 185 |
| 4 | 38400 | 1536 | 362 | 362 |
| 8 | 76800 | 1536 | 762 | 762 |

## Measured allocation views

| Capture | Layers | Payload bytes | Free internal 8bit bytes | Largest internal 8bit block |
| --- | ---: | ---: | ---: | ---: |
| core-repeat-o3-m3-rows8-r0 | 1 | 9600 | 238024 | 110580 |
| core-repeat-o3-m3-rows8-r0 | 2 | 19200 | 228408 | 110580 |
| core-repeat-o3-m3-rows8-r0 | 4 | 38400 | 209176 | 110580 |
| core-repeat-o3-m3-rows8-r0 | 8 | 76800 | 170712 | 110580 |
| core-repeat-o3-m3-rows8-r1 | 1 | 9600 | 238024 | 110580 |
| core-repeat-o3-m3-rows8-r1 | 2 | 19200 | 228408 | 110580 |
| core-repeat-o3-m3-rows8-r1 | 4 | 38400 | 209176 | 110580 |
| core-repeat-o3-m3-rows8-r1 | 8 | 76800 | 170712 | 110580 |
