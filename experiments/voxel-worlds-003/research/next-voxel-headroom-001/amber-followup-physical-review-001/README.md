# Independent review: Amber003 attribution follow-up

**PASS: 48 physical cohorts / 4,608 timed frames, with exact native endpoints.**
This review replays the strict raw/native analyzer into a fresh directory and
independently recalculates every interval and phase percentile, mean/peak FPS,
context count and resource bound. The fresh strict analysis is identical to
the retained result. All 24 repeat pairs improve P50, P95, P99 and maximum
complete interval. The protected capture, scripts, native manifest and install
receipt hashes remain unchanged.

This is a **separate** follow-up to the initial 24 fixed plus 24 ordinary trace
cohorts. Do not rename it or add its samples to the initial pooled tables.
See the [rig](../../../evidence/amber003-followup-001/README.md),
[closed analysis](../../../evidence/amber003-followup-001/fixed-abba-001/analysis.json),
[independent arithmetic and immutable hashes](replay-001/review.json), and
[fresh strict replay](replay-001/strict-replay/analysis.json).

The source/image are the same clean D37 firmware: commit
`d37ada07f373afb637caaf85b8f28df4fee2aa23`, full source tree
`501db7c670e64a313c1cf9c655aed040c8476057d8e8e08def924d14530c6a48`,
803,856-byte app SHA-256
`1abe1bbb7624fb444f15a450f81ab1736612aa851fed24d5bbfb34816bdd735b`.
The retained install and every source/board/slot/readiness status gate pass.
No hardware operation was performed by this reviewer.

## Attribution and complete interval results

Each comparison has ABBA order with two 96-frame cohorts per arm, 30 warmup
presents, equal seed `0x414d4252`, preset, controls (.5,.5), palette 1, native
320×240, 40 MHz LCD, window16, raster worker 1, batch1 and prepare1. Fixed N1/N4
advance exactly 126/504 final App contexts, including warmup. Cache→math holds
computation 0 in both aliases. Worker 0→1 holds the exact worker alias and changes
only the requested projection computation mode; its capability remains true
when requested computation is 0. The exact seven-command pre-bench sequence,
actual begin/status modes and group keys are audited independently of labels.

Numbers below are **microseconds**, listed P50/P95/P99/maximum, with 192 samples
per arm. Reduction means a shorter P50 complete interval, not equal-percent
FPS growth.

| Study | Preset | N | Reference P50/P95/P99/max | Candidate P50/P95/P99/max | P50 reduction |
| --- | ---: | ---: | --- | --- | ---: |
| Cache→math, compute0 | 0 | 1 | 55,004 /56,025 /56,092 /56,182 | 52,000 /52,980 /53,090 /53,175 | 5.46% |
| Cache→math, compute0 | 0 | 4 | 54,993 /55,380 /56,184 /56,184 | 51,958 /52,374 /53,120 /53,124 | 5.52% |
| Cache→math, compute0 | 1 | 1 | 55,104 /56,087 /56,196 /56,196 | 52,140 /53,088 /53,165 /53,165 | 5.38% |
| Cache→math, compute0 | 1 | 4 | 55,032 /56,092 /56,201 /56,202 | 52,041 /53,094 /53,236 /53,236 | 5.44% |
| Cache→math, compute0 | 2 | 1 | 54,984 /55,963 /56,155 /56,156 | 52,004 /53,092 /53,226 /53,227 | 5.42% |
| Cache→math, compute0 | 2 | 4 | 54,971 /55,401 /56,069 /56,069 | 51,903 /53,035 /53,158 /53,163 | 5.58% |
| Same worker alias, compute0→1 | 0 | 1 | 52,000 /52,980 /53,090 /53,175 | 43,926 /44,105 /44,146 /44,155 | 15.53% |
| Same worker alias, compute0→1 | 0 | 4 | 51,958 /52,374 /53,120 /53,124 | 43,288 /44,188 /44,315 /44,316 | 16.69% |
| Same worker alias, compute0→1 | 1 | 1 | 52,136 /53,088 /53,164 /53,165 | 43,982 /44,117 /44,172 /44,180 | 15.64% |
| Same worker alias, compute0→1 | 1 | 4 | 52,041 /53,094 /53,236 /53,240 | 43,824 /44,205 /44,267 /44,301 | 15.79% |
| Same worker alias, compute0→1 | 2 | 1 | 52,004 /53,092 /53,226 /53,226 | 43,966 /44,133 /44,217 /44,220 | 15.46% |
| Same worker alias, compute0→1 | 2 | 4 | 51,903 /53,035 /53,158 /53,163 | 43,701 /44,233 /44,312 /44,316 | 15.80% |

Across these six preset/N groups, worker-enabled **average FPS** ranges
22.86871–23.00236 and its single-interval **peak FPS** ranges 23.34867–23.69107.
Math candidates average 19.06392–19.29850 FPS. Exact mean and peak values for
every arm, plus every phase's P50/P95/P99/maximum, are in the independent JSON.
All 4,608 complete intervals pass 12 FPS; none passes 28 FPS. This provides no new
24/28/30 FPS qualification.

## Correctness, resources and limits

All 48 final software frame/state pairs match the 24-key native manifest. It
covers four aliases × three presets × two endpoints; each key was generated
with computation 0 and 1, and cross-alias pixels/state agree. The independent
current-M alias participates as a native oracle, not as an extra physically
timed arm. The measured cohorts supply 11,520 fixed simulation contexts and
have no external commands or telemetry loss inside their timed windows.
Every sample generates/transmits 76,800 pixels in 15 submissions with no skipped
tile. Native hashes establish software state/raster parity, not LCD GRAM or
optical inspection.

Sampled free heap remains at least 127,276 B, lifetime minimum 121,444 B, and the
largest free block 86,004 B. Post-end stack high-water readings remain 4,028 B
loop and 3,452 B worker **remaining**, not total stack use. Maximum sampled
pipeline service gap is 2,097 us. Input/telemetry drop counters stay zero in the
post-status records. Ordinary-playback dropped/clamped lifetime counters may
advance between host transactions; they are not fixed-window simulation loss.

Arithmetic and concurrency attribution are now separated across all presets.
The former cache-only result still stands as neutral/slightly negative versus
the original M/reference in the initial campaign; this follow-up does not turn
it into a standalone speedup. Phase medians overlap and must not be summed.
This fixed run does not prove ordinary-clock cadence, control extremes, touch
behavior, panel refresh/tearing, visual acceptance or endurance. Subsequent
grain/LUT/async candidates are not installed or timed by these results.

## Reproduce

Run only against a closed capture and use a fresh output directory:

```powershell
python experiments/voxel-worlds-003/research/next-voxel-headroom-001/amber-followup-physical-review-001/recalculate.py --capture experiments/voxel-worlds-003/evidence/amber003-followup-001/fixed-abba-001 --output experiments/voxel-worlds-003/research/next-voxel-headroom-001/amber-followup-physical-review-001/replay-NEW
```

The reviewer performs no serial import or port operation and refuses an output
directory inside the frozen capture. It hashes original inputs before/after,
requires the terminal retained analysis, invokes the existing strict gates,
compares the full analysis, and independently calculates all arithmetic.
