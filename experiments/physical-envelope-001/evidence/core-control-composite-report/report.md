# Physical compositing report

Only complete, raw-hash-verified matching fresh-boot captures are pooled. Identity, source, firmware, configuration and membership are in captures.json. Exact raw/hash grids, all paired outputs and deterministic hash equality across cohorts are validated.

CBR: precomputed blending, size0=8 rows,size1=16 rows; names distinguish constant, per-pixel mask, ARGB1555 alpha1, RGB222 coverage/control and full RGBA2222, each scalar/packed. CKR: x=0,y=112 procedural tile; size0=8 rows,size1=16 rows; method0=scalar,1=packed. Each case has 256 samples/repetition and 3 repetitions.

CFR/CFC/CFW/CFI: frame call/foreground compute/submission+wait/completion interval including yield. Variants0=scalar-native,1=packed-native,2=packed-wire; strategy0=wait-each,1=pipeline; 40 samples/repetition,3 repetitions. Frame hashes cover only the final tile after DMA drain and byte-order normalization. COMPCHECK covers full logical frames at five phases. Spans are not CPU occupancy or optical scanout. Nearest-rank p99 requires n>=100.

| Scene | Variant | Strategy | n | Frame median,us | Compute median,us | Mean completion interval,us | FPS |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| binary-argb1555 | 0 | 0 | 120 | 84750 | 52879 | 85999.375 | 11.628 |
| binary-argb1555 | 0 | 1 | 120 | 78489 | 52871 | 79999.533 | 12.5 |
| binary-argb1555 | 1 | 0 | 120 | 76786 | 44890 | 77999.058 | 12.821 |
| binary-argb1555 | 1 | 1 | 120 | 70525 | 44897 | 71998.842 | 13.889 |
| binary-argb1555 | 2 | 0 | 120 | 75710 | 44752 | 76999.317 | 12.987 |
| binary-argb1555 | 2 | 1 | 120 | 46053 | 44765 | 46999.033 | 21.277 |
| dual-field | 0 | 0 | 120 | 74934 | 42575 | 75999.875 | 13.158 |
| dual-field | 0 | 1 | 120 | 68502 | 42529 | 69999.908 | 14.286 |
| dual-field | 1 | 0 | 120 | 72920 | 41032 | 73999.017 | 13.514 |
| dual-field | 1 | 1 | 120 | 66657 | 41041 | 67998.825 | 14.706 |
| dual-field | 2 | 0 | 120 | 72963 | 42005 | 73998.817 | 13.514 |
| dual-field | 2 | 1 | 120 | 43305 | 42017 | 44357.217 | 22.544 |
| layered-four-layer | 0 | 0 | 120 | 154069 | 121753 | 155002.858 | 6.451 |
| layered-four-layer | 0 | 1 | 120 | 147742 | 121723 | 149002.758 | 6.711 |
| layered-four-layer | 1 | 0 | 120 | 104383 | 72485 | 105553.817 | 9.474 |
| layered-four-layer | 1 | 1 | 120 | 98108 | 72482 | 99285.883 | 10.072 |
| layered-four-layer | 2 | 0 | 120 | 105022 | 74063 | 106253.15 | 9.411 |
| layered-four-layer | 2 | 1 | 120 | 75374 | 74081 | 76553.125 | 13.063 |
| masked-field | 0 | 0 | 120 | 95006 | 63123 | 96001.725 | 10.416 |
| masked-field | 0 | 1 | 120 | 88747 | 63122 | 90000.308 | 11.111 |
| masked-field | 1 | 0 | 120 | 70421 | 38551 | 71918.192 | 13.905 |
| masked-field | 1 | 1 | 120 | 64174 | 38554 | 65001.367 | 15.384 |
| masked-field | 2 | 0 | 120 | 70687 | 39610 | 72001.267 | 13.889 |
| masked-field | 2 | 1 | 120 | 41034 | 39609 | 42001.425 | 23.809 |
| rgb222-half | 0 | 0 | 120 | 77803 | 45735 | 78997.967 | 12.659 |
| rgb222-half | 0 | 1 | 120 | 71479 | 45712 | 72973.292 | 13.704 |
| rgb222-half | 1 | 0 | 120 | 71617 | 39744 | 72993.542 | 13.7 |
| rgb222-half | 1 | 1 | 120 | 65355 | 39739 | 66593.642 | 15.016 |
| rgb222-half | 2 | 0 | 120 | 72147 | 41201 | 73201.375 | 13.661 |
| rgb222-half | 2 | 1 | 120 | 42487 | 41196 | 43926.567 | 22.765 |
| rgb222-invert | 0 | 0 | 120 | 79233 | 46905 | 80254.15 | 12.46 |
| rgb222-invert | 0 | 1 | 120 | 72899 | 46880 | 73995.917 | 13.514 |
| rgb222-invert | 1 | 0 | 120 | 73320 | 41438 | 74527.967 | 13.418 |
| rgb222-invert | 1 | 1 | 120 | 67049 | 41431 | 67994.925 | 14.707 |
| rgb222-invert | 2 | 0 | 120 | 73450 | 42500 | 74827.758 | 13.364 |
| rgb222-invert | 2 | 1 | 120 | 43791 | 42505 | 44994.542 | 22.225 |
| rgba2222-four | 0 | 0 | 120 | 79846 | 47776 | 80995.1 | 12.346 |
| rgba2222-four | 0 | 1 | 120 | 73529 | 47752 | 74970.167 | 13.339 |
| rgba2222-four | 1 | 0 | 120 | 74742 | 42876 | 75995.217 | 13.159 |
| rgba2222-four | 1 | 1 | 120 | 68481 | 42867 | 69945.367 | 14.297 |
| rgba2222-four | 2 | 0 | 120 | 74439 | 43487 | 75928.683 | 13.17 |
| rgba2222-four | 2 | 1 | 120 | 44778 | 43487 | 45995.442 | 21.741 |

