# PFX physical campaign continuation queue 001

This is a maintained execution queue extending the baseline, parameter, soak,
pipeline and blend campaigns. The sweep tool opens COM28 only, verifies the
classic ESP32 identity and exact O3 image digest before changing device state,
and never flashes firmware. Do not substitute COM16 or COM27.

All commands below run from the repository root in PowerShell. They preserve
native 320×240 rendering and write results into fresh cohort directories.

```powershell
$fw = 'experiments/physical-envelope-001/evidence/retro-param-control-rig-001/firmware-o3.bin'
$out = 'experiments/physical-envelope-001/evidence/retro-param-control-rig-001'
```

## 1. Complete transport crossover at three compute loads

The completed paired `stream/16/PIPE0` and `stream/16/PIPE1` cohorts at 1×1,
4×2 and 8×4 all show a stable ~2.06 ms p95 gain for PIPE1 with identical frame
hashes within each pair. At 4×2 and 8×4, direct16/PIPE1 is ~0.21 ms behind the
stream16/PIPE1 reference, stream8/PIPE1 is ~0.054 ms behind, and legacy4/PIPE0
is 13.25–13.96 ms slower. The 4×2/8×4 comparisons have five repeats each. See
[`PHYSICAL-QUALIFICATION-002-PIPELINE-AND-BLENDS.md`](PHYSICAL-QUALIFICATION-002-PIPELINE-AND-BLENDS.md).

All five transports are now compared at 4×2 and 8×4. At 1×1, stream16/PIPE0
and stream16/PIPE1 have five fresh repeats; direct16, stream8 and legacy retain
their earlier three-repeat results. Repeat those three 1×1 variants at five
repeats if session time permits. Keep phase 0, speed 4, hue 128, scale Q8 512
and blend 1 fixed. Preserve raw serial data.

Example for the light tuple and first transport:

```powershell
python experiments/physical-envelope-001/tools/retro_param_sweep.py `
  --firmware $fw --profile O3 --output "$out/followup-001-pipeline-l1d1-stream16-p0" `
  --target-fps 24 --set phase=0 --set speed=4 --set hue=128 --set scale_q8=512 `
  --set layers=1 --set blend=1 --set detail=1 --frames 120 --repetitions 5 `
  --transfer stream --rows 16 --pipe 0 --preview-seconds 2 --leave-live
```

Run the same command with transport flags and output suffixes listed above, then
repeat for `layers=4,detail=2` and `layers=8,detail=4`. Compare render time with
completed-frame interval: this separates compute from the transfer/yield path.

## 2. Extend blend costs under layered work

All four blend modes are measured at 2×2 and 4×2 with stream/16/PIPE1, five
120-frame repeats, and a native GRAM snapshot for every mode. The 8×4 maximum
blend sweep is complete at three repeats with no LCD readback: average-sum is
384.439 ms, absolute difference is 371.541 ms, and product/sign-gated are both
312.222 ms p95. Product and sign-gated tie fastest across all three tested
loads; average-sum becomes 72.217 ms slower than product at 8×4.

Next, test the blend ranking at 8×2. Keep stream/16/PIPE1 and use at least
3 × 120-frame repeats per blend. Native snapshots are optional at this load.

```powershell
python experiments/physical-envelope-001/tools/retro_param_sweep.py `
  --firmware $fw --profile O3 --output "$out/followup-001-blend-l2d2" `
  --target-fps 18 --set phase=16384 --set speed=4 --set hue=160 --set scale_q8=512 `
  --set layers=2 --set detail=2 --sweep blend=0:3:1 --frames 120 --repetitions 5 `
  --transfer stream --rows 16 --pipe 1 --preview-seconds 3 --snapshot --leave-live
```

Repeat with `layers=4` and a distinct output directory.

## 3. Check scale and hue at richer layer counts

At 2×2, sweep `scale_q8=64:1024:240` (the inclusive range yields 64, 304, 544,
784 and 1024) with hue fixed at 128, then sweep hue `0:255:51` with scale fixed
at 512. Capture a native GRAM snapshot per tuple. This extends the existing
visual sweep, which tested scale and hue at 1×1, to a richer field without
mixing several changed controls in a single comparison.

## 4. Repeat time-spaced control/endurance checks

After the matrix, run the qualified 1×1 and 2×1 settings again with a 120-second
live preview and 20 × 120-frame repeats. Capture one native LCD readback at the
start and end, compare RGB565 hashes, and check heap integrity and identity.
Leave the 2×1 setting live at the end so the board remains in a visually rich,
qualified idle state.

## Current board binding and stop conditions

COM28 is present as a CH340 and the no-reset read-only preflight in
`preflight-com28-20261202-01/receipt.json` verified the running PFX O3 image,
source digest, classic ESP32 identity and current PFX tuple. The MAC was not
probed on this reconnection; its earlier verified value remains
`b8:bb:11:82:b2:24`. COM16 and COM27 have not been opened. The sweep now sends
read-only `ID` and checks model/clock/flash/profile plus the exact packaged
firmware MD5 before sending `STOP`.

The last cohort left the O3 PFX renderer active at
`phase=0,speed=4,hue=160,scale_q8=512,layers=8,blend=3,detail=4`. After the
remaining comparisons, return it to the qualified medium live setting
`phase=0,speed=8,hue=128,scale_q8=512,layers=2,blend=1,detail=1` and preserve
the final `PFX STATUS`.

Stop a cohort on any unexpected model, firmware MD5 mismatch, serial reset,
heap-integrity failure or malformed benchmark record. Do not change clocks or
flash as part of this queue.
