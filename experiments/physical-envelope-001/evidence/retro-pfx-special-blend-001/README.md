# PFX specialized blend candidate 001

Status: **A_B_COMPLETE_EQUIVALENT_SPEEDUP**.

The candidate selects the blend operator once before entering the pixel and
harmonic loops, then uses a compile-time blend implementation. The reference
executes its runtime blend switch inside each harmonic term. Physical O3 A/B
confirmed lower completed-frame intervals on all six measured tuples without
changing RGB565 output, heap use or the allowed CPU/LCD clocks.

The source archive, build logs, host stdout, assembly listings, image hashes and
exact input hashes are recorded alongside this note. The retained, physically
qualified baseline is O3 SHA-256 `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`.

## Validation

- Native O2, O3 and UBSan: equivalent output for all 128 layer/detail/blend
  tuples and 64 high-tick boundary cases; physical frame-17 hash
  `5dae1f81` matches.
- ESP32 target O2 and O3 builds pass. Both report 40,936 bytes static RAM.
- Candidate O3 flash use is 596,273
  bytes by PlatformIO; same-source reference O3 uses
  594,405 bytes.
- Physical A/B and full raw captures:
  [`physical-ab-001/README.md`](physical-ab-001/README.md).
- Expanded physical comparison across every blend mode at 4×2 and 8×4:
  [`physical-ab-002/README.md`](physical-ab-002/README.md). Across those eight
  matched cases, p95 interval reduction ranged from 6.92% to 27.85%; every
  RGB565 hash and paired before/after GRAM snapshot matched, and every
  heap-integrity check passed. The baseline O3 image was restored after the
  comparison and reproduced its 4×2 product result across five recovery
  repeats.
- At 1×1, specialized blend speedups were 13.49% average-sum, 5.86% product,
  15.29% absolute-difference and 11.76% sign-gated. Product blend improved
  9.11% in the earlier 4×2 product-only comparison and 6.92% in the earlier
  8×4 product-only comparison. The all-mode matched results are in the new
  report above.
- Both candidate and restored-baseline 20×120-frame stability cohorts passed
  the 24 fps p95 threshold 20/20 times. Candidate interval p95 ranged
  36248–36249 µs;
  baseline ranged
  38503–38505 µs.
- The candidate was flashed only after the COM28 MAC matched the mission board.
  The retained baseline image was restored after that earlier comparison. The
  later stream16/PIPE1 blend-mode and eight-way transport campaign is recorded
  in [`PHYSICAL-AB-003-004-REPORT.md`](PHYSICAL-AB-003-004-REPORT.md).

## Follow-up: specialized 3×1 blends and transfer schedule

The follow-up uses the exact-output O3 specialized image, SHA-256
`52994501c944adfd5f9ac0341f64657d43f844b0a660efa29f3df06caf15644e`.
At stream16/PIPE1, all four 3×1 blend operators pass the 16 fps interval
target. Relative to the retained O3 baseline, the interval reductions are
14.64% average-sum, 1.12% product, 13.05% absolute-difference and 8.16%
sign-gated. The frame hashes and native LCD GRAM bytes remain exact.

Eight physical transfer/PIPE configurations then held the sign-gated 3×1
tuple constant. Stream16/PIPE1 had the lowest candidate p95 at 54.618 ms;
direct16/PIPE1, stream8/PIPE1 and stream4/PIPE1 were within 0.34 ms. PIPE0
streaming was slightly slower, and legacy4/PIPE0 reached only 15.04 fps. The
measurements support stream16/PIPE1 as the default for this workload, without
showing a useful speed gain from smaller streamed tiles. Full matched results,
raw evidence and the validator are linked above.

The specialized O3 image is installed on the mission CYD at COM28 and remained
in `live_pfx` through the later ten-minute soak, recovery, blend and transport
checks. COM16 and COM27 were not used. The additional runs and screenshots are
in [`PHYSICAL-AB-005-009-REPORT.md`](PHYSICAL-AB-005-009-REPORT.md).

At 1×1, absolute-difference and sign-gated reach 29.42 and 29.43 fps while
product reaches 27.59 fps; all three outputs remain full quality and have
distinct stable frame hashes. Direct16/PIPE1 is 42 µs slower than stream16/PIPE1
for sign-gated 1×1 and does not cross 30 fps. Five final stream16/PIPE1 repeats
then passed 29 fps with the same hash and pixels. The mission CYD now runs
sign-gated 1×1 on stream16/PIPE1 (`live_pfx`).

See `build-manifest.json` for checksums and `assembly/` for the exact target
listings. The full binary/source provenance and flash logs are recorded in the
build manifest.
