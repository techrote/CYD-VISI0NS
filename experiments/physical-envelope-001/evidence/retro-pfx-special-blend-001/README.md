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
- At 1×1, specialized blend speedups were 13.49% average-sum, 5.86% product,
  15.29% absolute-difference and 11.76% sign-gated. Product blend improved
  9.11% at 4×2 and 6.92% at 8×4. Both before/after GRAM reads and all frame
  hashes matched exactly.
- Both candidate and restored-baseline 20×120-frame stability cohorts passed
  the 24 fps p95 threshold 20/20 times. Candidate interval p95 ranged
  36248–36249 µs;
  baseline ranged
  38503–38505 µs.
- The candidate was flashed only after the COM28 MAC matched the mission board.
  The retained baseline image was restored afterward. Final baseline renderer
  state: `live_pfx`.

See `build-manifest.json` for checksums and `assembly/` for the exact target
listings. The full binary/source provenance and flash logs are recorded in the
build manifest.
