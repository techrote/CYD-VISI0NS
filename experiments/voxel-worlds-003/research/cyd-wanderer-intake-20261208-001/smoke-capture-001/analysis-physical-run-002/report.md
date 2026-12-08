# WANDERER physical run 002 replay

## Result

The immutable run-002 record closes as **CAPTURED_AND_AUDITED**. It records a
single-owner run on the new COM28 board, MAC **b4:a6:4a:7a:fd:a8**, with the
candidate WANDERER image running from App1 at **0x190000**, image state
**VALID**. The retained install receipt records the first-frame self-test
passing.

The running image is the dirty WANDERER candidate at commit
**8a5cab55e814993361ba0aa3724746eacaa110a4**, tree
**3b75333361c2826498520ef2a18dd76845cc1bfa3039df050f2c4a949ace259e**, app
SHA-256 **b3d1c6150de5d8d716b009e31b24fcef4c80c5b12e6b45f55769395fc16fe4f2**.
Runtime settings were compute and parallel enabled, 16 strip rows, stream
transport, damage disabled, HUD off, frame cap zero and unpaused. DTR and RTS
were both false.

The replay script rechecked the run JSON and raw UART hashes, the candidate
package and install receipt, all 15 prelaunch-frozen host inputs by hash, size
and timestamp, and all received event payloads against their saved bundles.
The 208 raw UART rows contain 204 received JSON events and 38 transmitted
commands. The raw TX sequence exactly matches the saved command plan.

## Scene cadence

Each scene was selected with its listed preset, palette and deterministic seed.
The cadence below is recomputed as firmware-reported interval count divided by
firmware-reported interval sum. Max interval comes from the same
WANDERER software timing counters.

| FX | Scene | Preset / palette | Seed | Count | Interval sum | Mean interval | Mean completion rate | Max interval | Host quiet window |
| ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 55 | voxelworld | 1 / 1 | 1464816204 | 92 | 4,508,662 µs | 49.007 ms | **20.41 Hz** | 49.849 ms | 4.110 s |
| 64 | canopy | 1 / 0 | 1369948382 | 109 | 4,510,779 µs | 41.383 ms | **24.16 Hz** | 42.258 ms | 4.105 s |
| 89 | stormglass-v2b | 2 / 0 | 1397839410 | 98 | 4,512,105 µs | 46.042 ms | **21.72 Hz** | 47.076 ms | 4.115 s |

The measured host quiet window and firmware interval sum are separate quantities:
the counter sums are about 4.51 seconds while each logged host quiet window is
about 4.11 seconds. The reported rates use the firmware counter formula; they
are not host-window frame counts. These are status-bracketed software
completion-cadence aggregates. Status requests and their boundary behavior are
part of the observation. They are not isolated fixed-frame benchmarks, display
scanout measurements, optical FPS or per-frame percentile distributions.

No route transfer was recorded in the three cohorts. No native whole-application
endpoint hash exists for this dirty WANDERER image, so this report makes no
endpoint-equivalence claim.

## Memory reported during the three scenes

| FX / scene | Free heap before → after | Heap minimum | Largest free block | Scene object | App object | Arena | Two strips | Loop / worker stack HWM fields |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 55 voxelworld | 128,084 → 128,084 B | 119,232 B | 86,004 B | 84 B | 596 B | 101,376 B | 10,240 + 10,240 B | 4,076 / 3,436 B |
| 64 canopy | 126,096 → 126,096 B | 119,232 B | 86,004 B | 2,072 B | 596 B | 101,376 B | 10,240 + 10,240 B | 4,076 / 3,436 B |
| 89 stormglass-v2b | 126,900 → 126,900 B | 119,232 B | 86,004 B | 1,268 B | 596 B | 101,376 B | 10,240 + 10,240 B | 4,076 / 3,436 B |

