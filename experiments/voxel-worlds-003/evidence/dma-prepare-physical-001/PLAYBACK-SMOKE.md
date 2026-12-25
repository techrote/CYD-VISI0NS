# Normal-playback transition and liveness smoke

`playback_smoke.py` supplements the fixed-step timing matrix with normal capped
playback. It has no upload, reset, benchmark, capture or hash command. Root alone
may run it, after the ABBA capture has ended and relinquished COM28.

The nine cases cover Lantern, Amber and interleaved Breakwater at presets
0/1/2 with gallery palettes, alternating window/stream. Preparation is on, cap
30, HUD/damage off, native 320×240, 16-row strips, raster/update workers on,
parameters (.5,.5) and automatic horizon. Each case receives approximately two
seconds with no transmitted command, then a status query must show advancing
simulation steps. The final configuration is interleaved Breakwater preset 0,
Tidal palette, stream, preparation on and cap 30; two final status queries must
show advancement before the port closes.

```powershell
$dmaRig = "experiments/voxel-worlds-003/evidence/dma-prepare-physical-001"
$dmaPackage = "$dmaRig/installed-image-001/ota-app-only"
$dmaInstall = "$dmaRig/install-candidate-001/receipt.json"
python "$dmaRig/playback_smoke.py" plan --package $dmaPackage --install-receipt $dmaInstall
# Root only; ABBA must be terminal and no other process may own COM28:
python "$dmaRig/playback_smoke.py" run --package $dmaPackage --install-receipt $dmaInstall --output "$dmaRig/playback-smoke-NEW"
```

`plan` opens no port. `run` creates a fresh output directory, uses the existing
strict package/image hash and retained-install/self-test gates, then the legacy
Link with DTR/RTS false before opening fixed COM28. Every command response must
contain exactly four correlated status records; full source/tree, mission MAC,
hardware, normal selected/running VALID slot, readiness, failure, preparation
mode and effective configuration are verified before continuing. Unsolicited
or partial UART data, missing/mismatched response, new telemetry drops or
regressing lifetime counters fail immediately. No restoration command follows
an uncertain response. A fresh identity/status check is needed before recovery.

Receipts are serialized to a unique file in the same directory, flushed and
closed, then published with `os.replace`. Only host file I/O is retried, at
most three attempts for recognized sharing/busy/invalid-argument errors with
50/100 ms delays. A UART command is never retried. A permanent publish failure
keeps the previous complete receipt and may leave a `.pending` snapshot for
diagnosis; it stops the run and closes serial. Failure to publish the final
failure receipt does not mask the original exception. Preserve failed runs and
use a fresh output directory for retry.

`results.json` retains every command and returned bundle, per-case before/after
snapshots, software step deltas, lifetime counter deltas, heap/largest-block
and stack observations, final configuration and tool/raw UART hashes. Exact
UART bytes remain in `uart.jsonl`. Positive heap/loop-stack observations are
required; an enabled worker may initially report zero before its first job,
but its post-dwell observation must be positive. Minimum sampled values are
not continuous minima. Simulation/input drops are retained even when nonzero;
new telemetry loss rejects the run. No new assumption is made that cap 30 is
achieved.

This test observes **software transition and simulation liveness**. It does
not measure displayed frames, FPS, LCD GRAM, optical cadence, tearing, motion
appeal, contact latency or endurance. Normal playback may perform multiple
simulation steps per present, so step advancement is not a frame count.

Offline validation uses the closed package/install/preflight artifacts and a
fake Link only. All temporary fake outputs are removed. Tests cover the plan,
identity/mode/readiness/metric rejection, response correlation, stalled or
externally changed playback, a successful final configuration and stopping
without restoration after a synthetic timeout. Run:

```powershell
python "$dmaRig/test_playback_smoke.py"
python "$dmaRig/playback_smoke.py" --help
```

See `playback-tool-validation-004.log` for eight passing offline test groups,
including transient-open/replace recovery, permanent failure preserving the
old receipt and stopping further UART commands. The earlier receipts remain:
003 covered the six original test groups before atomic publishing. Receipt
001 retains a failed fake-worker fixture; 002 passed before the explicit pair
of final `status` commands and deferred worker-stack check were added. These
offline receipts are not hardware evidence.

## Completed physical smoke

[playback-smoke-002](playback-smoke-002/results.json) passes all nine cases and
final advancement, 2026-12-05 06:13:23–06:14:20 UTC. Final steps are 57→209 on
interleaved Breakwater p0, palette2, stream, prepare1, cap30, HUD off. Observed
free heap/largest block minima are 127,552/86,004 B, loop/worker remaining-stack
high-water values 4,028/3,500 B. Input and telemetry drop deltas are zero.
Dropped simulation steps increase by 336 and clamped time by 2,266,897 µs;
these include command/configuration windows and do not measure displayed
frames. This remains a software liveness result, not a smoothness/FPS pass.

[The failed first smoke](playback-smoke-001/results.json) is preserved. Windows
returned OSError22 while opening the results receipt after a complete `damage 0`
response. No later UART command was sent. Its final status was healthy/VALID;
[a new non-reset status check](post-smoke-failure-preflight-001/results.json)
passed before retry. The host logger now writes a unique temporary receipt and
atomically replaces the prior one, with bounded host-I/O retries and no UART
retry. Permanent host-write failure still stops/closes without more commands.
The actual OS cause was not determined. This event is not a CYD timing failure.
