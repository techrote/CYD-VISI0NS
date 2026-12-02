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
039–060. The report generator regenerates aggregate tables and CSVs:

```powershell
python experiments/physical-envelope-001/tools/retro_param_report.py
python -m unittest discover -s experiments/physical-envelope-001/tools -p test_retro_param_sweep.py -v
```

## Next: one-hour medium stability qualification

Extend the qualified 2×1 medium live preview to one hour, then repeat the 20 ×
120-frame benchmark and paired GRAM captures. The second ten-minute cohort
matched the first exactly; this longer interval checks cumulative stability
without changing the tested firmware or clocks.

```powershell
$fw = 'experiments/physical-envelope-001/evidence/retro-param-control-rig-001/firmware-o3.bin'
$out = 'experiments/physical-envelope-001/evidence/retro-param-control-rig-001'
python experiments/physical-envelope-001/tools/retro_param_sweep.py `
  --firmware $fw --profile O3 --output "$out/physical-qualification-061-medium-1h-soak" `
  --target-fps 18 --set phase=0 --set speed=8 --set hue=128 --set scale_q8=512 `
  --set layers=2 --set blend=1 --set detail=1 --frames 120 --repetitions 20 `
  --preview-seconds 3600 `
  --transfer stream --rows 16 --pipe 1 --snapshot-before --snapshot --leave-live
```

After the hour soak, continue alternating parameter modulation, low-work
recovery, and maximum-compute stability cohorts. Continue the search for a
quality-preserving 26 fps tuple only when firmware changes are practical. Do not
claim that target until p95 is at most 38.461 ms. Any quality reduction remains
explicitly separate.

### Prepared next: fast live-control modulation under peak compute

Once cohort 061 closes COM28, start from its qualified live medium tuple and use
the no-STOP update mode to move to 8×4, sweep all seven controls through their
representative limits while PFX stays active, then restore medium and capture
the final native GRAM frame. Each update gets a 250 ms settle; every set is
acknowledged and followed by active-status and tick checks. This measures live
control throughput across the compute extremes without treating it as a frame
rate benchmark.

```powershell
$fw = 'experiments/physical-envelope-001/evidence/retro-param-control-rig-001/firmware-o3.bin'
$out = 'experiments/physical-envelope-001/evidence/retro-param-control-rig-001'
python experiments/physical-envelope-001/tools/retro_param_sweep.py `
  --firmware $fw --profile O3 --output "$out/physical-qualification-062-rapid-live-control" `
  --live-updates --preview-seconds 0.25 --snapshot-final --leave-live `
  --set layers=8 --set detail=4 `
  --set phase=0 --set phase=16384 --set phase=32768 --set phase=49152 --set phase=65535 --set phase=0 `
  --set speed=0 --set speed=8 --set speed=1 --set speed=7 --set speed=4 `
  --set hue=0 --set hue=51 --set hue=102 --set hue=153 --set hue=204 --set hue=255 --set hue=128 `
  --set scale_q8=64 --set scale_q8=256 --set scale_q8=512 --set scale_q8=768 --set scale_q8=1024 --set scale_q8=512 `
  --set blend=0 --set blend=1 --set blend=2 --set blend=3 --set blend=1 `
  --set layers=1 --set layers=4 --set layers=8 --set layers=8 `
  --set detail=1 --set detail=2 --set detail=4 --set detail=4 `
  --set phase=0 --set speed=8 --set hue=128 --set scale_q8=512 --set layers=2 --set blend=1 --set detail=1
```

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
