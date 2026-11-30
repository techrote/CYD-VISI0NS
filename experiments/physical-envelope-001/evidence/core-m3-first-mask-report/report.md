# Physical 1bpp modifier report

Only complete matching fresh-boot captures with verified raw SHA256, exact unique grids, paired output hashes and full mask check are pooled. captures.json records image/source/identity/configuration and allocation evidence.

Each full 320x240 LSB-first mask plane is 9600 bytes. Active counts 1/2/4/8 reserve 9600/19200/38400/76800 bytes in addition to the fixed 20480-byte two-tile reservation. Allocation/release is outside finite kernel/frame timers; no full RGB framebuffer is used.

MKR: precomputed plasma base plus immutable precomputed planes, rows8/16, scalar versus fast apply, 256 samples x 3 repetitions. MGR: generation of all full planes, 256 samples x 3 repetitions. MFR/MFC/MFU/MFW/MFI: complete frame/compute including full plane fill/fill subset/submission+wait/completion interval including yield, 40 samples x 3 repetitions. MFU is included in MFC and MFR; these spans are not additive CPU occupancy. Completion intervals are not optical scanout.

Full-frame MASKCHECK compares native scalar, fast and actual wire/worker paths at five phases. Timed frame hashes cover only the final tile after DMA drain and native byte-order normalization. All methods and schedules must match. Ordered active mask bits apply invert, channel-floor halfshade, half tint, green XOR, repeating for additional layers.

| Layers | Method | Strategy | n | Frame median us | Compute median us | Fill median us | Submit+wait median us | Mean interval us | FPS |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | mask-fast | wait-each | 120 | 41850 | 10900 | 94 | 30891 | 43503.4 | 22.987 |
| 1 | mask-fast | pipeline | 120 | 31386 | 10906 | 94 | 19877 | 32999.792 | 30.303 |
| 2 | mask-fast | wait-each | 120 | 44585 | 13628 | 185 | 30896 | 45999.983 | 21.739 |
| 2 | mask-fast | pipeline | 120 | 31570 | 13643 | 185 | 17864 | 32999.992 | 30.303 |
| 4 | mask-fast | wait-each | 120 | 51668 | 20486 | 362 | 31120 | 53000.017 | 18.868 |
| 4 | mask-fast | pipeline | 120 | 32085 | 20488 | 362 | 11533 | 33000.0 | 30.303 |
| 8 | mask-fast | wait-each | 120 | 64448 | 32797 | 762 | 31592 | 66000.167 | 15.151 |
| 8 | mask-fast | pipeline | 120 | 34263 | 32418 | 762 | 1779 | 34999.767 | 28.572 |
| 1 | mask-reference | wait-each | 120 | 54793 | 23842 | 94 | 30888 | 56000.0 | 17.857 |
| 1 | mask-reference | pipeline | 120 | 31813 | 23838 | 94 | 7914 | 33000.0 | 30.303 |
| 2 | mask-reference | wait-each | 120 | 61726 | 30775 | 185 | 30891 | 63000.0 | 15.873 |
| 2 | mask-reference | pipeline | 120 | 32139 | 30790 | 185 | 1284 | 33000.008 | 30.303 |
| 4 | mask-reference | wait-each | 120 | 79776 | 48827 | 362 | 30891 | 81000.0 | 12.346 |
| 4 | mask-reference | pipeline | 120 | 50133 | 48845 | 362 | 1224 | 51000.008 | 19.608 |
| 8 | mask-reference | wait-each | 120 | 113239 | 82284 | 762 | 30901 | 114000.008 | 8.772 |
| 8 | mask-reference | pipeline | 120 | 83588 | 82300 | 762 | 1225 | 85000.008 | 11.765 |

## Apply kernels

| Layers | Rows | n/path | Reference median us | Fast median us | Reference/fast |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 8 | 768 | 443 | 345 | 1.284 |
| 1 | 16 | 768 | 886 | 689 | 1.286 |
| 2 | 8 | 768 | 670 | 493 | 1.359 |
| 2 | 16 | 768 | 1346 | 985 | 1.366 |
| 4 | 8 | 768 | 1269 | 906 | 1.401 |
| 4 | 16 | 768 | 2536 | 1818 | 1.395 |
| 8 | 8 | 768 | 2370 | 1646 | 1.44 |
| 8 | 16 | 768 | 4739 | 3298 | 1.437 |

## Plane generation

| Layers | Payload bytes | n | Median us | p95 us |
| ---: | ---: | ---: | ---: | ---: |
| 1 | 9600 | 768 | 94 | 94 |
| 2 | 19200 | 768 | 185 | 185 |
| 4 | 38400 | 768 | 362 | 362 |
| 8 | 76800 | 768 | 761 | 761 |

## Measured allocation views

| Capture | Layers | Payload bytes | Free internal 8bit bytes | Largest internal 8bit block |
| --- | ---: | ---: | ---: | ---: |
| core-repeat-o3-m3-rows8-r0 | 1 | 9600 | 238024 | 110580 |
| core-repeat-o3-m3-rows8-r0 | 2 | 19200 | 228408 | 110580 |
| core-repeat-o3-m3-rows8-r0 | 4 | 38400 | 209176 | 110580 |
| core-repeat-o3-m3-rows8-r0 | 8 | 76800 | 170712 | 110580 |
