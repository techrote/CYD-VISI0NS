# Live batch and bounded trace protocol

Experimental candidate only. Commands use the existing bounded ASCII parser
and optional `@REQUEST_ID` prefix. No reset/upload behavior changes.

| Command | Range/default | Effective behavior |
|---|---|---|
| `batch N` | 0/1, default 0 | Sequential updates or exact batched cache projection; applies to normal interaction, fixed benchmarks and traces |
| `benchsteps N` | 1…4, default 1 | Fixed simulation steps before each benchmark presentation; ignored by ordinary interaction and traces |
| `bench COUNT` | Existing 1…128 | 30 warmup presentations, then COUNT timed presentations at the selected fixed step count |
| `trace COUNT` | 1…128 | 30 ordinary warmup presentations, then COUNT ordinary interactive presentations |

Configuration changes, new bench/trace commands, scene changes and OTA entry
remain blocked throughout Warmup/Collect/Dump/Finish. Status/help remain
read-only; `stop` aborts and restores the original pause state. Every externally
received nonempty command while active increments `external_commands` and
invalidates an otherwise command-free measurement. A trace temporarily unpauses
like the legacy benchmark and restores the previous pause state at end/stop.

## Fixed work

`status`, `bench_begin` and `bench_end` contain boolean `batch_updates` and
unsigned `bench_steps`. Begin/end also contain `steps_per_present=N`.
`bench_begin.simulation` retains `one-fixed-step-per-present` when N=1, and is
`fixed-steps-per-present` when N>1. Each warmup/timed presentation executes N
sequential `App::step()` calls with batching off or one `stepBatch(N)` with it
on. Every sample uses the existing `steps=N` field. End adds `app_step_end`;
with 96 samples it must be `126*N`. No other legacy sample/end keys are removed.

## Ordinary interactive trace

Record types are `trace_begin`, the existing `sample`, and `trace_end`.
Begin/end `simulation` is `interactive-accumulator`. Both carry the selected
`batch_updates` and `bench_steps`; the latter is reported but not used for
trace stepping. There is no fixed `steps_per_present` field. Samples contain
the actual 0…4 supplied steps from the unchanged accumulator/cap/clamp/drop
path. Cap returns do not count as warmup or measured presentations.

Trace start resets the current scene/preset/seed while preserving parameters,
palette, model, horizon, HUD, display/worker/prepare settings and cap. Begin
contains `app_step_begin=0`, `accumulator_us_begin=0`, `dropped_steps_begin`
and `clamped_simulation_us_begin`. Drop/clamp counters are lifetime values;
they are not cleared by trace start.

End contains `app_step_collect_begin`, `app_step_end`, and each of
`dropped_steps`, `clamped_simulation_us`, `accumulator_us` with suffixes
`_collect_begin` and `_end`. Therefore:

```text
sum(samples.steps) = app_step_end - app_step_collect_begin
0 <= app_step_collect_begin <= 30*4
0 <= app_step_end <= (30+COUNT)*4
0 <= accumulator_us_collect_begin, accumulator_us_end < 16667
```

The final App frame selects the dynamic native oracle; `126*N` is not valid
for traces. Parameters/seed/palette/horizon must match that oracle. End retains
the final software frame/state hashes, their `post-window-software-raster`
scope, telemetry-loss/external-command counters and CPU window snapshots.

## Clock and UART boundary

The trace header is drained before ordinary warmup begins; initial clock/cap
anchors then reset. After the thirtieth warmup presentation, drain the UART
again and start interval/CPU collection at drain completion. Shift the ordinary
previous-loop and cap anchors **only by the UART pause duration**, preserving
the last warmup presentation's update/render duration and accumulator remainder
in the next ordinary elapsed context. Do not replace those anchors with drain
completion; that would remove real work and bias the first sample.

No telemetry service writes occur during trace Collect, including service
callbacks within the display pipeline. Read-only/busy/error responses caused
by external traffic can queue but cannot transmit until collection ends. Such
traffic still invalidates the measurement through `external_commands`/loss
checks. A stop exits collection before its response is serviced.

Samples are buffered in the existing 128-entry array and dumped afterward.
Finish admits end plus trailing status only with more than 3,400 bytes free in
the existing 4,096-byte ring. Idle/pause restoration occurs before queued end
bytes can be transmitted, so legacy clients may issue their next command as
soon as they receive `bench_end`. New capture clients should also consume the
correlated trailing status. No larger format buffer, sample array, ring,
pixel buffer or per-frame allocation is introduced.
