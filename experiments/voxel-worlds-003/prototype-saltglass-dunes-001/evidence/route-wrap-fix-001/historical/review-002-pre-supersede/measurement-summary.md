# Saltglass route-wrap native measurement

Run: 2026-12-04, MSVC Release x64 host; standalone scene harness.

| Palette | 180-frame host mean ms | Host max ms | Wraps exercised | Max terrain row-edge delta | Route wrap delta Q8 | Seam 1 pixels / adjacent max | Seam 2 pixels / adjacent max | Max projection visits |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Roseglass | 0.285265 | 0.6034 | 2 | 8 | 17 | 31,179 / 33,347 | 31,179 / 33,347 | 11,520 |
| Blue Salt | 0.266567 | 0.3852 | 2 | 10 | 17 | 31,874 / 34,145 | 31,874 / 34,145 | 11,520 |
| Verdigris | 0.289127 | 0.4992 | 2 | 8 | 17 | 32,112 / 35,328 | 32,112 / 35,328 | 11,520 |

For each palette, 402 max-pace updates crossed the row 127→0 seam twice.
Serial and four-thread state and RGB565 outputs matched at every step. Direct
terrain-edge and route-delta assertions passed; the scene stayed within the
11,520 projection-visit cap.

These are desktop times only. They are not target FPS evidence. Xtensa GCC 8.4
accepted the scene at `-O2` with `-Wconversion -Werror=conversion`; the
standalone object text size is 7,047 bytes. No linked firmware or physical
measurement was produced.
