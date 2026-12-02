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
- **Capture tooling:** `retro_param_sweep.py --snapshot-before` preserves a
  separately named native GRAM readback before preview/benchmark; combine it
  with `--snapshot` for a before/after pair. The firmware image is unchanged.

Evidence and raw UART data are in `PHYSICAL-QUALIFICATION-001.md`,
`PHYSICAL-QUALIFICATION-002-PIPELINE-AND-BLENDS.md`, and cohort directories
039–051. The report generator regenerates aggregate tables and CSVs:

```powershell
python experiments/physical-envelope-001/tools/retro_param_report.py
python -m unittest discover -s experiments/physical-envelope-001/tools -p test_retro_param_sweep.py -v
```

## Next: time-separated stability qualification

After a long continuously animated interval, repeat the medium tuple with a
10-minute preview, 20 × 120-frame repeats and matching pre/post native LCD
readbacks. This extends the existing 120-second soak and checks for longer-run
heap, timing, and session drift without changing the image or clock.

```powershell
$fw = 'experiments/physical-envelope-001/evidence/retro-param-control-rig-001/firmware-o3.bin'
$out = 'experiments/physical-envelope-001/evidence/retro-param-control-rig-001'
python experiments/physical-envelope-001/tools/retro_param_sweep.py `
  --firmware $fw --profile O3 --output "$out/physical-qualification-052-medium-10min-soak" `
  --target-fps 18 --set phase=0 --set speed=8 --set hue=128 --set scale_q8=512 `
  --set layers=2 --set blend=1 --set detail=1 --frames 120 --repetitions 20 `
  --transfer stream --rows 16 --pipe 1 --snapshot-before --snapshot `
  --preview-seconds 600 --leave-live
```

## Follow-up after the long soak

1. Exercise `PFX SET` while the effect is already active, changing one live
   parameter at a time and capturing status/GRAM state without restarting the
   renderer. Preserve exact before/after tuples and serial evidence.
2. Recheck a low-work 1×1 frame after the medium workload returns to idle; this
   detects any transient heap or timing drift from higher compute loads.
3. Continue searching for a quality-preserving 26 fps tuple. Do not claim that
   target until p95 is at most 38.461 ms. Any quality reduction remains an
   explicitly separate option.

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
