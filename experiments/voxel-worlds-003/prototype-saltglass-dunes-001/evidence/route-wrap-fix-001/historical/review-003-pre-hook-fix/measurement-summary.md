# Saltglass route-wrap native measurement

Run: 2026-12-04, MSVC Release x64 host; standalone scene harness.

| Palette | 180-frame host mean ms | Host max ms | Wraps exercised | Max terrain row-edge delta | Route wrap delta Q8 | Seam 1 pixels / adjacent max | Seam 2 pixels / adjacent max | Max projection visits |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Roseglass | 0.367272 | 1.6066 | 2 | 8 | 24 | 31,179 / 33,347 | 31,179 / 33,347 | 11,520 |
| Blue Salt | 0.340116 | 0.9537 | 2 | 10 | 24 | 31,874 / 34,145 | 31,874 / 34,145 | 11,520 |
| Verdigris | 0.409835 | 1.8958 | 2 | 8 | 24 | 32,112 / 35,328 | 32,112 / 35,328 | 11,520 |

For each palette, 402 max-pace updates crossed the row 127→0 seam twice.
Serial and four-thread state and RGB565 outputs matched at every step. Direct
terrain-edge and route-delta assertions passed. The route helper used the
actual 32760→160 Q8 camera step; the seam pixel assertion passed only when each
seam changed no more pixels than the largest ordinary neighboring step. The
scene stayed within the 11,520 projection-visit cap. The previous evidence
snapshot (28 files listed in its SHA-256 manifest) is preserved under
`../historical/review-002-pre-supersede/`;
all 23 matching PNG, PPM and CSV captures are byte-identical to this run.

These are desktop times only. They are not target FPS evidence. The current
physical acceptance gate is strictly above 28 FPS on every measured frame
(interval ≤35,714 µs); it remains unqualified. Xtensa GCC 8.4
accepted the scene at `-O2` with `-Wconversion -Werror=conversion`; the
standalone object text size is 7,047 bytes. No linked firmware or physical
measurement was produced.
