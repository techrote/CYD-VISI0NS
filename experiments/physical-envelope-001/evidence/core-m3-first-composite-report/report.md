# Physical compositing report

Only complete, raw-hash-verified matching fresh-boot captures are pooled. Identity, source, firmware, configuration and membership are in captures.json. Exact raw/hash grids and all paired outputs are validated.

CBR: precomputed blending, size0=8 rows,size1=16 rows; names distinguish constant, per-pixel mask, ARGB1555 alpha1, RGB222 coverage/control and full RGBA2222, each scalar/packed. CKR: x=0,y=112 procedural tile; size0=8 rows,size1=16 rows; method0=scalar,1=packed. Each case has 256 samples/repetition and 3 repetitions.

CFR/CFC/CFW/CFI: frame call/foreground compute/submission+wait/completion interval including yield. Variants0=scalar-native,1=packed-native,2=packed-wire; strategy0=wait-each,1=pipeline; 40 samples/repetition,3 repetitions. Frame hashes cover only the final tile after DMA drain and byte-order normalization. COMPCHECK covers full logical frames at five phases. Spans are not CPU occupancy or optical scanout. Nearest-rank p99 requires n>=100.

| Scene | Variant | Strategy | n | Frame median,us | Compute median,us | Mean completion interval,us | FPS |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| binary-argb1555 | 0 | 0 | 120 | 84779 | 52873 | 85999.167 | 11.628 |
| binary-argb1555 | 0 | 1 | 120 | 78520 | 52873 | 79999.367 | 12.5 |
| binary-argb1555 | 1 | 0 | 120 | 76811 | 44889 | 77999.208 | 12.821 |
| binary-argb1555 | 1 | 1 | 120 | 70545 | 44890 | 71998.942 | 13.889 |
| binary-argb1555 | 2 | 0 | 120 | 54074 | 23119 | 54999.833 | 18.182 |
| binary-argb1555 | 2 | 1 | 120 | 31697 | 23109 | 33000.242 | 30.303 |
| dual-field | 0 | 0 | 120 | 74960 | 42568 | 75999.85 | 13.158 |
| dual-field | 0 | 1 | 120 | 68536 | 42532 | 69999.85 | 14.286 |
| dual-field | 1 | 0 | 120 | 72949 | 41038 | 73998.925 | 13.514 |
| dual-field | 1 | 1 | 120 | 66694 | 41040 | 67999.042 | 14.706 |
| dual-field | 2 | 0 | 120 | 52704 | 21750 | 53999.775 | 18.519 |
| dual-field | 2 | 1 | 120 | 31655 | 21743 | 33000.175 | 30.303 |
| layered-four-layer | 0 | 0 | 120 | 154108 | 121743 | 155002.658 | 6.452 |
| layered-four-layer | 0 | 1 | 120 | 147780 | 121726 | 149003.017 | 6.711 |
| layered-four-layer | 1 | 0 | 120 | 104406 | 72481 | 105561.9 | 9.473 |
| layered-four-layer | 1 | 1 | 120 | 98138 | 72488 | 99302.767 | 10.07 |
| layered-four-layer | 2 | 0 | 120 | 70103 | 39148 | 71367.083 | 14.012 |
| layered-four-layer | 2 | 1 | 120 | 40455 | 39159 | 41691.958 | 23.985 |
| masked-field | 0 | 0 | 120 | 95032 | 63121 | 96001.9 | 10.416 |
| masked-field | 0 | 1 | 120 | 88778 | 63124 | 90000.633 | 11.111 |
| masked-field | 1 | 0 | 120 | 70452 | 38548 | 71993.075 | 13.89 |
| masked-field | 1 | 1 | 120 | 64186 | 38553 | 65001.433 | 15.384 |
| masked-field | 2 | 0 | 120 | 51643 | 20572 | 53000.125 | 18.868 |
| masked-field | 2 | 1 | 120 | 31649 | 20562 | 33000.317 | 30.303 |
| rgb222-half | 0 | 0 | 120 | 77829 | 45732 | 78998.0 | 12.659 |
| rgb222-half | 0 | 1 | 120 | 71508 | 45710 | 72997.958 | 13.699 |
| rgb222-half | 1 | 0 | 120 | 71649 | 39732 | 72993.842 | 13.7 |
| rgb222-half | 1 | 1 | 120 | 65385 | 39740 | 66644.158 | 15.005 |
| rgb222-half | 2 | 0 | 120 | 52286 | 21329 | 53438.333 | 18.713 |
| rgb222-half | 2 | 1 | 120 | 31644 | 21326 | 33000.317 | 30.303 |
| rgb222-invert | 0 | 0 | 120 | 79265 | 46905 | 80279.217 | 12.457 |
| rgb222-invert | 0 | 1 | 120 | 72931 | 46881 | 73996.125 | 13.514 |
| rgb222-invert | 1 | 0 | 120 | 73342 | 41440 | 74594.825 | 13.406 |
| rgb222-invert | 1 | 1 | 120 | 67079 | 41433 | 67994.783 | 14.707 |
| rgb222-invert | 2 | 0 | 120 | 52932 | 21980 | 53997.608 | 18.519 |
| rgb222-invert | 2 | 1 | 120 | 31657 | 21970 | 33000.208 | 30.303 |
| rgba2222-four | 0 | 0 | 120 | 79883 | 47776 | 80995.25 | 12.346 |
| rgba2222-four | 0 | 1 | 120 | 73554 | 47754 | 74995.058 | 13.334 |
| rgba2222-four | 1 | 0 | 120 | 74775 | 42878 | 75995.392 | 13.159 |
| rgba2222-four | 1 | 1 | 120 | 68511 | 42862 | 69995.642 | 14.287 |
| rgba2222-four | 2 | 0 | 120 | 53433 | 22479 | 54980.233 | 18.188 |
| rgba2222-four | 2 | 1 | 120 | 31678 | 22470 | 33000.375 | 30.303 |

