# Independent finite-display wrapper peer review

**Executable source review and independent host replay PASS.** No lifecycle,
pixel-sequence, restoration or telemetry-capacity blocker was found in the
reviewed final C++/protocol checkpoint. All 484 files in the author's final
Provenance002 inventory match; the host and target checks below also bind
their actual inputs independently. No port was opened, no firmware was
installed, and no shared or candidate file was changed by this review.

Reviewed specimen:
[prototype-async-display-integration-001](../../prototype-async-display-integration-001/DESIGN.md),
an isolated overlay on source `3c8744f8eab50fea86a4654105c34ef2fd539aea`.
Its applyable patch SHA-256 is
`0047218aa9b8ca570ce22f2abd8cc1a0e528448756f4d1fc0c04557dee39b348`.
The schema used here is the final `saved_scene` end field with explicit
released/back-allocated/started flags, not the earlier host-001 schema.
The final inventory tree is
`ce0f63a43151952e4df5f698089947a4fc6452b271b5e5e2cb746e3b84344bea`;
[final-checks.json](final-checks.json) binds that receipt and verifies the
27 unchanged public headers, original host artifacts, saved-scene 47-byte
bound and a byte-identical generator replay in private review storage.

## Replayed checks

- [Fresh native replay](host-results.json) passes **27 controller cases,
  111 exact displayed RGB565 images and 27 exact native restored frames**.
  The matrix covers all three presets, N=1 and N=4, automatic and explicit
  row-144 horizons, count 1/8, nondefault eye/pace, palette, seed, pause and
  model restoration. Eight failure branches cover initial drain, allocation,
  resource observation, sample recording, restoration, stop quarantine and
  final Sink wait; parser limits and quarantine retention pass.
- The real generated main model passes window/stream, N=1/4, four-frame
  sample-field mapping, final LCD-model image comparisons, metadata ordering,
  clock reset and correlated closure. It also passes the 128-present maximum,
  busy/malformed/allocation failure paths and a normal benchmark afterward,
  verifying that borrowed sample storage is reinitialized for ordinary use.
  Existing `Esp32Rows` stays allocated and receives no worker notifications
  during the private transaction. Its target-only OTA preflight is compiled
  by the target build and is not executed by this non-OTA native model.
- Macro-off main rejects the finite command and retains ordinary App/heap/task
  lifecycle behavior. All newly added translation units compile with the
  feature macro absent. Build and executable stdout are in
  [host-commands.jsonl](host-commands.jsonl).
- Independent [bounds replay](bounds-replay001/results.json) reproduces the
  exact emitted-token maxima **899 / 270 / 788 / 1,172 bytes including LF**
  for begin/resource/sample/end. All fit the 1,536-byte formatter. Six-decimal
  trailing zeros, signed zero, long saved-scene ID, full dirty source-tree
  marker and 64-bit job counters are represented. Normal source-derived
  status burst is 2,501 bytes; the existing benchmark finish batch is
  3,296 bytes with its preserved 105-byte admission margin. New records drain
  individually, and the end drains before the ordinary status quartet.

The fresh replay commands are implemented in [replay_host.py](replay_host.py).
Generated native executables/build products live only in this review folder's
ignored `build-host001`; its receipt binds the binaries and all author's
host-002 input hashes before and after execution. Timings, heap and UART in
these host models are synthetic, never device results.

## Source and ownership review

The wrapper has one owner of App, the two RGB565 strip buffers and SPI. It
requires idle/healthy state and, in the dedicated resident environment,
completed first frame, touch-ready and identical normal selected/running VALID
OTA slot. It snapshots the bounded scene identity and all required public
controls before releasing the Scene. Palette bytes are copied before the loan.
Both sinks and UART drain before releasing the App's arena. The 76,800-byte
internal back cache is requested first; maps/front reuse the existing
101,376-byte arena rather than duplicating it.

The persistent private Engine uses its own core-0 producer, with final-only
batched projection and audit hashing disabled. `Esp32Rows` is not borrowed or
called recursively. Each accepted job copies up to four contexts and a full
palette snapshot. Render spans use immutable front metadata/cache while the
producer writes only the admitted back slot. The Session's actual final
Sink wait completes before a producer result can be promoted. No normal
input, OTA, command or App render is serviced while the arena is lent.

The controller distinguishes a completed display from a prepared/promoted next
front. COUNT presents display endpoints 0 through `(COUNT−1)×N`; final
`COUNT×N` is prepared and unshown. Copied control revisions travel with the
two slots. Partial failure may count an already completed front without
claiming that a failed next preparation was displayed. Every fixed-control
sequence is checked, and telemetry labels the last promoted front separately.

