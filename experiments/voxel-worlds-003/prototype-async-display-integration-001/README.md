# Finite async display integration 001

**Software-qualified isolated overlay; no upload, physical display or FPS
qualification.** Root owns integration, the resident updater and COM28.
The [design](DESIGN.md) explains ownership, copied inputs, timing meanings and
the borrowed sample array. This is a finite current-M/Amber002 experiment,
not a new ordinary scene or a measured replacement for Amber003.

## Frozen inputs and implementation

Base commit: `3c8744f8eab50fea86a4654105c34ef2fd539aea`, saved as 394 exact
files in [base-inputs.json](base-inputs.json). The
[patch](async-display.patch), SHA-256
`0047218aa9b8ca570ce22f2abd8cc1a0e528448756f4d1fc0c04557dee39b348`,
adds 26 overlaid files on that base. It imports the frozen Session/bridge and
Engine002 with outer .cpp macro guards only, then adds the portable controller
and a gated main/environment adapter. [core-inputs.json](core-inputs.json)
records each original/imported hash. No App or Pipeline public API changes,
new sample array, scaling, HUD or damage renderer is introduced.

The ordinary default build has the new sources macro-off and retains its
command behavior. The separate `cyd-serial-ota-async-display` environment uses
the existing dual-OTA layout, 240/40 MHz and O3 app/O2 dependencies. It adds
compiler stack-usage output without changing runtime clock limits. Existing
rollback deferral, first displayed-frame confirmation, receiver and normal
upload/reboot paths are unchanged.

## Command and transaction

After root builds/packages/installs a fresh integrated image and verifies the
full source tree, MAC, first-frame self-test and selected/running normal VALID:

```text
@8001 asyncdisplay 8 1
```

COUNT is 1..128 presentations; N is exactly 1 or 4 copied fixed contexts for
each next cache. Warmup is zero. The private seed is `0x414d4252`; preset,
palette bytes, parameters and horizon are copied from the saved App settings.
Controls remain fixed during the run. The ordinary frame cap is not applied;
one idle yield follows each owner cycle. Each accepted job gets its own
revision, which is deliberately separate from displayed/prepared frame IDs.

Save the complete pre-status quartet. Use one sole serial owner with DTR/RTS
false before opening. Do not send normal commands, OTA or touch input until
the full correlated end/status closure. No BOOT/reset is part of the command.

Success emits one begin; nine resource phases (`before-release`, `released`,
`back-allocated`, `engine-started`, `demo-complete`, `engine-stopped`,
`back-freed`, `idle-grace`, `restored`); COUNT sample rows; one end; then the
existing status/touch/resource/OTA quartet. All samples are emitted **after**
joined stop, back free and restoration. There is no per-frame UART or normal
input/OTA service inside the loan. UART drain services only the transmit ring
and bounded driver barrier, not App input.

Require end pass/stopped/restored/metadata_ok/observations_ok/job_info_valid,
no quarantine, accepted/completed/promoted jobs=COUNT, completed contexts=COUNTÃ—N,
sync_errors=0, no RX bytes/telemetry loss, and matching saved settings in final
healthy/ready/normal VALID status. Last completed display frame is `(COUNTâˆ’1)N`;
the final promoted cache is `COUNTÃ—N` and has not been displayed. Sequence and
revision are 0..COUNTâˆ’1 for display, 1..COUNT for preparation. The successful
`final_unshown_verified` flag concerns that ownership/counter relationship.
Failure packets retain explicit released/back/started flags and `saved_scene`;
they do not call the saved name an actually restored scene.

Stop failure retains the persistent Session/back/arena and disables normal
rendering. Other post-release failures join/retire, free and restart the saved
synchronous scene at frame 0 with forced horizon refresh. This does not retain
camera history. A host deadline does not cancel blocking hardware/worker waits:
on uncertain closure preserve raw evidence and close without recovery commands.

## Timing interpretation

`owner_cycle_us` covers queue/copy through promotion return; it excludes later
sample capture and the between-frame idle yield. `display_interval_us` uses
timestamps immediately after actual final Sink waits, including inter-frame
tail/promotion/capture/yield/next work. Row 0 has no prior interval and is zero;
never invert it to FPS. `advance_outside_present_us` includes metadata, producer
wait and promotion, **not** measured projection CPU time. All private Pipeline
phases overlap and must not be summed. The separate schema names the fields
stored in the pre-existing 11,776-byte normal sample array; normal benchmark
use resumes after closure and is regression-tested.

