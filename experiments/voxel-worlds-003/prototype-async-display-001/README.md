# Async display 001: exact private actor → live Sink bridge

**Portable implementation and real classic ESP32 compiler probe pass. No
target command/env, full application package, installation or physical FPS is
claimed.** Root owns the later finite-demo loan/restore wrapper and hardware.
[DESIGN.md](DESIGN.md) specifies those integration boundaries and prerequisites.
No App or Pipeline API, shared source or existing evidence was changed.

## Implemented core

[Session](include/session.h) uses the frozen Engine002 actor and private
Pipeline/SerialRows. [SinkBridge](include/session.h) forwards each rectangle
field, pointer and result to the real `visions::display::Sink` interface.
It performs no byte swapping, metadata reinterpret cast, extra borrow or
implicit wait. Thus the real Sink's prepared-buffer bookkeeping and failure
semantics remain in charge. RGB565 strip allocations are reused exclusively;
there is no full RGB framebuffer or additional color conversion worker.

Begin requires exclusive live 101,376-byte maps/front, a separate 76,800-byte
back, and distinct nonoverlapping strip spans. The Engine checks map/back
geometry and capabilities; Session also rejects strip overlaps with either
actor span. Pointer geometry is not proof of arbitrary allocation ownership.
The target producer is core 0, priority 1, with an 8,192-byte stack request;
the core 1 owner alone expands RGB565 and owns SPI. Esp32Rows stays idle.

Call `prepare` with 1..4 contexts and a palette. They are copied fieldwise into
the private types and then into the actor's one bounded job. Non-null compute,
invalid controls and a second pending job reject. `presentAndPromote` displays
the previous immutable front, leases it until the private Pipeline returns
after the **last real Sink wait**, then waits/promotes the prepared back. It
returns distinct presented/prepared frame, sequence and control-revision
metadata. Palette/horizon/parameter changes therefore have one prepared-frame
latency; backpressure waits rather than inventing dropped simulation work.

An I/O failure prevents further frames, drains accepted work and discards
publication. Reentrant lifecycle/prepare/present during a Sink/service callback
rejects without altering the outer call. Stop joins and explicitly destroys
Engine control before returning storage to the caller. RTOS-owned stack/TCB
cleanup may occur later at idle. Failed stop quarantines Session and spans;
the target wrapper must keep a persistent Session alive and render nothing
from the lent App arena. No timeout grants permission to free it.

[runFinite](include/finite.h) implements a bounded 1..128-presentation owner
loop using one reusable Packet and a pure fill callback. It adds no per-frame
UART, sample array or heap allocation. It always attempts joined stop, reports
where it failed, and distinguishes the final prepared cache from the last
displayed image. The caller may free/restore only when `stopped=true`.
This is fixed-context work, not an ordinary accumulator/cap controller.

## Exact provenance and semantic scope

[source-inputs.json](source-inputs.json) freezes 46 source inputs and 19
generated private files. `frozen/actor` preserves exact admission001 private
bytes, themselves derived from Engine002. `private` changes only its namespace
and experiment/host-model macro spellings. Frozen shared headers come from
the immutable D37 snapshot. The replay helper verifies all originals and
transformed hashes before a fresh native build.

The actor uses **Amber002/current-M semantics and its older projection code**.
It is not the installed Amber003 arithmetic/worker implementation. Native
pixels/state are exact against the frozen slow sequential current-M reference,
but performance comparisons must label that code difference. No measured
Amber003 gain is attributed to this candidate.

## Evidence

Final host qualification reproduces:

- 240 full native RGB565 frames / 600 accepted contexts, all three presets,
  default/custom seeds, counts 1..4, eight palettes, parameter/horizon changes,
  initial frame 0 and prepared final frame 100 versus last displayed frame 96.
- Prepare0/1 and strips4/8/16 through a fieldwise real-Sink interface, including
  in-place endian conversion and deferred reads only at wait.
- 8,400 actual held-strip lease assertions: promotion, second presentation,
  prepare and stop reject during the outer presentation; final front hash is
  unchanged even while producer owns back. Copied caller inputs are poisoned.
- A persistent real host producer held through the final wait proves the
  intended concurrent schedule and promotion boundary. It is not RTOS timing.
- Seven boolean begin/prepare/submit/wait failures, including final wait;
  accepted work drains, every RGB565 borrow releases, and shutdown is required.
- Guarded spans, five begin refusals without actor-byte mutation, invalid input
  rejection, stop with accepted-but-unpresented work, bounded finite success,
  invalid plan and reuse after complete shutdown.

Target probe compiles **real classic ESP32 GCC/SDK O3 ET_REL objects** with
exceptions/RTTI off. It retains Session/finite, Engine and Pipeline method
symbols, ABI sections, disassembly and compiler stack metadata. `-MD` captures
system/toolchain headers as well as SDK/local dependencies, and the compiler
binary is hashed. This is neither a full linked application nor RTOS execution.

| Target resource | Bytes |
| --- | ---: |
| Session / Start | 152 / 72 |
| Reusable Packet / per-frame result | 640 / 184 |
| Finite result / Sink bridge | 136 / 8 |
| Actor control / alignment | 2,272 / 8 |
| Producer stack request / StaticTask_t API type | 8,192 / 344 |
| External primary / new back | 101,376 / 76,800 |
| Compiler static frame: begin / prepare / present / stop | 688 / 672 / 192 / 112 |
| Compiler static frame: runFinite | 912 |

Static function frames are **not** whole call-chain peaks or physical HWM.
For example, runFinite calls prepare, so its stack cost cannot be assessed in
isolation. Extra control/task/back plus wrapper globals and owner stack must
be admitted on the actual new image; old free/largest values are insufficient.
No performance forecast follows from host overlap or operation counts.

Two initial local builds failed on a missing initializer-list facility and an
omitted frozen reference translation unit. Both were build setup defects,
corrected before the final fresh build. They were not target executions or
frame failures. Earlier checkpoints remain distinct from final receipts.

## Reproduce / integrate

From this directory, use fresh paths:

```powershell
python tools/qualify.py --build build-fresh --output evidence/host-fresh
python tools/target_probe.py --output evidence/target-fresh
```

The one-shot `tools/freeze.py` is intentionally not rerunnable over this
preserved snapshot. Qualification replays its transformation from frozen bytes.
Do not use the host producer backend or this ET_REL probe as an install image.

For the later target wrapper, first qualify admission001. Integrate this core
behind a separate finite opt-in command/env on a precisely recorded source
base. Drain ordinary rendering/SPI, release only Scene, allocate back first,
then run the bounded core with a safe yield-only service hook. Do not call
normal App input, OTA, ordinary status or a nested display pipeline while the
arena is lent. No per-frame UART. Emit begin/finite result/resource/end and
correlated normal status only at safe drained boundaries, with exact formatter
bounds and no unconditional ready claims. Cleanup/free/forced frame 0 restore
must reuse the reviewed admission lifetime rules. Default builds are unaffected.

Independent review, actual-main host coverage, full target image/stack/telemetry
qualification and source/tree/self-test/VALID gates remain prerequisites for
installation. After that, measure complete-frame tails, context/endpoints,
controls latency, heap/task cleanup, watchdog and optical behavior on hardware.
Preserve no-gain/negative findings. No new donor code or licensing grant is
introduced; retain existing repository/component notices on reuse.
