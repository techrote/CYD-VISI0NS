# PFX physical campaign continuation queue 001

This is the active execution record for the graphics-only PFX rig on the mission CYD. The tested board is the classic ESP32-D0WD-V3 rev3 at 240 MHz with ILI9341 320×240 RGB565, 40 MHz write SPI and no PSRAM. COM16 and COM27 are other specimens and remain untouched.

## Campaign state

- The original O3 PFX application remains the comparison baseline: SHA-256 `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`, source digest `b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a`.
- Through cohort 108, 97 completed benchmark directories contain 223 parameter configurations and 157,320 raw frame samples. Two incomplete records are retained and separately explained. There are 204 native LCD GRAM readbacks across completed cohorts.
- The user observed a still-looking effect and accepted that benchmark states can be static. PFX speed 0 intentionally freezes phase; speed 4 can make the animation subtle; fixed-tick `SNAP` frames repeat by design. Read-only status checks and live controls showed tick progression while the renderer was active.
- Following manual app restart, the exact baseline image answered on COM28 but returned `PFX_STATUS active=0,tick=0`. That read-only check changed nothing. The controlled benchmark harness subsequently started PFX and left it running at the final workload.
- No direct board access has occurred on COM16 or COM27.

## Results added after the prior queue update

| Cohort | Workload | Interval p95 | Interpretation |
| --- | --- | ---: | --- |
| 103 | 4×2, speed 4 | 109.755 ms | 8 equal harmonics distributed across four layers; paired GRAM `e24d065d`. |
| 104 | 8×1, speed 8 | 111.041–111.044 ms | Same 8 harmonics concentrated across eight layers. |
| 105 | 1×2, speed 8 | 48.499–48.500 ms | Equal 2-term work, fewer layers. |
| 106 | 2×1, speed 8 | 49.147 ms | Equal 2-term work, more layers. |
| 107 | 1×2, all blends | 48.499–53.012 ms | All four modes meet 18 fps; product and sign-gated are fastest. |
| 108 | 2×1, all blends | 49.147–53.658 ms | All four modes meet 18 fps; product and sign-gated are fastest. |

At equal work, 1×2 is 0.647 ms faster than 2×1 at speed 8. The 4×2 run is 1.289 ms faster than 8×1 using maximum p95 across ten repeats. Treat these as small measured differences for these tuples, not a general layer-count rule. Cohorts 107 and 108 contain after-only GRAM captures, not before/after pairs.

The live control evidence includes a speed 0→8→4 preview whose tick advanced by 92 frames during each 10-second settle, a hue cycle and a scale orbit ending back at scale 512. These controls left PFX active. The read-only tick receipts 001–006 sampled a moving renderer without changing parameters.

Full aggregate timing tables and per-cohort evidence are in [PFX physical qualification 001](PHYSICAL-QUALIFICATION-001.md) and [the continuation report](PHYSICAL-QUALIFICATION-002-PIPELINE-AND-BLENDS.md). Reproduce aggregate tables with:

```powershell
python experiments/physical-envelope-001/tools/retro_param_report.py
```

## Exact phase-index cache candidate 001 — complete and rejected

Candidate O3 SHA-256 `52d133b5deeecc62055486b33f9717d7befe1a171006ce2b39035083c06ae7cd` was installed on mission COM28 after MAC verification, exercised at CPU 240 MHz / LCD SPI 40 MHz, then replaced by the retained baseline. Candidate package, image/source archive and all physical evidence are in `evidence/retro-phase-index-cache-001/`.

The matched test used phase 0, speed 8, hue 128, scale 512, product blend, stream16/PIPE1, five 120-frame repeats, and frame-17 GRAM readbacks before and after. All three workloads produced identical RGB565 frame hashes and GRAM readbacks, and every heap integrity check passed. However, candidate 001 was slower at every load:

| Workload | Baseline interval p95 | Cache interval p95 | Change | Candidate free heap | Frame/GRAM match |
| --- | ---: | ---: | ---: | ---: | :---: |
| 1×1, detail 1 | 38.505 ms | 44.318 ms | +15.10% time | 222,796 B (−13,440 B) | yes |
| 4×2, detail 2 | 109.755 ms | 145.546 ms | +32.61% time | 222,796 B (−13,440 B) | yes |
| 8×4, detail 4 | 312.222 ms | 437.009 ms | +39.97% time | 222,796 B (−13,440 B) | yes |

The largest free block stayed 110,580 B. The 1×1 candidate crossed above the 24 FPS interval budget; 8×4 dropped from about 3.20 to 2.29 FPS. At 8×4, separate render/interval p95s were 312.216/312.222 ms on baseline and 437.003/437.009 ms with cache, so computation dominates the LCD transfer cost. The coordinate tables add four memory loads per wave term and 13,440 B static RAM; on this ESP32 that cost outweighs the saved multiplications. **Do not adopt this table-cache strategy for PFX.**

The report and precise raw evidence are in [`physical-ab-001`](../retro-phase-index-cache-001/physical-ab-001/README.md). The report validator now binds the optimization profile, per-workload transport, receipts, raw UART bytes, snapshot metadata and RGB565/PNG payload hashes. Six synthetic tests cover transport cross-assignment, profile mismatch and corrupted evidence.

