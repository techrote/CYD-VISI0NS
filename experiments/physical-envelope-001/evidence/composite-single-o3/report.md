# Physical compositing report

Only complete, raw-hash-verified matching fresh-boot captures are pooled. Identity, source, firmware, configuration and membership are in captures.json. Exact raw/hash grids, all paired outputs and deterministic hash equality across cohorts are validated.

CBR: precomputed blending, size0=8 rows,size1=16 rows; names distinguish constant, per-pixel mask, ARGB1555 alpha1, RGB222 coverage/control and full RGBA2222, each scalar/packed. CKR: x=0,y=112 procedural tile; size0=8 rows,size1=16 rows; method0=scalar,1=packed. Each case has 256 samples/repetition and 3 repetitions.

CFR/CFC/CFW/CFI: frame call/foreground compute/submission+wait/completion interval including yield. Variants0=scalar-native,1=packed-native,2=packed-wire; strategy0=wait-each,1=pipeline; 40 samples/repetition,3 repetitions. Frame hashes cover only the final tile after DMA drain and byte-order normalization. COMPCHECK covers full logical frames at five phases. Spans are not CPU occupancy or optical scanout. Nearest-rank p99 requires n>=100.

| Scene | Variant | Strategy | n | Frame median,us | Compute median,us | Mean completion interval,us | FPS |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| binary-argb1555 | 0 | 0 | 120 | 84749 | 52878 | 85999.242 | 11.628 |
| binary-argb1555 | 0 | 1 | 120 | 78488 | 52867 | 79999.492 | 12.5 |
| binary-argb1555 | 1 | 0 | 120 | 76764 | 44884 | 77999.325 | 12.821 |
| binary-argb1555 | 1 | 1 | 120 | 70512 | 44897 | 71999.092 | 13.889 |
| binary-argb1555 | 2 | 0 | 120 | 75894 | 44926 | 76999.067 | 12.987 |
| binary-argb1555 | 2 | 1 | 120 | 46236 | 44928 | 46999.1 | 21.277 |
| dual-field | 0 | 0 | 120 | 74225 | 42354 | 74999.733 | 13.333 |
| dual-field | 0 | 1 | 120 | 67963 | 42344 | 69000.108 | 14.493 |
| dual-field | 1 | 0 | 120 | 72610 | 40725 | 73998.667 | 13.514 |
| dual-field | 1 | 1 | 120 | 66339 | 40712 | 67832.258 | 14.742 |
| dual-field | 2 | 0 | 120 | 72800 | 41848 | 73998.742 | 13.514 |
| dual-field | 2 | 1 | 120 | 43140 | 41852 | 43998.825 | 22.728 |
| layered-four-layer | 0 | 0 | 120 | 153918 | 121687 | 155002.525 | 6.452 |
| layered-four-layer | 0 | 1 | 120 | 147826 | 121743 | 149002.783 | 6.711 |
| layered-four-layer | 1 | 0 | 120 | 104134 | 71896 | 105362.758 | 9.491 |
| layered-four-layer | 1 | 1 | 120 | 98038 | 71937 | 99245.625 | 10.076 |
| layered-four-layer | 2 | 0 | 120 | 105121 | 74147 | 106311.683 | 9.406 |
| layered-four-layer | 2 | 1 | 120 | 75456 | 74154 | 76556.142 | 13.062 |
| masked-field | 0 | 0 | 120 | 95240 | 63245 | 96001.6 | 10.416 |
| masked-field | 0 | 1 | 120 | 89072 | 63236 | 90001.675 | 11.111 |
| masked-field | 1 | 0 | 120 | 70401 | 38530 | 71842.9 | 13.919 |
| masked-field | 1 | 1 | 120 | 64145 | 38533 | 65001.583 | 15.384 |
| masked-field | 2 | 0 | 120 | 70290 | 39334 | 71176.208 | 14.05 |
| masked-field | 2 | 1 | 120 | 40622 | 39331 | 42001.383 | 23.809 |
| rgb222-half | 0 | 0 | 120 | 77509 | 45636 | 78998.058 | 12.659 |
| rgb222-half | 0 | 1 | 120 | 71243 | 45637 | 72081.525 | 13.873 |
| rgb222-half | 1 | 0 | 120 | 76678 | 44440 | 77997.633 | 12.821 |
| rgb222-half | 1 | 1 | 120 | 70532 | 44449 | 71998.1 | 13.889 |
| rgb222-half | 2 | 0 | 120 | 76017 | 45060 | 76997.425 | 12.987 |
| rgb222-half | 2 | 1 | 120 | 46363 | 45069 | 47739.175 | 20.947 |
| rgb222-invert | 0 | 0 | 120 | 79169 | 46928 | 80004.058 | 12.499 |
| rgb222-invert | 0 | 1 | 120 | 72906 | 46927 | 73995.65 | 13.514 |
| rgb222-invert | 1 | 0 | 120 | 73336 | 41448 | 74527.958 | 13.418 |
| rgb222-invert | 1 | 1 | 120 | 67060 | 41439 | 67994.867 | 14.707 |
| rgb222-invert | 2 | 0 | 120 | 73456 | 42503 | 74861.042 | 13.358 |
| rgb222-invert | 2 | 1 | 120 | 43795 | 42508 | 44994.558 | 22.225 |
| rgba2222-four | 0 | 0 | 120 | 80158 | 47929 | 80995.342 | 12.346 |
| rgba2222-four | 0 | 1 | 120 | 74006 | 47912 | 74995.917 | 13.334 |
| rgba2222-four | 1 | 0 | 120 | 73581 | 41698 | 74994.95 | 13.334 |
| rgba2222-four | 1 | 1 | 120 | 67320 | 41698 | 68478.475 | 14.603 |
| rgba2222-four | 2 | 0 | 120 | 73651 | 42693 | 74994.983 | 13.334 |
| rgba2222-four | 2 | 1 | 120 | 43987 | 42697 | 44994.758 | 22.225 |