Joined stop and explicit Engine destruction precede freeing the back buffer
and rebuilding the saved App scene. A failed stop retains the persistent
Session/back/arena, marks quarantine and disables normal rendering; neither
the wrapper nor its documented host policy attempts optimistic recovery.
After other post-release failures, a fresh frame-0 scene is built, with saved
parameters, horizon, model, seed, palette, pause, HUD and compute pointer. The
direct Scene horizon refresh forces correct first pixels even when App's
unchanged-row setter would otherwise skip reprojection. This is restart at
frame 0, not camera-time continuity. Native restoration oracles prove the
portable path; restored device pixels remain a separate physical check.

Callbacks and external spans retain the previously reviewed nonthrowing,
single-owner lifetime contracts. The owner must not destroy storage while
other callers use it. Owner-memory completion/join remains distinct from the
RTOS's later reclamation of its own task stack and TCB.

## Independent target/provenance audit

[verify_target.py](verify_target.py) passes against target-002. It checks
**394 base files, 26 overlay files, 22 frozen-core imports, 10 linked artifacts
and eight retained stack receipts**. All private imports are byte-identical
to the reviewed core or differ solely by the declared outer feature guard.
Unchanged base inputs also match the actual target shadow. No OTA hook,
receiver, partition table, first-frame confirmation or normal source path is
replaced by the wrapper overlay.

The independently derived full tree and embedded marker agree:

```text
source tree: 3c53226cdb073456e9a450e4f266112f08deef07e499a76833f87cb9fa1ca4b2
marker: VISIONS_BUILD:3c8744f8eab5:dirty:3c53226cdb073456e9a450e4f266112f08deef07e499a76833f87cb9fa1ca4b2
application: 857344 bytes
application SHA-256: 9d71d70662f164f9d4d35a971e99c0ab19c864801135e40528ad23592bb83a7d
```

The artifact is a real linked ELF32 little-endian Xtensa executable, not just a
retention object. Required controller, Session begin/present/stop and Engine
split-admission methods are retained. The full build's PlatformIO report is
43,020 bytes static RAM and 856,977 bytes linked flash usage. Those static
totals do not prove runtime heap admission. Generic `size` data totals are
also retained but must not be relabelled SRAM use: the Xtensa link layout
contains flash-resident data sections.

This review additionally records **302 actual listed main/private-TU `.d`
dependencies** and the exact compiler/size/nm tools. The scope is those
compiler dependency lists, not every system/header/library build input.
Hashes, required symbols and the target receipt binding are in
[target-checks.json](target-checks.json); command output is in
[target-commands.jsonl](target-commands.jsonl).

Compiler `.su` frames include controller `run` 1,168 bytes and generated
`loop` 736 bytes. They are individual compiler frames, not complete call-chain
peaks or measured remaining-stack HWM. The core's other frame limits and the
new controller/formatter chain still require target HWM observation. The
previous admission image's heap/HWM readings cannot be transferred to this
different image.

## Physical boundary

The earlier 14 admission passes authorize no displayed-overlap performance
claim for this wrapper. Its kernel remains frozen Engine002/current-M
arithmetic, distinct from optimized installed Amber003. Zero warmup and
display endpoints also differ from the ordinary benchmark's 30 warmup
update-then-display endpoints. Owner-cycle time excludes later sample
capture/yield; the separate interval between final real Sink waits includes
that intervening work. Pipeline phases overlap and cannot be summed. No
producer projection CPU timer is invented, and no per-frame state/image hash
is added to timed target work.

Next qualification belongs to root: integrate/rebuild/package with fresh full
source identity, then require a single bounded physical transaction with
new-image memory/stack, display closure and restoration evidence before
repetition. Heap fragmentation, producer/raster contention, optical behavior,
physical restored pixels, update/control latency, FPS and sustained stability
remain unproven by this host/build checkpoint. A host timeout is uncertain
closure and must stop further commands; it does not cancel the firmware.

One nonblocking documentation issue remains in the frozen candidate README:
its COUNT multiplication/minus typography is mojibake. The source, design and
formulas establish the intended `COUNT*N` and `(COUNT-1)*N` relationships.
Use those plain ASCII formulas when adopting the documentation; no compiled
change or retest is needed. The author was notified, and this review leaves
the frozen candidate bytes untouched.