## Baseline restoration and repeated recovery

The original baseline O3 image (`41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`) was restored at application offset `0x10000`. COM28 matched the mission MAC `b8:bb:11:82:b2:24`; esptool verified the written image hash. Post-flash ID/source provenance matched the retained baseline. Other USB specimens were not opened.

A 20-repeat, 120-frame recovery cohort at the same 1×1 workload passed the 24 FPS p95 threshold 20/20 times. Frame hash `650e8815`, frame-17 GRAM snapshot hashes and heap readings matched the earlier baseline run; interval p95 ranged 38.503–38.505 ms and heap integrity remained clean. The full capture is `evidence/retro-phase-index-cache-001/recovery-baseline-after-cache-001/`. A final one-repeat resume check left PFX active with that same parameter tuple.

The A/B package’s bounded host equivalence tests passed 129 cases at O2/O3, but an independent review found signed 32-bit overflow near `INT32_MAX` in both reference and cache phase-offset expressions. The current test checks a uint32 phase wrap, not the signed boundary. Fix both paths with unsigned modulo-1024 arithmetic and add boundary cases before claiming full tick-domain equivalence or rebuilding the cache candidate. The archived v001 source and binaries are preserved in `source-inputs-v001.zip` and `firmware-*.bin`.

## Next optimisation sequence

1. Keep the mission board on the restored baseline O3 at 240 MHz / 40 MHz, with the 1×1 speed-8 PFX scene running.
2. Address signed phase overflow in both renderers and add O2/O3 host checks around the `INT32_MAX` phase boundary and uint32 wrap. Record a new source digest; keep candidate 001’s slower result intact.
3. Test a no-table, no-extra-RAM optimisation first: inspect Xtensa O3 assembly for multiply hoisting and compare loop-invariant/coordinate factoring against the reference at 1×1, 4×2 and 8×4. Reject any version that only saves CPU cycles in isolated kernels but worsens complete frame intervals.
4. For each candidate, keep the same fixed parameters, 5×120-frame measurements, stream16/PIPE1, native frame-17 GRAM captures, hashes and heap checks. Install only after the guard verifies the mission MAC; write only the application partition and restore baseline after each A/B.

Keep the CPU at 240 MHz and display SPI at 40 MHz. No overclocking, erase, fuse changes or access to COM16/COM27 is authorized.

All serial tools keep DTR/RTS low, identify COM28 before state changes, retain raw UART evidence and use no on-screen text or scaling. Preserve live animation outside explicit benchmark/snapshot windows. No overclocking is approved.

## Follow-on O3 blend specialization — physically qualified

The reference O3 disassembly placed a four-way runtime blend branch in the
inner harmonic loop. Candidate `retro-pfx-special-blend-001` dispatches once to
one of four compile-time blend kernels. Native O2/O3/UBSan equivalence passed
128 layer/detail/blend tuples and 64 high-tick boundary cases. ESP32 O2/O3
builds passed. The target image adds 1,868 bytes of O3 flash occupancy and no
static RAM; benchmark free heap and largest contiguous block remained
236,236/110,580 bytes.

Physical COM28 O3 measurements used 240 MHz CPU, 40 MHz ILI9341 writes,
stream16/PIPE1, 120 frames × 5 repeats per tuple, paired tick-17 LCD GRAM
captures, and identical PFX parameters apart from workload/blend:

| Tuple | Blend | Baseline p95 ms | Specialized p95 ms | Speedup | Frame/GRAM | Heap |
| --- | --- | ---: | ---: | ---: | :---: | :---: |
| 1×1 | average-sum | 40.772 | 35.272 | 13.49% | exact | pass |
| 1×1 | product | 38.504 | 36.249 | 5.86% | exact | pass |
| 1×1 | absolute-difference | 40.123 | 33.988 | 15.29% | exact | pass |
| 1×1 | sign-gated | 38.504 | 33.976 | 11.76% | exact | pass |
| 4×2 | product | 109.755 | 99.756 | 9.11% | exact | pass |
| 8×4 | product | 312.223 | 290.601 | 6.92% | exact | pass |

Candidate and restored-baseline 20×120-frame product cohorts both met the
24 fps p95 budget 20/20 times. Candidate p95 was 36.248–36.249 ms; baseline
was 38.503–38.505 ms. The exact baseline O3 image is back on the CYD, and its
1×1 product scene was left running. The guarded flash logs identify mission
MAC `b8:bb:11:82:b2:24`; COM16 and COM27 were not accessed.

Complete raw UART/snapshot evidence, build artifacts, exact source archive,
assembly listings, and the reproducible strict comparator are under
`evidence/retro-pfx-special-blend-001/`. See its `README.md`, `build-manifest.json`,
`TARGET-ASSEMBLY-REVIEW-001.md`, and `physical-ab-001/README.md`. Recommendation:
carry the specialization as an opt-in O3 PFX kernel for integration review;
retain the reference kernel for O2 until O2 receives its own physical timing
comparison. At peak 8×4 work the optimized image remains compute-bound at about
3.44 completed frames per second, so this is a useful efficiency win, not a
claim that maximum-detail PFX meets interactive frame rates.