## Precomputed blending

| Operation | Rows | n per path | Scalar median,us | Packed median,us | Scalar/packed |
| --- | ---: | ---: | ---: | ---: | ---: |
| constant | 8 | 768 | 310 | 235 | 1.319 |
| constant | 16 | 768 | 619 | 470 | 1.317 |
| mask | 8 | 768 | 342 | 310 | 1.103 |
| mask | 16 | 768 | 683 | 619 | 1.103 |
| a1 | 8 | 768 | 273 | 246 | 1.11 |
| a1 | 16 | 768 | 545 | 491 | 1.11 |
| 2222 | 8 | 768 | 441 | 747 | 0.59 |
| 2222 | 16 | 768 | 881 | 1501 | 0.587 |
| 2222-four | 8 | 768 | 609 | 750 | 0.812 |
| 2222-four | 16 | 768 | 1223 | 1506 | 0.812 |
| 2222-invert | 8 | 768 | 446 | 441 | 1.011 |
| 2222-invert | 16 | 768 | 891 | 881 | 1.011 |

## Procedural compositor tiles

| Scene | Rows | n per path | Scalar median,us | Packed median,us |
| --- | ---: | ---: | ---: | ---: |
| dual-field | 8 | 768 | 1409 | 1355 |
| dual-field | 16 | 768 | 2817 | 2710 |
| masked-field | 8 | 768 | 2138 | 1529 |
| masked-field | 16 | 768 | 4277 | 3058 |
| layered-four-layer | 8 | 768 | 4074 | 2426 |
| layered-four-layer | 16 | 768 | 8142 | 4968 |
| binary-argb1555 | 8 | 768 | 1760 | 1505 |
| binary-argb1555 | 16 | 768 | 3523 | 3025 |
| rgb222-half | 8 | 768 | 1542 | 1493 |
| rgb222-half | 16 | 768 | 3091 | 3009 |
| rgba2222-four | 8 | 768 | 1608 | 1412 |
| rgba2222-four | 16 | 768 | 3225 | 2839 |
| rgb222-invert | 8 | 768 | 1573 | 1405 |
| rgb222-invert | 16 | 768 | 3153 | 2825 |
