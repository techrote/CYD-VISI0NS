# Native rendering renaissance 001 — first implementation tranche
Source baseline: 1671aa12eabf3c48362a38bd02579a01575ad5e7, PR #26. Candidate 004 remains the installed physical reference. No board or serial-port access.

## Changes
- Exact signed depth rejection before packed-material fetch and reciprocal division in both existing renderers. With ceiling positive, write iff trunc(n/z) < ceiling-horizon. For positive limit use n < limit*z, otherwise n <= (limit-1)*z. The accepted path retains reciprocal correction and all inherited sampling limits.
- Exact discrete per-span fog colors in both voxel renderers. Existing stratification/window/edge decisions and integer rounding retained. Tidelock's constant material spans avoid elevation calculation; no palette or resolution downgrade.
- Two appended native registry families, Renaissance and Expedition, with six procedural presets and the existing 128x128 height/material/indexed output arena. New worlds use higher vertical focal length, periodic corridor and terrain-based eye height, and a slow directional-light variation. Basalt Cathedral and Cloudfall Gorge descend through 96 map cells and ascend over 32; default speed 15 Q8 units/step gives roughly 2185 steps per circuit. Maps repeat at the 128-cell seam; these are not infinite streamed worlds.
- Candidate does not change worker topology, LCD clocks, strips, transport or physical candidate.
- Reference source copies for the six inherited presets are from the exact pinned baseline with factory symbol rename only. CTest compares full RGB565 and state hashes against references and native parallel execution, with mixed parameter extremes. New presets also exercise serial/parallel parity and short-arena refusal. Host timings are isolated update times, not target FPS.

## Historical transport envelope
320x240 RGB565 = 153600 bytes; at 40 MHz ideal payload 30.72 ms. Actual historical presentation approximately 34–35 ms. At 24 FPS, interval budget 41.667 ms. PR #26's performance roadmap records update p50 9.407 / 16.563 / 10.955 ms for Cloudsea/Rift/Lumenopolis respectively. Prior overlapping presentation phases must not be added. No claim of speedup until matched host and subsequent hardware data exist.

## Qualification
Draft/HOLD. Native and target qualification must be assessed on the successor's exact commit. CTest, gallery and target build are supplied by the existing Foundation qualification workflow. No physical run is authorised here. Before any subsequent owner-approved physical evaluation, preserve 004 and compare matching presets and seeds, X/Y 0.5, 30 warmup and 96 frames, at least two repeat cohorts, HUD off, cap 0, rows 16, parallel and compute on, stream, 240/40 MHz. Include heap/largest block/stack, hashes, p50/p95/p99, full wire bytes and independent LCD visual review. Also evaluate all six new presets at low/default/high controls, seam crossing and repeated scene switching. Panel scanout and contact-to-photon remain NOT RUN.

## Explicit limitations
No target measurement, no proof of 24 FPS, no new persistent worker architecture, no streamed infinite world, no completed independent long-duration route campaign, no physical or display qualification. The new visual presets require actual native gallery inspection; intended appearance is not yet acceptance. No reduction of arena or LCD payload. Retain Draft/HOLD.

## Second tranche: route and gallery instrumentation
Two host route tests observe the actual native scene camera, check 4,096 steps each, actual arena height clearance, forward displacement, seam crossing, bounded eye-height change and image diversity. New-world lighting changes the directional slope weights over time. Altitude changes slew by at most two height units/step. The Foundation gallery job now produces matched 12-preset RGB565-derived PNGs, 96-frame serial/parallel benchmark cohorts, source receipts and six new preset WebP animations, including long descent sequences. These are executable qualification gates, not completed evidence.

Local standalone arithmetic witness (GCC C++17, O2, UBSan; reproduced the new inline predicate and fog formula, not a complete repo checkout): PASS 1,792,077 signed visibility comparisons, 256,011 reciprocal corrections against native division, 13,824,000 fog/edge-clamp comparisons. No integrated frame parity or target speed claim follows from this witness.
