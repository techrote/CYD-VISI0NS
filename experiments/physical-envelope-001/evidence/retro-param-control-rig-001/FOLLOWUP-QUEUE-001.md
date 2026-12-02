# PFX physical campaign continuation queue 001

This is the live execution queue for the COM28 mission CYD. It is independent
of the HQ scene campaign and does not flash firmware. All sweeps verify the
classic ESP32 identity, profile, clocks, and exact packaged O3 image MD5 before
sending `STOP` or changing parameters. COM16 and COM27 remain untouched.

## Completed in this continuation

- **1×1 transport repeats:** stream16/PIPE1 reference 38.505 ms p95; direct16
  38.712 ms (+0.207 ms); stream8 38.558 ms (+0.053 ms); legacy4/PIPE0
  51.212 ms (+12.707 ms). Five 120-frame repeats each; hashes match.
- **1×1 and layered blends:** four blend modes at 1×1, 2×2, 4×2, 8×2 and
  8×4. Product and sign-gated are fastest at every measured point. 1×1
  average-sum and absolute difference still meet 24 fps, but leave less frame
  budget than product or sign-gated.
- **Scale, hue, speed and phase:** all four controls change the output hash
  without measurable timing changes. Speed 0–8 at 4×2 stays at 109.755 ms;
  phase offsets at 2×2 stay at 69.136 ms; hue and scale at compute-heavy 8×2
  both stay at 190.994 ms. Repeated hashes and heap measurements are stable.
- **Repeated soaks:** 1×1 and 2×1 each had a 120-second live preview,
  20 × 120-frame repeats, and before/after GRAM readbacks. All 40 runs pass
  their 24/18 fps limits, heaps stay intact, and start/end hashes match.
- **Ten-minute stability:** the 2×1 medium tuple had a 600-second live preview
  and 20 × 120-frame repeats. All 20 pass 18 fps at 49.147 ms p95, with intact
  heap, no reset/error and matching pre/post GRAM hash `f860b1b5`.
- **Repeated ten-minute stability:** an independent second 600-second 2×1
  preview and 20 × 120-frame repeats again produced 49.147 ms p95, intact heap,
  and matching pre/post GRAM hash `f860b1b5`.
- **One-hour medium stability:** a 3,600-second live preview followed by another
  20 × 120-frame cohort reproduced 49.147 ms p95 in every block. Heap integrity
  passed, there were no reset or serial-error records, and paired LCD GRAM
  hashes again matched `f860b1b5`.
- **Rapid live controls:** 46 ordered parameter changes across all seven
  controls remained active and advanced 1–6 frame ticks during each settle.
  Thirty-eight updates occurred at 8×4; median `PFX SET` round trip was
  314.987 ms there (maximum 387.026 ms). The final medium tuple reproduced
  `f860b1b5` and PFX remained live.
- **Repeated ten-minute maximum-compute stability:** 8×4 remained live for
  600 seconds, then completed five 120-frame repeats at 312.222–312.223 ms p95.
  Heap integrity passed, there were no reset/error records, and paired GRAM
  reads matched `9bdf1c5f`. The 16 fps miss is expected for this ~3.2 fps case.
- **Second post-maximum recovery:** after that 10-minute stress, 1×1 passed all
  20 × 120-frame repeats at 24 fps, 38.503–38.505 ms p95, with intact heap and
  matching `039d08e5` before/after GRAM hashes.
- **Twenty-minute maximum-compute endurance:** 8×4 remained live for 1,200
  seconds; five 120-frame repeats stayed at 312.222–312.223 ms p95. Heap checks
  passed, no reset or serial errors were present, and both GRAM captures matched
  `9bdf1c5f`.
- **Post-20-minute recovery:** 1×1 again passed all 20 repeats at 24 fps with
  38.503–38.505 ms p95, intact heap, and paired `039d08e5` hashes.
- **One-hour maximum-compute endurance:** 8×4 remained live for 3,600 seconds;
  five repeats stayed at 312.222–312.223 ms p95. Heap checks passed with no
  reset/error records, and the GRAM pair matched `9bdf1c5f`.
