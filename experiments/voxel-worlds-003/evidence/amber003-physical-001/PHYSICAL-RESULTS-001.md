# Amber003: completed exact-output physical comparison

**PASS: 48 ABBA cohorts / 4,608 measured presents, all final native software
image/state checks.** Cache plus exact arithmetic improves fixed-work complete medians by
5.37–5.38%; arithmetic plus the joined column worker improves them by
20.14–21.26%. Ordinary cap-0 average cadence is 18.37→19.37→23.08 FPS for
reference/math/worker. Cache-only is a retained negative result.

All 4,608 sampled intervals meet12 FPS; none reaches24 or 28 FPS. These are
firmware presentation intervals and software endpoints, not optical refresh,
LCD GRAM or multi-hour qualification. Different ordinary implementations
perform different actual work and finish at their own native-verified endpoints.

## Exact image and admission

| Item | Evidence |
|---|---|
| Source, clean | `d37ada07f373afb637caaf85b8f28df4fee2aa23` |
| Full firmware tree | `501db7c670e64a313c1cf9c655aed040c8476057d8e8e08def924d14530c6a48` |
| Application SHA-256 | `1abe1bbb7624fb444f15a450f81ab1736612aa851fed24d5bbfb34816bdd735b` |
| BIN / slot / BIN headroom | 803,856 /1,572,864 /769,008 B |
| Linked program flash / static RAM | 803,493 /42,876 B |
| Versus prior batching image | +12,288 B BIN, +12,296 B linked flash, unchanged static RAM |
| Platform | Classic ESP32-D0WD-V3,4 MiB flash, no PSRAM, ILI9341 |
| Board identity | COM28, MAC `b8:bb:11:82:b2:24` |
| Build | `cyd-serial-ota-amber003`; applicationO3, dependenciesO2 |
| Operating settings | CPU 240 MHz, LCD/flash40 MHz, native 320×240, rotation5, rows 16 |
| Installation | Retained first-frame self-test PASS; selected/running `0x190000` VALID |

The [app-only package](installed-image-001/ota-app-only/manifest.json),
[target build](target-build-001.log), [retained installation](install-candidate-001/receipt.json),
[four-record preflight](postinstall-preflight-001/results.json) and
[staged source freeze002](source-freeze-002.json) are separate evidence layers.
The manifest retains its original build-only/HOLD status; this report carries
the later physical outcome. UART has no whole-app SHA query: package/hash and
retained installation bind the binary; live status binds MAC, full source/tree,
normal VALID slot and controls. Only COM28 was opened, with DTR/RTS false.

The [ELF/map archive](debug-symbols-001/receipt.json) preserves the exact
compiler output for future symbol/section study. It is not an upload package.
Source snapshots and [lineage](../../../../src/population/amber003/lineage.json)
are inside the firmware fingerprint inputs. Source/image identity stays D37/501
even when later evidence/documentation commits move the branch HEAD.

## Work held equal

| Implementation | Actual update capability | Change |
|---|---|---|
| `stormglass-v2m` | serial | Preserved qualified M reference |
| `amber003-cache` | serial | Sky row/sun cache and shared column-range refactoring |
| `amber003-math` | serial | Cache plus preclamped shades, hoisted offsets and exact signed recurrence |
| `amber003-worker` | joined columns | Same math with existing synchronous compute executor |

All use preset 0, palette 1, seed0x414d4252, parameters(.5,.5), automatic horizon,
HUD/damage off, batch 1/prepare 1, window 16 and raster/compute requests1. Only the
worker alias actually uses parallel update; configured and post-end resource
records verify that distinction. Native detail, colour, geometry, camera,
arena and every supplied state update are preserved. There is no quotient LUT,
new pixel buffer or per-frame heap allocation in the new kernels.

Each cohort warms 30 presents and measures96. Each candidate gets its own
reference/candidate/candidate/reference group; references are not silently
pooled across different trials. Fixed work supplies N1 or 4 equal contexts and
ends at 126 or 504 App steps. Ordinary cap 0/30 uses the actual accumulator,
four-step cap, clamp/drop path and warmup boundary. The header/dump/hash work
is outside collection. Cap30 is an upper limit, not an achieved rate.

## Fixed supplied work

| Candidate | N1 complete P50 ref→candidate | N4 complete P50 ref→candidate | Reduction N1/N4 |
|---|---:|---:|---:|
| Cache | 54.952→55.003 ms | 54.910→54.993 ms | −0.09% /−0.15% |
| Cache + math | 54.952→52.000 ms | 54.910→51.958 ms | +5.37% /+5.38% |
| Cache + math + worker | 54.953→43.884 ms | 54.910→43.237 ms | +20.14% /+21.26% |

![Fixed complete intervals](fixed-report-001/cadence.png)

The [full fixed report](fixed-report-001/REPORT.md) retains P95/P99/max,
median/average/peak FPS, both repeat directions, every phase and resource row.
Math and worker improve all complete tails in both repeats. Cache-only
regresses P50 and tails in both repeats. Worker average FPS is 22.967/23.005;
its worst sampled interval across N1/N4 is 44.316 ms (22.565 FPS reciprocal).
All 2,304 fixed samples pass 12 FPS; none 24/28. The overall fixed maximum is
56.184 ms in cache-only, retained as valid negative performance evidence.

The fixed profile retains 5,760 measured simulation contexts. All 24 final pairs
match the eight fresh native keys, with compute 0/1 and all-four-alias equality.
No quality-sacrificing approximation is used to obtain the gain.

## Ordinary playback

