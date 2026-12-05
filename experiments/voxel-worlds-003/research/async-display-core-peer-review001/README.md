# Async-display core: independent peer review 001

**PASS under the documented owner, storage and nonthrowing callback contracts.
No core source blocker found. No hardware or PlatformIO operation.** All new
builds, checks and review output are confined to this directory; frozen core,
shared source and prior receipts remain unchanged.

## Independent evidence

- A fresh MSVC Release build runs the real Session/private actor/SinkBridge
  suite: **240 full native RGB565 comparisons, 600 contexts, 8,400 held-strip
  lease checks and seven boolean Sink failure routes** pass. All three presets,
  two seeds, strip heights 4/8/16, prepare 0/1, controls/palettes, pending stop and input
  rejection remain covered. [Commands/output](commands.jsonl), [result](host-results.json).
- Independently verified **all 253 recorded SDK/toolchain/local dependency
  hashes and the actual GCC binary hash**, plus all 19 namespace/macro-only
  private-file transformations. [Input checks](input-checks.json).
- Reconstructed the original **124-file inventory** using the archived 120-byte
  .gitattributes for that one entry; the other 123 listed files are exact. The
  published 174-byte attribute file is the explicit metadata-only correction.
  Six retained CRLF JSON receipts have not been normalized or rewritten.
- Confirmed real Xtensa ELF32 little-endian ET_REL, entry 0, and retained
  Session/finite/Engine/Pipeline roots in all five target objects. This reads
  the preserved target artifacts; it is not a fresh target execution or full
  application link. [Post-replay checks](final-checks.json).
- Added five independent finite-run failure checks against the freshly built
  library: fill refusal before/after one display, invalid submit, final wait
  failure, and a gated producer failure after a valid front presentation.
  Displayed counts, unpublished next state, failure stages and retired counters
  survive joined stop correctly. [Tests](finite_failures.cpp),
  [commands/output](finite-failure-commands.jsonl).

Original inventory tree:
`2cf4e7c87f461ec3e4711955ce47f47db1ef86ae585eb7644a5098ad2f75e3e1`.
The attribute archive/addendum is in the original core's
`evidence/publication-attributes001/`; the original manifest stays frozen.

## Source and lifetime findings

| Boundary | Finding |
| --- | --- |
| Real Sink lease | Bridge copies rectangle fields and forwards the same pixel pointer/results. It adds no swap, borrow or wait. Engine's front lease survives the real Sink's final wait and endFrame on both success and boolean failure; promotion cannot run earlier. |
| Hidden input lifetime | Start palette is copied before world bake; each prepare field-copies contexts/palette and Engine copies the bounded job. Packet/caller inputs can be reused after submission. Maps, front/back, strips, Sink, test-hook context and callback objects must remain alive until the relevant synchronous call/joined stop completes. |
| Snapshot coherence | Front palette, horizon, sky/camera/frame and image remain immutable while producer owns back. Native displayed sequence/revision/frame identifies the old front, prepared metadata identifies its successor. No frame/state hashing is added to the normal publication path. |
| Reentrancy/roles | One owner is a contract; concurrent public calls are not supported. Session prepare/lifecycle/present reject during outer Sink/service calls, leaving the active operation intact. Root's later wrapper must use yield-only service and block normal App/OTA/input mutation while lending its arena. |
| Failure | Boolean I/O failure drains the RGB565 borrow, cancels accepted work/publication and prevents further frames until stop. If preparation fails after a valid front display, the finite count retains that one completed image while recording the preparation failure. |
| Stop/retirement | Joined Engine stop precedes explicit control destruction/reconstruction. Only stopped=true permits caller span reuse. Reentrant stop rejects; an actual actor-stop failure quarantines rather than freeing. Owner-memory quiescence does not prove deferred RTOS stack/TCB reclamation. |
| Finite metadata | runFinite uses fresh per-call Frame state, distinguishes final prepared cache from last displayed image, and captures actor/failure after joined stop. A final produced cache is not silently counted as displayed. |

Generic C++ exception recovery is not implemented. Sink/service/fill callbacks
must honor the nonthrowing, nonmutating contracts; target builds disable C++
exceptions. A rejected invalid/reentrant present call does not guarantee new
output metadata, so consumers should use a fresh Frame as runFinite does and
honor the returned status/failure. None of these are target timing guarantees.

## Integration limits to retain

The actor retains Amber002/current-M projection semantics/code, not the
installed Amber003 optimized projection. Equal software output does not make
their timing implementations interchangeable. Keep that difference explicit
in any serial-versus-overlap A/B. Host concurrency and fake delayed Sink reads
do not establish actual SPI overlap, contention, watchdog health or input delay.

Target Session 152 B, Packet 640 B, runFinite static frame 912 B and prepare 672 B are
compiled quantities, not whole-call peaks or measured stack margins. Full
back/control/task admission, complete target link, wrapper lifecycle/telemetry
qualification, source/tree/self-test/VALID gates, actual displayed sequence
evidence and physical cadence remain separate root-owned work. This frozen
core implements no target command/environment or resident App loan wrapper.