The resource status describes live allocator block sizes and explicitly says
driver and RTOS overhead is additional. Benchmark static storage was 11,264 B
in each cohort; UART driver TX usage was zero in those resource snapshots.
The stack HWM values above are the firmware-reported byte fields. The device
reported zero input drops and zero telemetry drops before and after every
scene window and in final status.

## Serial-injected steering checks

Each turn stimulus used the App input path, was sampled before the firmware's
900 ms auto-release, then checked at the release boundary and again after a
quiet interval.

| Command | Baseline → held heading | Signed held delta | Held snapshot elapsed | Release boundary → later heading | Post-release quiet interval |
| --- | ---: | ---: | ---: | ---: | ---: |
| steer left | 0 → 61028 | −4508 | 885.914 ms | 54756 → 54756 | 409.223 ms |
| steer right | 0 → 4508 | +4508 | 884.696 ms | 10780 → 10780 | 421.467 ms |

The heading delta is interpreted as a signed 16-bit wraparound value. Both
directions moved with the expected sign; the heading stopped changing after
release. The two centered reverse toggles were observed in order as **true**,
then **false**, with heading 0 for both observations.

This is evidence for serial-injected App input only. It does not test physical
touch, contact latency or exclude external physical input. The capture's
operator panel-untouched condition remains an operator attestation.

## Raw audit and replay boundary

The run's saved UART audit reports **38 TX commands**, **zero TX inside 11
no-TX windows**, and no asynchronous route transfers. Independent replay
verified the exact TX command sequence, all 204 received status events and no
TX timestamp inside each of the **7 no-TX intervals whose exact bounds were
persisted** (the three scene windows plus the held-observation and
post-release windows for left and right).

There is a persistence gap in the host record: the remaining two
release-boundary waits and two reverse-toggle waits are counted in the
in-memory 11-window audit, but their exact interval bounds were not serialized
to results.json. The in-run auditor's 11-window pass is preserved as reported;
these four windows cannot be independently timestamp-replayed from the
immutable raw/results pair. This does not change the retained run outcome, but
it narrows the independently reproducible no-TX claim. Future captures should
persist every quiet-window bound before analysis.

## Run 001 remains separate

The original physical-run-001 result remains **FAILED_RAW_UART_AUDIT**. That
first adapter version filtered the generic UART logger using an event field,
while the actual logger writes direction. Its raw capture and original result
were preserved; a separate posthoc audit records the corrected analysis. Do
not merge its measurements into run 002 or restate run 001 as a passing
capture.

## Scope limits

- These rates describe this WANDERER build on this new board and these three
  runtime configurations only. No cross-board or cross-source performance
  gain is claimed.
- Completion cadence is not physical LCD refresh or optical output.
- There is no exact whole-app native endpoint comparison.
- Physical touch and physical-contact latency were not tested.
- The firmware's wander_pose event lacks a request ID; the adapter associates
  it only by its position in each single-owner sequential burst.
- Runtime source/tree, MAC, slot and VALID state are bound to the install
  receipt. The firmware does not expose a runtime app-binary SHA field.

## Reproduction

From the source244 worktree root, run:

    python -B experiments/voxel-worlds-003/research/cyd-wanderer-intake-20261208-001/smoke-capture-001/analysis-physical-run-002/replay_run_002.py

The script is read-only with respect to capture inputs and regenerates
analysis.json in this analysis folder. Run 002's original results.json and
uart.jsonl remain unchanged.

## Pinned inputs

- results.json SHA-256:
  1c474120f000253948334a2f9043e1fbfd457248c1ff0102bda62c7d1f8cf708
- uart.jsonl SHA-256:
  74eb1974373bc1ec4c5461853f74c0ef7243b22ba9a535ec961245359ada5a1b
- capture adapter SHA-256:
  27fdcf064af39ee579b849b31a0cc01fab89785ea1bdf210cdcdb964a3ca3798
- candidate install receipt SHA-256:
  2246eb69278f0a9e63b30fa0e6dd0e64b1305124a52c9fcf0dccc2dfebdecdad
