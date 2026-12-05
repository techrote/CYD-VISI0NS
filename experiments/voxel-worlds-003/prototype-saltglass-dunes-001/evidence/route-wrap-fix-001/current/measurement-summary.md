# Saltglass route-wrap native measurement

Run: 2026-12-04, MSVC Release x64 host; standalone scene harness.

| Palette | 180-frame host mean ms | Host max ms | Wraps exercised | Max terrain row-edge delta | Route wrap delta Q8 | Seam 1 pixels / adjacent max | Seam 2 pixels / adjacent max | Max projection visits |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Roseglass | 0.281229 | 0.3619 | 2 | 8 | 24 | 31,179 / 33,347 | 31,179 / 33,347 | 11,520 |
| Blue Salt | 0.295979 | 0.5549 | 2 | 10 | 24 | 31,874 / 34,145 | 31,874 / 34,145 | 11,520 |
| Verdigris | 0.298891 | 0.4211 | 2 | 8 | 24 | 32,112 / 35,328 | 32,112 / 35,328 | 11,520 |

For each palette, 402 max-pace updates crossed the row 127→0 seam twice.
Serial and four-thread state and RGB565 outputs matched at every step. Direct
terrain-edge and route-delta assertions passed. Both the source test hook and
independent harness validated the actual 32760→160 Q8 camera step and expected
24-unit route change. The seam pixel assertion passed only when each
seam changed no more pixels than the largest ordinary neighboring step. The
scene stayed within the 11,520 projection-visit cap. The previous evidence
snapshot (28 files listed in its SHA-256 manifest) is preserved under
`../historical/review-002-pre-supersede/`, with the pre-hook-fix run preserved
under `../historical/review-003-pre-hook-fix/`;
all 23 matching PNG, PPM and CSV captures are byte-identical to this run.

These are desktop times only. They are not target FPS evidence. The current
physical acceptance gate is strictly above 28 FPS on every measured frame
(interval ≤35,714 µs); it remains unqualified. Xtensa GCC 8.4
accepted the scene at `-O2` with `-Wconversion -Werror=conversion`; the
standalone object text size is 7,047 bytes. No linked firmware or physical
measurement was produced.
