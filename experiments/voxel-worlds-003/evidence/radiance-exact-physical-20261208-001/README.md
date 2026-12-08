# Radiance exact hotpath: fixed-N1 board capture

This folder keeps a prepared, offline-first comparison for the exact Radiance
baseline and combined kernels on the new CYD board. The capture code never
flashes, resets, selects BOOT, or retries. The first command after opening COM28
is a read-only status query; capture then requires the exact retained install
receipt for the selected profile and a currently running selected `VALID` slot.

## Offline preparation

Run from this directory before either profile is installed:

```powershell
python -B capture.py plan --save offline-plan-003.json
python -B -m unittest -v test_capture.py
```

The plan validates both app-only packages, all nine native Radiance RGB565 and
state endpoints, the compute 0/1 native parity records, and the explicit test
orders. It does not need an install receipt, import pyserial, or open COM28.
Plans include the first one-window Stellar Estuary check per profile, a
three-repeat Stellar check, and the nine-case family/preset matrix. The intended
profile order is baseline, combined, combined, baseline, with the minimal
Stellar check as the first gate for each newly installed profile.

## Owner-run capture

Only the board owner runs this after the matching app-only package has been
installed and the installer has retained a successful receipt. Substitute the
actual retained receipt path and a fresh, unused output directory:

```powershell
python -B capture.py capture --physical --profile baseline --mode stellar-once `
  --install-receipt <baseline-install-receipt.json> --output stellar-baseline-001 `
  --owner-confirmation SOLE_COM28_OWNER_B4A64A7AFDA8_NO_TX_DURING_BENCH
```

Use `--profile combined` with that package's fresh receipt for its first
Stellar check. Continue to `stellar-repeat` and `matrix` only when the owner
chooses to proceed. The CLI refuses a profile-mismatched/stale receipt, does
not invent a receipt during planning, and is pinned to COM28. The capture is
one attempt with DTR/RTS low and no automatic recovery.

## Fixed workload and evidence

Each timed window uses the same 30-frame warmup and 96 measured frames at one
fixed App step per present (N1), ending at App step 126. Runtime settings match
the closed board baseline: native 320x240/window transport, 16-row strips,
compute and parallel rendering enabled, prepare-before-wait and batch updates
enabled, one bench step, cap 0, HUD off, damage off, model default, x/y 0.5,
and automatic horizon. The `bench_begin` schema does not include the status-only
`paused` field; the rig verifies `paused=false` through ordinary status and
sends no `model default` command.

`results.json` stores a global `no_tx_windows` list. Each row records the
request ID, family/preset/repeat, monotonic start and end bounds, elapsed time,
TX-blocked state, event-index bounds, and the event-time bounds reconstructed
from raw UART. The shared timestamp origin is saved with serial settings. A row
is first persisted as planned, updated immediately after the benchmark command
is flushed, and closed only after `bench_end` and its full post-window status
quartet have been received. `uart.jsonl` retains every raw `tx` and `rx` chunk;
the final audit reparses it to verify each bound, command order, four-event
status quartet, exactly 96 indexed samples, and zero host TX in every interval.
Interrupted windows remain visibly incomplete and cannot pass the audit.

The runner freezes hashes and mtimes for the adapter, generic UART Link,
baseline reference capture, frozen source archive/patch/capsule, app package,
retained receipt, candidate source inputs, native executable/commands, and all
oracle files. It compares each `bench_end` frame/state hash with the matching
native endpoint. These are software timing and software-raster checks only;
they do not establish LCD pixels, optical quality, or a target FPS claim.