- **Post-one-hour recovery:** 1×1 passed all 20 repeats at 24 fps with
  38.503–38.504 ms p95, intact heap, and matching `039d08e5` captures.
- **Ten-minute 4×2 stability:** the intermediate 4×2 tuple remained live for
  600 seconds. Five repeats measured 109.753–109.755 ms p95 (~9.11 fps), with
  identical `7a1d4852` frame hashes, intact heap, and matching `e24d065d` GRAM.
  This is a stability characterization and expected 16 fps miss.
- **4×2 recovery:** after the intermediate soak, 1×1 passed 20/20 at 24 fps;
  p95 was 38.503–38.505 ms and GRAM returned to `039d08e5`.
- **4×2 blend-mode comparison:** with four layers and detail 2, product and
  sign-gated each measured 109.755 ms p95; absolute difference measured
  123.937 ms; average-sum 127.808 ms. Five repeats per mode, heap floor
  160,776 B, deterministic hashes, and matching before/after GRAM captures.
- **Four-layer detail sweep:** detail 1–4 measured 69.776–69.777,
  109.755, 139.415, and 170.365 ms p95. Each point had five consistent
  repeats, intact heap and a paired LCD capture.
- **Layer-count sweep at detail 1:** layers 1–8 measured 38.503–38.504,
  49.147, 59.473, 69.776–69.777, 80.097, 90.409–90.410, 100.730–100.731,
  and 111.041–111.042 ms p95. Three layers pass the 16 fps floor at 16.81 fps;
  four layers and above miss it. All 40 repeats were stable with intact heap.
- **Post-layer-sweep recovery:** 1×1 passed 20/20 at 24 fps with p95
  38.503–38.505 ms, stable frame hash `91c5c6d9`, and matching `039d08e5` GRAM.
- **One-hour 3×1 detail-1 qualification:** three layers, detail 1 and product
  blend stayed live for 3,600 seconds. All five repeats measured 59.473 ms p95
  (16.81 fps), with intact heap, stable `bf7fde51` frame hash and matching
  `5812dbe1` GRAM captures. No reset or serial errors occurred.
- **Post-one-hour 3×1 recovery:** 1×1 passed 20/20 at 24 fps; p95 was
  38.503–38.505 ms, frame hash `91c5c6d9`, and paired GRAM `039d08e5` matched.
- **3×1 blend comparison:** product and sign-gated each measured 59.473 ms
  p95 (16.81 fps) and passed the 16 fps floor. Absolute difference measured
  64.291 ms (15.55 fps), and average-sum 66.233–66.234 ms (15.10 fps); both
  missed. All four modes were repeat-stable and each before/after GRAM pair
  matched its own fixed-tick hash.
- **Post-blend recovery:** 1×1 passed 20/20 at 24 fps, 38.503–38.504 ms p95,
  with stable `91c5c6d9` frame output and matching `039d08e5` GRAM.
- **Active external controls:** 18 ordered `PFX SET` operations across all
  seven parameters stayed active throughout; every 0.5-second settle advanced
  the frame tick. The final tuple returned exactly to baseline and its tick-17
  GRAM hash again matched `f860b1b5`. The control tool left PFX running.
- **Post-medium recovery:** after the 10-minute medium workload, 20 × 120-frame
  1×1 runs passed 24 fps at 38.503–38.505 ms p95. Heaps stayed intact, paired
  GRAM reads matched `039d08e5`, and the live PFX renderer was restored.
- **Live workload transitions:** the active renderer moved 1×1 → 8×1 → 8×4 →
  8×1 → 1×1 without reset or becoming inactive. Under 8×4, a `PFX SET` round
  trip took 315 ms and the next one-second settle advanced four frames. The
  final fixed-tick frame returned to the same `039d08e5` low-work image.
- **Maximum-compute stability:** 8×4 ran live for 300 seconds, then completed
  five 120-frame repeats. p95 stayed 312.222–312.223 ms, heap checks passed,
  the paired GRAM reads matched `9bdf1c5f`, and no reset or serial error occurred.
  The 16 fps target miss is expected for this 3.2 fps stress tuple.
