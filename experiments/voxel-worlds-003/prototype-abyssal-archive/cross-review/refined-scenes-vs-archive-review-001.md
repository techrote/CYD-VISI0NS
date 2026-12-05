# Refined voxel candidates: Skyreef v002, Saltglass wrap fix, and Abyssal Archive

**Review date:** 2026-12-04. Read-only review of scene sources, native harnesses,
run logs, target compiler records and current contact sheets. No scene or
firmware source was changed. The physical goal is now **every measured frame
interval ≤35,714 µs** (the owner’s strict >28 FPS gate); none of these candidates
has been physically measured against it.

## Comparison

| Candidate | Visual read | Static workload and evidence | Main caveat |
|---|---|---|---|
| **Skyreef / Cloudreef v002** | The three palettes now look distinct and the shadowed mesa faces make the floating-island idea read clearly. It has the strongest instant spectacle, with a sun and layered cliffs over a cloud sea. Some nearby formations crop at the top and sides, filling much of the view; check that occlusion in a physical fly-through. | 101,376-byte arena; ≤14,080 map samples/update; ≤76,800 output writes. The material≥2 path performs two extra reciprocal projections per sample. Native evidence covers 540 timed host frames, 12 RGB565 golden hashes, serial/four-thread parity and horizon endpoints. Xtensa syntax check passed. | The reciprocal and underside/cloud shading work per visible material sample is heavier than the raw sample cap alone suggests. Host timing is not target timing. No linked image or panel capture. |
| **Saltglass Dunes route-wrap-fix-001** | The open, irregular shoulders and winding salt ribbon give the clearest low-flight route. Its stepped warm/cool palettes are attractive; the high shoulders still frame the route like a valley, which is a coherent style rather than a broad open plain. | 101,376-byte arena; lowest cap at **11,520** samples/update. Projection uses a 1,369-byte projected-row table plus ray/route tables and does no trigonometry or division in the steady sample loop. Native evidence covers 180 host frames and 402 maximum-pace steps per palette, exact serial/four-thread output parity, two captured wraps, and the cap. Xtensa syntax passed; standalone object text is 7,047 bytes, not linked flash size. | Wrap images are captured at the actual seam, but the direct route-delta probe and the comments use the wrong post-wrap Q8 phase: max pace advances 168 Q8 per update, so first post-wrap is 160 (step 195) and second is 152 (step 390), not 112. Correct that probe/report before treating its route-delta number as wrap evidence. The captured pixel seam check itself does exercise the actual crossings. |
| **Abyssal Archive** | The most immediately legible built interior: a centered water channel, receding piers, vault ribs and a warm gate create a clear nave. Its contact sheet is less varied in silhouette and material texture than the two new outdoor scenes, but it has a distinct enclosed-world role. | 101,376-byte arena; native 128-update capture reports 14,944 average and 15,764 maximum depth samples. Target `-Os`/`-O2`/`-O3` object checks passed with zero divide instructions; these object sizes are not linked firmware size. | More visits than either refined candidate and `supportsParallelUpdate()` is not enabled. Capture runs two camera loops at pace 0.45, but only records an audition frame at update 47 and checks final/horizon restoration; it does **not** compare seam-adjacent frames. |

## Abyssal loop-seam check

`camera_z_` and the sampled world row both wrap modulo 128. The baked map is
therefore a fixed 128-row loop; its contents repeat exactly on every lap. The
gate period 64 and water shimmer mask 32 align with that loop. Static map
features based on the row hash, vault period 22, lamp period 29 and coral period
67 do not continue as clean motifs across row 127→0, so a motif can be cut at
the loop boundary. This is a seam-review question, not proof of a visible pop.

For the declared default seed, a source-level reproduction of `buildWorld()`
found a maximum height difference of **11/63** between rows 127 and 0, with a
mean difference of 1.51; 16 of 128 material codes differ across those rows.
Ordinary adjacent rows reach a 41-unit maximum height difference and 28
material mismatches, so the seam’s raw map delta is not an outlier. The current
capture harness does not measure projected seam pixels, so the screen-level
result remains unknown.

Before changing Abyssal geometry, add max-pace RGB565 captures immediately
before/after camera wrap for all presets, and compare each seam’s changed-pixel
count with ordinary neighboring route steps. A Saltglass-style bound
(`seam_delta ≤ 2 × neighboring_max + 2,048 pixels`) gives a concrete first
screen-level check. If it fails, make only the incompatible z-dependent map
fields periodic over 128 rows (use periodic/smoothed noise and motif periods
that divide 128), preserving the current 101,376-byte arena, projection work
and narrative. Do not infer a need for this source fix from period arithmetic
alone.

## First physical integration order

**Start with Saltglass**, after correcting the route-phase probe. It combines
the lowest static sample cap with lookup-based projection and a readable
forward path. Then compare Skyreef as the higher-spectacle alternative; its
broader per-sample shading makes it a useful test of visual return per unit of
CPU. Keep Abyssal as the enclosed-world option, with a seam capture added before
using it as an endlessly looping route.

At 40 MHz, sending one 320×240 RGB565 frame requires **30.72 ms** on the wire;
the 35,714 µs gate leaves at most **4,994 µs** for serial rendering and other
work if transfer and compute do not overlap. DMA overlap may change the budget.
For each integrated candidate, hold clocks at 240/40 MHz and measure at least
600 consecutive displayed frames per palette, including maximum pace, eye and
horizon endpoints, a complete route wrap, and serial/parallel modes where
supported. Record every full-frame interval, maximum and p95, deadline misses,
update/present timings, heap and largest free block. These native/host checks
and work caps do not establish >28 FPS on the CYD.

## Evidence paths

- Skyreef: [`README.md`](../../prototype-skyreef-performance-001/README.md),
  [`native-run.txt`](../../prototype-skyreef-performance-001/native-evidence-002/native-run.txt),
  [`contact-sheet.png`](../../prototype-skyreef-performance-001/native-evidence-002/contact-sheet.png)
- Saltglass: [`README.md`](../../prototype-saltglass-dunes-001/README.md),
  [`measurement-summary.md`](../../prototype-saltglass-dunes-001/evidence/route-wrap-fix-001/current/measurement-summary.md),
  [`route-wrap-contact-sheet.png`](../../prototype-saltglass-dunes-001/evidence/route-wrap-fix-001/current/route-wrap-contact-sheet.png)
- Abyssal Archive: [`README.md`](../README.md),
  [`native-capture.txt`](../evidence-native-001/native-capture.txt),
  [`contact.png`](../evidence-native-001/contact.png)
