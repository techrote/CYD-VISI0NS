# PFX physical campaign continuation queue 001

This queue extends the completed baseline, transport, parameter and 20-run soak
campaign. It requires the mission CYD to enumerate as **COM28**. The sweep tool
opens COM28 only, verifies the classic ESP32 identity and O3 image digest before
benchmarking, and never flashes firmware. Do not substitute COM16 or COM27.

All commands below run from the repository root in PowerShell. They preserve
native 320×240 rendering and write results into fresh cohort directories.

```powershell
$fw = 'experiments/physical-envelope-001/evidence/retro-param-control-rig-001/firmware-o3.bin'
$out = 'experiments/physical-envelope-001/evidence/retro-param-control-rig-001'
```

## 1. Repeat transport crossover at three compute loads

The existing transport comparison used 1 layer × 1 harmonic. Repeat it at
1×1, 4×2 and 8×4 to find whether PIPE1's benefit changes as compute time grows.
Keep phase 0, speed 4, hue 128, scale Q8 512 and blend 1 fixed. For each tuple,
compare `stream/16/PIPE0`, `stream/16/PIPE1`, `direct/16/PIPE1`,
`stream/8/PIPE1`, and `legacy/4/PIPE0`, with 5 × 120-frame repeats. Give each
transport its own output directory and preserve the captured raw serial stream.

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

## 2. Check blend costs under layered work

Sweep all four blend modes at both 2×2 and 4×2. Use stream/16/PIPE1, five
120-frame repeats, and snapshot each mode. This checks whether the minimum-load
blend ranking survives when the blend operator is applied over more planes.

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

## Port recovery and stop conditions

At the start of a resumed session, enumerate Windows ports and confirm the
mission board is COM28. The current captured port list contains COM16 and COM27
only; neither was opened. Resume only when COM28 returns. The sweep's identity
and packaged firmware-MD5 guards must pass before any run. Stop a cohort on any
unexpected model, firmware MD5 mismatch, serial reset, heap-integrity failure
or malformed benchmark record. Do not change clocks or flash as part of this
queue.
