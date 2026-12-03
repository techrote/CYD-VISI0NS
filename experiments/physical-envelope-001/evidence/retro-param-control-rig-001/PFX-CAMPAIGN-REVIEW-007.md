# PFX campaign review 007 — soak, recovery and the 29 fps edge

Date: 2026-12-03  
Status: follow-up passed; this physical campaign remains open.

## Qualification performed

This continuation exercised the installed specialized O3 PFX image on the
verified mission CYD at COM28. No new flash was performed. The candidate is
O3 SHA-256 `52994501c944adfd5f9ac0341f64657d43f844b0a660efa29f3df06caf15644e`,
with source digest
`ff769721be5a7bd2e5c350f3f1cccd66e38586874116269ab1afd4cae7dcf2d8`. CPU and
LCD clocks stayed at 240/40 MHz. COM16 and COM27 were untouched.

The work used a 600-second live preview at sign-gated 3×1, followed by five
120-frame repeats. A 1×1 product recovery then ran 20 × 120 frames, followed
by a five-repeat sweep of all four blend operators at 1×1. Finally, direct
16-row/PIPE1 transfer was compared with stream16/PIPE1 for sign-gated 1×1.
All timing is completed frame-service interval; it is not optical panel
scanout.

## Results

| Configuration | Repeats | p95 interval | Rate from p95 | Result |
| --- | ---: | ---: | ---: | --- |
| Sign-gated 3×1, stream16/PIPE1, after 600-second live hold | 5 | 54.618 ms | 18.31 fps | Exact repeat timing and frame hash; no serial reset/error |
| Product 1×1 recovery, stream16/PIPE1 | 20 | 36.248–36.249 ms | 27.59 fps worst repeat | 20/20 pass 24 fps; also passes 26 fps |
| Average-sum 1×1, stream16/PIPE1 | 5 | 35.272 ms | 28.35 fps | Misses 29 fps |
| Product 1×1, stream16/PIPE1 | 5 | 36.249 ms | 27.59 fps | Misses 29 fps |
| Absolute-difference 1×1, stream16/PIPE1 | 5 | 33.988 ms | 29.42 fps | Passes 29 fps; misses 30 fps |
| Sign-gated 1×1, stream16/PIPE1 | 5 | 33.976 ms | 29.43 fps | Passes 29 fps; misses 30 fps |
| Sign-gated 1×1, direct16/PIPE1 | 5 | 34.018 ms | 29.40 fps | 42 µs slower than stream; misses 30 fps |
| Final sign-gated 1×1, stream16/PIPE1 requalification | 5 | 33.975–33.976 ms | 29.43 fps | Passes 29 fps; left active |

No measured 1×1 blend reaches 30 fps. The exact-output O3 specialization
improves the minimum-work product recovery from the retained baseline maximum
p95 of 38.505 ms to 36.249 ms (5.86%). At the same workload, the two faster
operators are absolute-difference and sign-gated. Their 1×1 patterns are
distinct and stable; the selected blend is a visual parameter rather than an
approximation or quality-reduction switch.

The direct-transfer path does not close the 30 fps gap: it is 42 µs slower
than streamed transfer in the matched sign-gated 1×1 repeats, with identical
frame hashes and GRAM bytes. Stream16/PIPE1 remains the recommended path. The
direct-path capture was followed by five repeats after restoring stream16/PIPE1.
This final run passed 29 fps with the same frame hash; COM28 was left active on
the fastest measured setting.

## Image and stability checks

The ten-minute live window ended with five identical 54.618 ms p95 results,
stable frame hash `8659a381`, and intact heap checks. Pre- and post-soak LCD
GRAM bytes matched the retained baseline exactly. Product recovery retained
frame hash `91c5c6d9` and exact baseline RGB565 bytes in both readbacks; all 20
heap checks passed. The four blend modes each held one stable frame hash over
five repeats, and each before/after GRAM pair matched internally. The product
mode’s GRAM also matches the same-tuple retained baseline. The other three
blend variants are not represented as direct same-tuple physical-baseline
comparisons in this cohort.

Raw UART hashes, receipts, results, 2,400-sample captures, image provenance,
four representative native-size GRAM previews and the reproducible validator
are recorded in
[`PHYSICAL-AB-005-009-REPORT.md`](../retro-pfx-special-blend-001/PHYSICAL-AB-005-009-REPORT.md).
The validator is
[`validate_pfx_special_blend_followup.py`](../../tools/validate_pfx_special_blend_followup.py).
It passed all five new physical cohorts and their matched baseline checks.

## Cumulative PFX record

The previous review counted 106 completed benchmark directories, 235
configuration instances, 1,371 repeated measurement records and 164,520 raw
timing samples through the 3×1 transport campaign. These five new cohorts add
eight configuration instances, 55 repeated measurement records and 6,600 raw
timing samples. The resulting cumulative total is **111 directories, 243
configuration instances, 1,426 repeated records and 171,120 raw timing
samples**. The 1×1 blend sweep contributes four configurations; the other four
cohorts each contribute one. Live-status checks and incomplete host attempts
remain excluded.

## Next step

The mission CYD is now back on the best measured stream16/PIPE1 sign-gated 1×1
setting and remains `live_pfx`. Continue with quality-preserving inner-loop and
overlap experiments aimed at the remaining 0.643 ms gap to 30 fps. Do not
claim a universal 30 fps mode from these minimum-load results; they establish
the observed 29 fps edge under the stated clocks and tuple.
