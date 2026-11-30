# Physical compositing report

Only complete, raw-hash-verified matching fresh-boot captures are pooled. Identity, source, firmware, configuration and membership are in captures.json. Exact raw/hash grids, all paired outputs and deterministic hash equality across cohorts are validated.

CBR: precomputed blending, size0=8 rows,size1=16 rows; names distinguish constant, per-pixel mask, ARGB1555 alpha1, RGB222 coverage/control and full RGBA2222, each scalar/packed. CKR: x=0,y=112 procedural tile; size0=8 rows,size1=16 rows; method0=scalar,1=packed. Each case has 256 samples/repetition and 3 repetitions.

CFR/CFC/CFW/CFI: frame call/foreground compute/submission+wait/completion interval including yield. Variants0=scalar-native,1=packed-native,2=packed-wire; strategy0=wait-each,1=pipeline; 40 samples/repetition,3 repetitions. Frame hashes cover only the final tile after DMA drain and byte-order normalization. COMPCHECK covers full logical frames at five phases. Spans are not CPU occupancy or optical scanout. Nearest-rank p99 requires n>=100.

| Scene | Variant | Strategy | n | Frame median,us | Compute median,us | Mean completion interval,us | FPS |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| binary-argb1555 | 0 | 0 | 240 | 84779 | 52874 | 85999.163 | 11.628 |
| binary-argb1555 | 0 | 1 | 240 | 78520 | 52873 | 79999.462 | 12.5 |
| binary-argb1555 | 1 | 0 | 240 | 76811 | 44889 | 77999.196 | 12.821 |
| binary-argb1555 | 1 | 1 | 240 | 70546 | 44888 | 71998.929 | 13.889 |
| binary-argb1555 | 2 | 0 | 240 | 54074 | 23120 | 54999.821 | 18.182 |
| binary-argb1555 | 2 | 1 | 240 | 31697 | 23109 | 33000.246 | 30.303 |
| dual-field | 0 | 0 | 240 | 74960 | 42567 | 75999.85 | 13.158 |
| dual-field | 0 | 1 | 240 | 68537 | 42532 | 69999.879 | 14.286 |
| dual-field | 1 | 0 | 240 | 72949 | 41038 | 73998.925 | 13.514 |
| dual-field | 1 | 1 | 240 | 66694 | 41040 | 67999.042 | 14.706 |
| dual-field | 2 | 0 | 240 | 52704 | 21750 | 53999.762 | 18.519 |
| dual-field | 2 | 1 | 240 | 31655 | 21743 | 33000.167 | 30.303 |
| layered-four-layer | 0 | 0 | 240 | 154108 | 121743 | 155002.654 | 6.452 |
| layered-four-layer | 0 | 1 | 240 | 147780 | 121727 | 149003.021 | 6.711 |
| layered-four-layer | 1 | 0 | 240 | 104406 | 72481 | 105561.904 | 9.473 |
| layered-four-layer | 1 | 1 | 240 | 98138 | 72487 | 99290.267 | 10.071 |
| layered-four-layer | 2 | 0 | 240 | 70103 | 39148 | 71367.092 | 14.012 |
| layered-four-layer | 2 | 1 | 240 | 40456 | 39159 | 41691.946 | 23.985 |
| masked-field | 0 | 0 | 240 | 95032 | 63121 | 96001.904 | 10.416 |
| masked-field | 0 | 1 | 240 | 88778 | 63124 | 90000.637 | 11.111 |
| masked-field | 1 | 0 | 240 | 70453 | 38549 | 71993.079 | 13.89 |
| masked-field | 1 | 1 | 240 | 64187 | 38554 | 65001.433 | 15.384 |
| masked-field | 2 | 0 | 240 | 51643 | 20572 | 53000.133 | 18.868 |
| masked-field | 2 | 1 | 240 | 31649 | 20563 | 33000.321 | 30.303 |
| rgb222-half | 0 | 0 | 240 | 77829 | 45732 | 78998.004 | 12.659 |
| rgb222-half | 0 | 1 | 240 | 71508 | 45713 | 72997.954 | 13.699 |
| rgb222-half | 1 | 0 | 240 | 71649 | 39734 | 72993.846 | 13.7 |
| rgb222-half | 1 | 1 | 240 | 65385 | 39739 | 66644.171 | 15.005 |
| rgb222-half | 2 | 0 | 240 | 52288 | 21330 | 53438.338 | 18.713 |
| rgb222-half | 2 | 1 | 240 | 31644 | 21327 | 33000.325 | 30.303 |
| rgb222-invert | 0 | 0 | 240 | 79265 | 46905 | 80279.167 | 12.457 |
| rgb222-invert | 0 | 1 | 240 | 72931 | 46881 | 73996.183 | 13.514 |
| rgb222-invert | 1 | 0 | 240 | 73342 | 41440 | 74578.163 | 13.409 |
| rgb222-invert | 1 | 1 | 240 | 67079 | 41433 | 67994.746 | 14.707 |
| rgb222-invert | 2 | 0 | 240 | 52932 | 21979 | 53997.575 | 18.519 |
| rgb222-invert | 2 | 1 | 240 | 31657 | 21971 | 33000.217 | 30.303 |
| rgba2222-four | 0 | 0 | 240 | 79884 | 47776 | 80995.242 | 12.346 |
| rgba2222-four | 0 | 1 | 240 | 73554 | 47754 | 74995.058 | 13.334 |
| rgba2222-four | 1 | 0 | 240 | 74775 | 42876 | 75995.396 | 13.159 |
| rgba2222-four | 1 | 1 | 240 | 68511 | 42866 | 69995.637 | 14.287 |
| rgba2222-four | 2 | 0 | 240 | 53433 | 22479 | 54980.221 | 18.188 |
| rgba2222-four | 2 | 1 | 240 | 31678 | 22470 | 33000.371 | 30.303 |

