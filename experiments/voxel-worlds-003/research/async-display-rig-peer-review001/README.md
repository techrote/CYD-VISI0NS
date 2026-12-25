# Independent finite-display rig peer review

**PASS for the frozen software/parser/controller/analysis checkpoint. No
functional, source-contract or lifecycle blocker was found.** The actual new
clean candidate package was not yet available to this reviewer; its
package-bound offline plan and retained-install gate remain mandatory before
physical capture. This review opened no port, instantiated no serial object
and changed no rig, shared firmware or original evidence file.

Reviewed rig:
[async-display-physical001](../../evidence/async-display-physical001/README.md).
All **28 files** bound by its `provenance-001.json` match inventory SHA-256
`3dee200600676c7052ec92247b2e5ea385e438e59d11c220024c82ace16a9566`.
The actual source contract is the previously reviewed frozen wrapper patch
`0047218aa9b8ca570ce22f2abd8cc1a0e528448756f4d1fc0c04557dee39b348`.
All 26 applied root overlay files also match that contract after the root
integration's declared CRLF/LF normalization.

## Independent evidence

[review.py](review.py) runs the original eight test groups, freeze check,
capture/analyzer help and all six stage/transport plans. Full stdout and exit
codes are retained in [commands.jsonl](commands.jsonl), with separate findings
in [results.json](results.json). All commands succeed, and all 28 original
input hashes still match after the review.

The eight groups replay complete smoke→short→qualification chains for both
window and stream through the actual capture/controller/parser/analyzer with
an explicit fake Link and temporary nonflashable package fixtures. Their
planned totals are 14 simulated cohorts, 802 simulated presentations and
788 defined completion intervals. These are **synthetic test counts**, not
physical results. The tests also exercise every public scalar's restoration,
nondefault seed/model/preset/palette/parameters/horizon, recursive prior hashes,
phase and dump ordering, metadata/count/timing corruption, restored negatives,
retained quarantine, completed-display/failed-advance packets and uncertain
closure with no further command.

This review adds 13 independent rejection checks: wrong MAC, source tree,
VALID state, selected slot, LCD clock, input-loss counter, missing/duplicate
end, extra post-status record, Boolean timing, nonfinite copied parameter,
wrong completed-context count and a cross-transport prior. All reject. A
nonuniform statistics check verifies the analyzer's interpolated P50/P95/P99,
mean, minimum and maximum; empty input correctly returns no distribution.

## Contract and progression

The package gate requires a new **clean** `cyd-serial-ota-async-display` image,
app O3/dependencies O2, the finite-display/FreeRTOS/LMN/Amber/worker-boot flags,
actual firmware size/hash and full embedded source-tree marker. Old D37,
pre-integration 3c/admission packages and dirty shadow images reject. Before
opening COM28, the CLI verifies the successful retained install/first-frame
receipt. Each status quartet checks the mission MAC, complete source/tree,
normal selected=running VALID dual-OTA layout, touch-ready healthy App,
classic two-core chip, CPU 240 MHz, LCD/flash 40 MHz, native 320×240, 4 MiB
flash/no PSRAM and the primary/strip/borrowed-sample byte budgets.

Live status does not expose a binary SHA; the successful retained installation
receipt provides that binding. No old image's free heap or HWM is substituted
for the new image's resource observations. The inherited Link opens only
COM28, with DTR and RTS false before opening.

Each transport has its own explicit chain:

| Stage | Ordered finite commands | Presentations | Completion intervals |
| --- | --- | ---: | ---: |
| smoke | COUNT1/N1 | 1 | 0 |
| short | COUNT8/N1, COUNT8/N4 | 16 | 14 |
| qualification | COUNT96/N1, N4, N4, N1 | 384 | 380 |

There is no automatic stage progression. Short must bind a completed raw-
audited smoke PASS for the same package/install/transport/public settings.
Qualification must bind the short PASS and recursively revalidate its smoke
ancestor. Initial/configured summaries and derived cohorts are canonical-
bound to actual raw records. Prior settings derive from the audited raw
configuration quartet. Larger stages must begin in the same paused frame 0.
Negative, uncertain or progressive-resource-stop captures cannot admit a
larger run; window cannot admit stream.

Configuration is explicitly `status`, pause on, HUD off, ordinary cap 30,
damage off, pipeline 16, prepare on and selected transport. The other public
controls remain preserved. The finite private loop is uncapped; normal cap30
is saved/restored App state. Its private raster is serial on the SPI owner,
and its independent producer is core0. Preserved ordinary parallel/compute
flags do not claim that the private raster used the old worker.