| Candidate | Cap0 P50 ref→candidate | Cap30 P50 ref→candidate | Cap0 average FPS ref→candidate |
|---|---:|---:|---:|
| Cache | 54.138→54.981 ms | 54.111→54.976 ms | 18.371→18.217 |
| Cache + math | 54.138→51.879 ms | 54.111→51.883 ms | 18.371→19.366 |
| Cache + math + worker | 54.138→43.080 ms | 54.111→43.080 ms | 18.371→23.080 |

The [full ordinary report](trace-report-001/REPORT.md) records all tails and
actual work. Cache-only loses 1.56/1.60% P50. Math improves 4.17/4.12%; worker
improves 20.43/20.39%. Worker P95 is 44.121/44.120 ms and max44.152 ms at both
caps. All 2,304 ordinary samples pass 12 FPS; none 24/28. Every measured cohort
has zero simulation drops and zero clamped time; this concerns simulation
accounting, not lost LCD frames.

| Mode | Warmup steps /cohort | Measured steps /96 presents | Final App step |
|---|---:|---:|---:|
| Reference, both caps | 94 | 313 | 407 |
| Cache, both caps | 94 | 316 | 410 |
| Math, cap 0 | 89 | 297 | 386 |
| Math, cap 30 | 89 | 298 | 387 |
| Worker, both caps | 75 | 249 | 324 |

The trace retains 7,206 measured contexts; sample-step sums equal each
collection/end App-step difference. Five dynamic keys match all 24 final pairs.
Different elapsed windows naturally need different numbers of updates. Do not
compare screenshots from these different endpoints as one camera phase or
describe the ordinary comparison as equal simulation work.

The trace receipt remains immutable `CAPTURED_PENDING_NATIVE`; the later
strict analysis is `TIMING_AND_NATIVE_EVIDENCE_VALID`. Rewriting the original
receipt would invalidate its dynamic native binding.

## What changed in the budget

At fixed N1, update P50 is 20.864 ms reference,21.718 cache,18.584 math and
10.169 worker. Worker raster/presentation are 4.444/32.039 ms. Ordinary worker
update/raster/presentation P50 are 9.912/4.417/31.898 ms. These observations
overlap or describe different interval boundaries; their percentiles cannot
be added into a fitted complete-frame time.

Caching moves sky calculations out of rasterization, but does not establish
an isolated cache gain: this candidate also refactors column traversal, and
its slower update offsets the raster saving. Keep it as a reference, not a
performance recommendation by itself. Math plus worker is the strongest
measured mode for this preset. Worker-versus-reference includes arithmetic
changes; worker compute 0→1 is a separate next comparison.

A native RGB565 payload is 153,600 B; at 40 MHz its ideal wire-only time is
30.720 ms. Update still precedes presentation here, so the roughly10 ms
projection remains exposed despite spare work inside the DMA window. The
separate double-index producer prototype is an experiment to hide projection;
its allocation, task lifecycle and displayed throughput are not proved by
these synchronous-worker numbers.

| Resource | Observation / scope |
|---|---|
| Scene arena / two DMA strips | 101,376 /20,480 B, unchanged |
| Actual candidate object allocation | 308 B; direct factory, no NamedScene wrapper |
| Minimum timed candidate/reference heap | 127,276 /127,528 B; −252 B candidate |
| Minimum timed largest block | 86,004 B |
| Recorded lifetime heap minimum | 121,444 B; includes untimed work |
| Loop /worker stack high-water minima | 4,028 /3,452 B remaining; cumulative observations |
| Telemetry drops /external commands | zero in all timed cohorts |

These are different memory scopes, not an additive complete-chip ledger.
Stable samples do not prove transient minima, fragmentation resistance or
multi-hour health. Nominal free-byte subtraction is not admission proof for
an extra76,800-byte cache plus control/task storage.

The offline [formatter proof correction](CAPACITY-CORRECTION-002.md) preserves
signed zero and emitted decimal width: current status/finish bounds are
1,472/3,292 bytes, within1,535/3,401 limits (109-byte finish margin). Old
receipts remain unchanged; no firmware input or physical result is altered.

## Evidence and reproduction

Both [fixed](fixed-abba-001/analysis.json) and
[trace](trace-abba-001/analysis.json) analyses validate all raw temporal order,
post-end quartets, mode/configuration/steps,76,800 generated/transmitted pixels,
15 submissions, no skipped tiles and exact software finals. Native manifests
are [fixed](fixed-oracles-001/manifest.json) and [trace](trace-oracles-001/manifest.json).
The report manifests bind original input and every generated output hash.

The [operator commands](README.md), [capture](capture.py), [strict analysis](analyze.py),
[native generator](generate_oracles.py) and [offline reporter](report-tools/README.md)
are reproducible. Replays use fresh output folders; preserve original data.
The independent [physical audit](../../research/next-voxel-headroom-001/amber-physical-review-001/FIXED-REVIEW-001.md)
recomputes samples/repeats and reruns strict analysis without opening UART.
The separate integration/rig reviews and 16/16 final shared native checks
preceded installation. Complete D37 CI also passes; its default ESP32 build
is not a substitute for the experimental target build and installation above.

Continue HUD-free worker auditions with explicit batch 1/prepare 1, cap 30 and
the measured controls. Compiled batching remains off and the preserved
reference stays available. Qualify other presets/controls, worker0/1 and
longer transitions before changing defaults. LCD GRAM, optical cadence,
owner motion acceptance, power interruptions and multi-hour endurance remain
separate gates. No broader renderer or clock claim follows from this matrix.