## Precomputed blending

| Operation | Rows | n per path | Scalar median,us | Packed median,us | Scalar/packed |
| --- | ---: | ---: | ---: | ---: | ---: |
| constant | 8 | 1536 | 310 | 235 | 1.319 |
| constant | 16 | 1536 | 619 | 470 | 1.317 |
| mask | 8 | 1536 | 342 | 310 | 1.103 |
| mask | 16 | 1536 | 683 | 619 | 1.103 |
| a1 | 8 | 1536 | 273 | 246 | 1.11 |
| a1 | 16 | 1536 | 545 | 491 | 1.11 |
| 2222 | 8 | 1536 | 441 | 435 | 1.014 |
| 2222 | 16 | 1536 | 881 | 870 | 1.013 |
| 2222-four | 8 | 1536 | 609 | 609 | 1.0 |
| 2222-four | 16 | 1536 | 1223 | 1223 | 1.0 |
| 2222-invert | 8 | 1536 | 446 | 441 | 1.011 |
| 2222-invert | 16 | 1536 | 891 | 881 | 1.011 |

## Procedural compositor tiles

| Scene | Rows | n per path | Scalar median,us | Packed median,us |
| --- | ---: | ---: | ---: | ---: |
| dual-field | 8 | 1536 | 1409 | 1365 |
| dual-field | 16 | 1536 | 2817 | 2730 |
| masked-field | 8 | 1536 | 2138 | 1531 |
| masked-field | 16 | 1536 | 4277 | 3061 |
| layered-four-layer | 8 | 1536 | 4074 | 2463 |
| layered-four-layer | 16 | 1536 | 8142 | 5067 |
| binary-argb1555 | 8 | 1536 | 1760 | 1505 |
| binary-argb1555 | 16 | 1536 | 3523 | 3025 |
| rgb222-half | 8 | 1536 | 1542 | 1346 |
| rgb222-half | 16 | 1536 | 3091 | 2695 |
| rgba2222-four | 8 | 1536 | 1608 | 1449 |
| rgba2222-four | 16 | 1536 | 3225 | 2908 |
| rgb222-invert | 8 | 1536 | 1573 | 1404 |
| rgb222-invert | 16 | 1536 | 3153 | 2824 |