## Precomputed blending

| Operation | Rows | n per path | Scalar median,us | Packed median,us | Scalar/packed |
| --- | ---: | ---: | ---: | ---: | ---: |
| constant | 8 | 768 | 310 | 235 | 1.319 |
| constant | 16 | 768 | 619 | 470 | 1.317 |
| mask | 8 | 768 | 342 | 310 | 1.103 |
| mask | 16 | 768 | 683 | 619 | 1.103 |
| a1 | 8 | 768 | 272 | 246 | 1.106 |
| a1 | 16 | 768 | 544 | 491 | 1.108 |
| 2222 | 8 | 768 | 440 | 435 | 1.011 |
| 2222 | 16 | 768 | 880 | 870 | 1.011 |
| 2222-four | 8 | 768 | 608 | 608 | 1.0 |
| 2222-four | 16 | 768 | 1223 | 1223 | 1.0 |
| 2222-invert | 8 | 768 | 446 | 440 | 1.014 |
| 2222-invert | 16 | 768 | 891 | 880 | 1.012 |

## Procedural compositor tiles

| Scene | Rows | n per path | Scalar median,us | Packed median,us |
| --- | ---: | ---: | ---: | ---: |
| dual-field | 8 | 768 | 1409 | 1365 |
| dual-field | 16 | 768 | 2817 | 2730 |
| masked-field | 8 | 768 | 2138 | 1531 |
| masked-field | 16 | 768 | 4277 | 3061 |
| layered-four-layer | 8 | 768 | 4074 | 2463 |
| layered-four-layer | 16 | 768 | 8142 | 5067 |
| binary-argb1555 | 8 | 768 | 1760 | 1505 |
| binary-argb1555 | 16 | 768 | 3523 | 3025 |
| rgb222-half | 8 | 768 | 1541 | 1346 |
| rgb222-half | 16 | 768 | 3090 | 2695 |
| rgba2222-four | 8 | 768 | 1608 | 1449 |
| rgba2222-four | 16 | 768 | 3225 | 2907 |
| rgb222-invert | 8 | 768 | 1572 | 1403 |
| rgb222-invert | 16 | 768 | 3153 | 2823 |