- **Repeated live transitions:** five cycles of 1×1→1×4→8×1→8×4 stayed active
  through all 20 changes. One-second ticks advanced 4–27 frames; `PFX SET` RTT
  medians ranged from 41.426 ms at 1×1 to 315.037 ms after 8×4. Returning to
  the max tuple reproduced `9bdf1c5f`.
- **Return to medium live:** 8×4→2×4→2×1 remained active after each of the three
  ordered updates; the tick advanced 6–11 frames over the settles. The final
  2×1 medium frame reproduced `f860b1b5`, and PFX was left running.
- **Post-maximum recovery:** after the five-minute 8×4 soak and repeated live
  transitions, 1×1 again passed all 20 × 120-frame repeats at 24 fps. p95 was
  38.503–38.505 ms, heap checks remained intact, and paired LCD GRAM reads
  matched `039d08e5`.
- **Capture tooling:** `retro_param_sweep.py --snapshot-before` preserves a
  separately named native GRAM readback before preview/benchmark; combine it
  with `--snapshot` for a before/after pair. The firmware image is unchanged.
- **Live-update host mode:** `retro_param_sweep.py --live-updates` verifies
  identity and image provenance without sending STOP, requires an active PFX
  renderer, then applies controls in order and validates status and tick
  progression. `--snapshot-final` captures one final GRAM frame and verifies
  the renderer running again.

Evidence and raw UART data are in `PHYSICAL-QUALIFICATION-001.md`,
`PHYSICAL-QUALIFICATION-002-PIPELINE-AND-BLENDS.md`, and cohort directories
039–078. The report generator regenerates aggregate tables and CSVs:

```powershell
python experiments/physical-envelope-001/tools/retro_param_report.py
python -m unittest discover -s experiments/physical-envelope-001/tools -p test_retro_param_sweep.py -v
```

## Next: ten-minute 3×1 sign-gated endurance

Both product and sign-gated blending pass the 16 fps floor at 3×1 detail 1 with
identical p95. The four-mode sweep showed distinct native images, so qualify
sign-gated for a ten-minute live interval plus repeated blocks before comparing
its visual structure with product again. Detail 1 remains an explicit quality
setting; retain full-detail modes separately.

```powershell
$fw = 'experiments/physical-envelope-001/evidence/retro-param-control-rig-001/firmware-o3.bin'
$out = 'experiments/physical-envelope-001/evidence/retro-param-control-rig-001'
python experiments/physical-envelope-001/tools/retro_param_sweep.py `
  --firmware $fw --profile O3 --output "$out/physical-qualification-079-l3d1-signgated-10min" `
  --target-fps 16 --set phase=0 --set speed=4 --set hue=128 --set scale_q8=512 `
  --set layers=3 --set blend=3 --set detail=1 --frames 120 --repetitions 5 `
  --preview-seconds 600 `
  --transfer stream --rows 16 --pipe 1 --snapshot-before --snapshot --leave-live
```

Then run 1×1 recovery in `physical-qualification-080-l3d1-signgated-recovery`:
24 fps, 20 × 120-frame repeats, with before/after GRAM captures. Keep the
measured 24/18/16 fps limits separate: the present 3×1 point is qualified at
16 fps only. Continue looking for quality-preserving speedups separately and
do not claim 26 fps until p95 is at most 38.461 ms.

## Current binding and safe operating limits

- COM28 is the CH340 mission port. Every new cohort records the full runtime
  identity and confirms the exact O3 image/source digest before state changes.
- The historically verified mission MAC is `b8:bb:11:82:b2:24`. The last
  reconnect preflight read the running app's exact image/source identity and
  status without reset, flash, or MAC probe.
- Leave COM16 and COM27 unopened. Do not open any other port as a fallback.
- The board remains at 240 MHz CPU and 40 MHz SPI. Do not change either clock
  for this campaign.
- Qualified medium idle tuple:
  `phase=0,speed=8,hue=128,scale_q8=512,layers=2,blend=1,detail=1`.
- Stop a cohort on unexpected model/profile/image provenance, any reset,
  malformed serial record, heap-integrity failure, or serial port loss. Do not
  flash, erase, change fuses, or alter hardware clocks as part of these runs.
