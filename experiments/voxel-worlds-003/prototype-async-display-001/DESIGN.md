# Async Amber display 001: narrow integration design

**Isolated implementation lane; not installed or timed.** Preserve the ordinary
D37 renderer. Qualify async-admission001 before physical display overlap.
Root owns integration, packaging, serial and hardware.

## Existing boundaries and bridge

Frozen Engine002 supplies copied jobs, one immutable front snapshot, two
externally owned indexed caches, a core 0 FreeRTOS producer and core 1 display
owner. Its private namespace avoids helper/ODR collisions with Amber003. Its
`present` requires private Pipeline/SerialRows types; it cannot accept the live
`visions::display::Pipeline` by reinterpret cast or matching-layout assumption.

Use a private Pipeline and SerialRows plus a tiny Sink bridge forwarding
begin/prepare/submit/wait/end to the admitted real display Sink. Rectangles
are copied fieldwise; pixels are the existing RGB565 strips. The bridge owns
no framebuffer and performs no conversion. Initially use full native strips,
16 rows and optional prepare1. One pipeline owns strips/SPI at a time. This
requires **no App or Pipeline API change** and preserves the final DMA drain
on success and boolean I/O failure. Stuck hardware is not made cancelable.

Borrow App's arena only after both sinks/workers drain and Scene is released.
App, arena allocation and RGB565 strips remain live. Allocate the separate
76,800-byte back first. Keep Esp32Rows idle; never nest its synchronous jobs.
Preserve admission's stop/destroy-before-free and forced frame 0 restoration.

## Portable session protocol

Session owns Engine, private Pipeline/SerialRows and small metadata. External
arena, back, real Sink and strips remain caller-owned.

1. Begin from exclusive drained storage, seed/preset and copied palette/view.
   Startup creates the valid front frame 0.
2. Accept at most one next job: copy 1..4 contexts and full palette, reject a
   non-null compute pointer and invalid controls. No queue or per-frame heap.
3. Present the previous front with its own palette/view snapshot. Its lease
   spans **every strip and final real sink wait** while producer computes back.
4. After present returns, wait accepted work and promote. Controls/palette
   submitted now appear next presentation. Return explicit presented/prepared
   sequence/frame/control revision. Prepared is not displayed.
5. Boolean I/O failure prevents further frames, drains accepted contexts and
   discards publication. Reentrant lifecycle/submit/present from Sink/service
   callbacks rejects without changing the outer operation.
6. Shutdown joins owner-memory completion and destroys control before caller
   storage may retire. Failed stop quarantines Session/spans and disables normal
   rendering; a host deadline alone does not prove shutdown succeeded.

## Target integration

Root approved a **finite opt-in demo**, not an ordinary App registry alias.
Use a separate gated environment/command and admission001's lifecycle scaffold,
full source/VALID preflight, normal queue/OTA exclusion and restore handling.
Explicitly label async mode rather than claiming the released App Scene is
healthy. First use a copied finite control schedule; do not parse normal input
or OTA while arena is lent. No per-frame UART. A small preallocated finite
sample array may be added after core/lease correctness, with end/status closure
drained and bounded separately. No public App/Pipeline API changes are needed.

The frozen actor uses its **Amber002/current-M semantic implementation**, not
installed Amber003's exact arithmetic/worker implementation. Pixels/state are
expected equal under matched inputs, but code/costs and identity differ. Bind
the copied Engine002 and private helpers explicitly; do not relabel them 003.

## Gates before physical overlap claims

- Admission001 must fit and repeatedly restore on the actual new image. Its
  87,608-byte nominal extra dynamic sum is not allocator admission proof.
- Test real held-final-wait lifetime through the bridge: second present and
  promotion reject; front and DMA bytes stay immutable; all failure paths drain.
- Compare every presented frame/state/sequence/control snapshot with a frozen
  sequential oracle across presets, 1..4 copied contexts, palette and horizon.
  Account for initial frame 0 and final prepared-but-unshown snapshot.
- Fixed finite contexts do not reproduce ordinary accumulator/cap behavior.
  Backpressure/clock/latency/cadence require a separate physical protocol.
- Fresh target compile/link/stack, fingerprints, telemetry bounds, macro-off
  and first-frame rollback checks are required. Host tests do not establish
  RTOS affinity, watchdog, contention, panel tearing or hardware FPS.

Keep the first audition short, native, HUD-free and coherent. No forced task
deletion, strobe/tour patterns or unattended reset recovery. Independent review
must precede integration.