There is no target private-cache frame/state hash in this first wrapper. Host
oracles verify exact output; target ownership/counters and an optional visual
check do not establish device pixel parity or LCD GRAM readback. A separately
reviewed untimed diagnostic would be needed for that claim.

Zero-warmup displayed endpoints and older kernel code differ from a normal
30-warmup update-then-display benchmark. These results cannot establish a
baseline speedup. Matched endpoint/serial control is future work after actual
overlap safety. Physical tails, cold frames, control latency, watchdog and bus
contention remain unmeasured by this author.

## Qualification evidence

| Check | Final result / scope |
| --- | --- |
| [Host002](evidence/host-002/results.json) | PASS fresh build: 27 controller cases, 111 exact displayed native frames and 27 complete restore comparisons, presets/N1/4/horizons/models, eight failure branches including retained quarantine; actual proposed main; default macro-off |
| Actual main within Host002 | Window/stream N1/4 last LCD-model image comparisons; Esp32Rows remains allocated but receives no demo jobs; sample mapping/order/clock closure; max 128 N4; following normal benchmark successfully reuses samples[] |
| [Bounds002](evidence/bounds-002/results.json) | PASS exact emitted tokens, fixed decimals/signed zero/full OTA marker, malformed/duplicate rejection; new records including LF: 899 / 270 / 788 / 1,172 B |
| Existing normal status/finish bound | Unchanged source format on this base: 2,501-byte status burst; 3,296-byte maximum finish/status batch against minimum admitted 3,401, margin 105 B |
| [Target002](evidence/target-002/results.json) | PASS full classic resident-OTA compile/link in a private shadow; embedded exact marker checked; no upload |
| Physical finite renderer | **NOT-RUN** |

The actual-main host model omits OTA and does not execute target-only VALID/
first-frame/touch preflight. Target002 compiles that real SDK branch. Host
heaps, clocks, stack values and LCD are explicit doubles; their timing/heap
numbers are not device measurements. Native tests use a real persistent host
producer and a separately compiled slow sequential current-M reference.

Target002 embeds
`VISIONS_BUILD:3c8744f8eab5:dirty:3c53226cdb073456e9a450e4f266112f08deef07e499a76833f87cb9fa1ca4b2`.
Its 857,344-byte app SHA-256 is
`9d71d70662f164f9d4d35a971e99c0ab19c864801135e40528ad23592bb83a7d`.
The link reports static RAM 43,020 B and flash 856,977 B. Compiler static frames:
loop 736 B (adapter inlined), controller.run 1,168 B, Session begin/prepare 672 B,
metric callback 224 B, Telemetry formatter 1,600 B. These are **not** whole call
chain peaks or physical HWM. Root's prior admission fit does not prove this new
image's heap/fragmentation or owner stack margin.

Host001/Bounds001/Target001 are retained preliminary protocol checkpoints.
They predate explicit released/back/start fields, `saved_scene` naming and
the later actual-main worker-idle/normal-benchmark regression. Do not relabel
their input hashes as current qualification. No hardware failure is inferred.

## Reproduce and integrate

From this directory, every generated output/build/shadow path must be fresh:

```powershell
python generate.py
python run_host.py --build build-fresh --output evidence/host-fresh
python test_bounds.py --host evidence/host-fresh --output evidence/bounds-fresh
python build_target.py --shadow shadow-fresh --output evidence/target-fresh
```

`bootstrap.py` is a one-shot snapshot and refuses existing base/overlay trees.
The target helper uses its own Git/index/ref and read-only object alternate;
it makes no commit/shared source/root .pio change and has no upload/port action.
Its shadow binary is not an approved install package. Final provenance binds
current sources/receipts and generator replay separately.

Final [Provenance002](evidence/provenance-002.json) directly inventories real
files named `build_target.py` and `build.h`. The earlier inventory filter
mistook file basenames for generated directory names. The original helper and
an [inventory-only addendum](evidence/provenance-filter-001/addendum.json) are
preserved; the base ledger already bound those header/tool bytes. No compiled
input, test executable or target image changed, and no tests were relabeled.

Root should apply/review on an explicit source base, run the actual shared
native/target gates, commit/package exact source and qualify the new image's
first frame/VALID state. Start with a paused known scene and COUNT1/N1, then
small bounded runs; inspect heap, remaining owner/producer stack, final DMA and
restore status before larger timing cohorts. Keep the first visual audition
coherent and HUD-free; no automatic tours, strobe or reset recovery. Existing
repository/component license status remains; no new external donor was added.
