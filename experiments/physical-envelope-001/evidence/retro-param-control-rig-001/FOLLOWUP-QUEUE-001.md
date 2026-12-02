# PFX physical campaign continuation queue 001

This is the live execution queue for the COM28 mission CYD. It is independent
of the HQ scene campaign and does not flash firmware. All sweeps verify the
classic ESP32 identity, profile, clocks, and exact packaged O3 image MD5 before
sending `STOP` or changing parameters. COM16 and COM27 remain untouched.

## Completed in this continuation

- **1×1 transport repeats:** stream16/PIPE1 reference 38.505 ms p95; direct16
  38.712 ms (+0.207 ms); stream8 38.558 ms (+0.053 ms); legacy4/PIPE0
  51.212 ms (+12.707 ms). Five 120-frame repeats each; hashes match.
- **8×2 blends:** four blend modes, five 120-frame repeats each, and four
  native LCD GRAM readbacks. Product and sign-gated both measure 190.994 ms;
  absolute difference 219.372 ms; average-sum 227.108 ms.
- **Scale and hue at 2×2:** five scale values and six palette rotations, five
  120-frame repeats and one native readback per value. Each setting changes
  the deterministic image hash while p95 remains 69.135–69.136 ms.
- **Repeated soaks:** 1×1 and 2×1 each had a 120-second live preview,
  20 × 120-frame repeats, and before/after GRAM readbacks. All 40 runs pass
  their 24/18 fps limits, heaps stay intact, and start/end hashes match.
- **Capture tooling:** `retro_param_sweep.py --snapshot-before` preserves a
  separately named native GRAM readback before preview/benchmark; combine it
  with `--snapshot` for a before/after pair. The firmware image is unchanged.

Evidence and raw UART data are in `PHYSICAL-QUALIFICATION-001.md`,
`PHYSICAL-QUALIFICATION-002-PIPELINE-AND-BLENDS.md`, and cohort directories
039–046. Run `python experiments/physical-envelope-001/tools/retro_param_report.py`
from the repository root to regenerate aggregate reports and CSVs.

## Next experiment: animation control cost

Sweep `speed=0,2,4,6,8` at 4×2 with fixed phase, hue, scale, blend and detail.
Use three to five 120-frame repeats per value and one GRAM snapshot per value.
This checks whether phase advancement itself adds measurable work and exposes
the visual difference between stopped, slow and fastest parameter motion.

```powershell
$fw = 'experiments/physical-envelope-001/evidence/retro-param-control-rig-001/firmware-o3.bin'
$out = 'experiments/physical-envelope-001/evidence/retro-param-control-rig-001'
python experiments/physical-envelope-001/tools/retro_param_sweep.py `
  --firmware $fw --profile O3 --output "$out/physical-qualification-047-speed-l4d2" `
  --target-fps 18 --set phase=0 --sweep speed=0:8:2 --set hue=128 `
  --set scale_q8=512 --set layers=4 --set blend=1 --set detail=2 `
  --frames 120 --repetitions 5 --transfer stream --rows 16 --pipe 1 `
  --snapshot --preview-seconds 2 --leave-live
```

Then exercise phase wrap and phase offsets at 2×2 using the irregular-safe
inclusive sweep `phase=0:65535:21845`; capture one GRAM image per state. Compare
image hashes and the product blend's rotational symmetries without changing
the verified CPU or SPI clocks.

## Follow-up if time permits

1. Repeat a medium tuple after a long idle window to detect thermal, heap, or
   serial-session drift. Use before/after snapshots and at least 20 repeats.
2. Compare hue/scale modulation at 8×2 to confirm the low-load flat-cost result
   under compute saturation.
3. Run a 1×1 four-blend comparison with native readbacks to quantify the
   operators at the best-performing control setting.
4. Continue exploring workload settings that can approach 26 fps; do not claim
   the generic PFX renderer meets that target until the measured p95 is at most
   38.461 ms. Any quality reduction remains an explicitly separate option.

## Current binding and safe operating limits

- COM28 is the CH340 mission port. Its last verified application identity and
  exact O3 image/source match were recorded in every new cohort receipt.
- The historically verified mission MAC is `b8:bb:11:82:b2:24`. The last
  reconnect preflight read the running app's exact image/source identity and
  status without reset, flash, or MAC probe.
- Leave COM16 and COM27 unopened. Do not open any other port as a fallback.
- The board remains at 240 MHz CPU and 40 MHz SPI. Do not change either clock
  for this campaign.
- Current qualified idle tuple after the medium soak:
  `phase=0,speed=8,hue=128,scale_q8=512,layers=2,blend=1,detail=1`.
- Stop a cohort on unexpected model/profile/image provenance, any reset,
  malformed serial record, heap-integrity failure, or serial port loss. Do not
  flash, erase, change fuses, or alter hardware clocks as part of these runs.