## Precomputed blending

| Operation | Rows | n per path | Scalar median,us | Packed median,us | Scalar/packed |
| --- | ---: | ---: | ---: | ---: | ---: |
| constant | 8 | 768 | 310 | 235 | 1.319 |
| constant | 16 | 768 | 619 | 470 | 1.317 |
| mask | 8 | 768 | 342 | 310 | 1.103 |
| mask | 16 | 768 | 683 | 619 | 1.103 |
| a1 | 8 | 768 | 273 | 246 | 1.11 |
| a1 | 16 | 768 | 545 | 491 | 1.11 |
| 2222 | 8 | 768 | 441 | 435 | 1.014 |
| 2222 | 16 | 768 | 881 | 870 | 1.013 |
| 2222-four | 8 | 768 | 609 | 609 | 1.0 |
| 2222-four | 16 | 768 | 1223 | 1223 | 1.0 |
| 2222-invert | 8 | 768 | 446 | 441 | 1.011 |
| 2222-invert | 16 | 768 | 891 | 881 | 1.011 |

## Procedural compositor tiles

| Scene | Rows | n per path | Scalar median,us | Packed median,us |
| --- | ---: | ---: | ---: | ---: |
| dual-field | 8 | 768 | 1409 | 1365 |
| dual-field | 16 | 768 | 2817 | 2730 |
| masked-field | 8 | 768 | 2138 | 1531 |
| masked-field | 16 | 768 | 4277 | 3061 |
| layered-four-layer | 8 | 768 | 4074 | 2463 |
| layered-four-layer | 16 | 768 | 8142 | 5067 |
| binary-argb1555 | 8 | 768 | 1761 | 1505 |
| binary-argb1555 | 16 | 768 | 3523 | 3025 |
| rgb222-half | 8 | 768 | 1542 | 1346 |
| rgb222-half | 16 | 768 | 3091 | 2695 |
| rgba2222-four | 8 | 768 | 1608 | 1449 |
| rgba2222-four | 16 | 768 | 3225 | 2908 |
| rgb222-invert | 8 | 768 | 1573 | 1404 |
| rgb222-invert | 16 | 768 | 3153 | 2824 |