## Raw ownership and frame accounting

The reader and audit require unique correlated request IDs, monotonic retained
raw timestamps, exact configuration/finite-command order and complete closure
before the next TX. A positive transaction has one begin, nine ordered
resource phases, COUNT ordered samples after restoration, one end and the
four correlated status records. There is no host TX during the loan, rendering
or sample dump. Complete closure is followed by at least one quiet second and
a fresh paused-frame0 status before the next finite command.

Begin validates the source-bound older current-M/Engine002 kernel, zero
warmup, explicit private seed, copied preset/palette/parameters/horizon,
16-row prepare-on native output, serial owner/core0 split and reused sample
storage. Sample i must display sequence/revision i at frame `i*N`, with next
prepared sequence/revision `i+1` at `(i+1)*N`; each full frame has 76,800
generated/transmitted pixels and 15 submissions. Positive end validates
COUNT accepted/completed/promoted jobs, `COUNT*N` contexts, zero sync errors,
positive producer remaining-stack HWM, all lifecycle flags and restoration.
The final `COUNT*N` front is explicitly **prepared and unshown**, distinct
from the last completed `(COUNT-1)*N` display.

The saved scene, public controls and loss counters must match the final
healthy VALID status, with paused App frame 0. This is scalar restoration and
camera-history restart. Five-decimal status and six-decimal copied begin
parameters use the documented tolerance, not a float-bit claim. The new
protocol has no target private-cache hash, restored-first-pixel hash or GRAM
readback. A later scene-reinitializing bench cannot supply that missing proof.

Known negatives retain available phases/samples and stop the host. In
particular, a completed display can be recorded while its next advance fails,
so `prepared_valid=false` is supported without falsely calling the next cache
displayed. Quarantine requires ready=false and forbids free/restore phases.
Timeout, malformed/noisy UART, short write, identity mismatch or incomplete
closure preserves partial evidence, closes the port and sends no retry,
status, stop, reset or OTA recovery command. A host timeout does not cancel
blocking firmware work.

## Timing and resource scope

The owner-cycle partition equals queue + private presentation + outside-
presentation wait/metadata/promotion wall time. It excludes later sample
capture/yield. Consecutive final-Sink-wait completion intervals include that
intervening work. Row 0 is zero because no previous completion exists; it is
omitted from cadence distributions, average FPS and deadline counts. COUNT1
therefore has no cadence estimate. All owner-cycle samples, including the
first, remain present. Quantiles use linear interpolation in sorted values;
sample counts and maxima are retained without trimming tails.

Pipeline phases overlap and cannot be summed or relabelled producer projection
CPU time. Zero warmup does not mean cold engine/world bake: admission and
initial front preparation precede the measured loop. N1/N4 end at different
camera states and supply different simulation work; their ABBA-style ordering
is not a matched speedup comparison. Neither current-M versus Amber003/D37
FPS gains nor optical panel refresh are established by this rig alone.

All phase/sample/settled memory and remaining-stack readings survive analysis.
The SDK minimum-free value is a regional historical low-watermark sum, not a
simultaneous peak. Three strictly decreasing settled free-heap values **or**
largest-block values stop a run independently. Sparse finite observations do
not prove allocator ownership, RTOS idle reclamation timing or long endurance.

## Nonblocking hardening note

The sample index `i` is equality-checked against its ordinal but lacks the
explicit integer-type check applied to the other unsigned sample fields.
Consequently, a synthetic `i=false` can compare equal to ordinal zero.
Actual bound firmware emits `i` with `%u`; presented/prepared sequence,
revision, frame, sample count and end-count checks still independently hold.
This does not change a measured interval or admit an incorrect frame endpoint,
so it is a **P3 optional parser-hardening issue**, not a physical-result blocker.
The author and root were notified. The frozen rig remains untouched.

The guide cites offline-tests-005 while the freeze receipt binds the final
offline-tests-006; both report the same eight groups. That is a minor link
refresh for future documentation, not a qualification gap.

## Remaining root gate

After the actual clean package exists, run its package-bound plan before
physical capture, then use the retained successful install receipt and the
explicit one→eight→96 progression documented by the rig. Example, substituting
the actual package path:

```powershell
python experiments/voxel-worlds-003/evidence/async-display-physical001/capture.py plan --stage smoke --package ACTUAL-CLEAN-PACKAGE/ota-app-only
```

This review's [REVIEW-PLAN.md](REVIEW-PLAN.md) was preparation only; the present
report and machine-readable receipt record the completed independent review.
