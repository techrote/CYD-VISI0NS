# COM14 · tag the last strip, not CPU yield

05:17 UTC · Non-disruptive test design; no board benchmark this wake. The latest [#109 physical control](https://github.com/techrote/CYD-VISI0NS/commit/4eeb8a9fa41aec4387d5951fa5c66dc87c94a583) remains near wire ceiling, and [#106 CORE0/1](https://github.com/techrote/CYD-VISI0NS/commit/d147c612df597e856370d591aa15cff5e15bfadc) already showed no meaningful gain. No current firmware command can turn on the proposed spare-core diagnostic, so repeating CORE1 would not test it.

Exact [installed render and wait path](https://github.com/techrote/CYD-VISI0NS/blob/e17f005369fea167f882cbb3eb4d90b88bc69881/experiments/physical-envelope-001/src/retro_showcase_main.cpp#L167-L213) dispatches the last strip, flips buffers, and ordinarily lets it stay in flight. The next frame renders and swaps its first tile before the next DMA wait. [BENCHONE interval](https://github.com/techrote/CYD-VISI0NS/blob/e17f005369fea167f882cbb3eb4d90b88bc69881/experiments/physical-envelope-001/src/retro_showcase_main.cpp#L405-L423) is measured after CPU yield, not the last-strip fence. Do not add a fence at frame end; that would destroy the overlap being assessed.

**Candidate observation:** tag only the final submitted strip with the source frame sequence. On return from the existing wait, if that tag is live, take a timestamp and offer one compact record to the [drop-only SPSC queue](https://github.com/techrote/CYD-VISI0NS/commit/01de7e744a91a51ed1d4025494ca463611cbc6f3); consume it on the spare core. Account for `flushPipeline()` consuming the same tag when leaving a group, and clear the tag even when the queue is full. At 16 rows this avoids timing fourteen waits that only fence interior strips. The timestamp is an *observed completion upper bound*, with possible delay during next first-tile render, not the DMA IRQ or scanout. Keep existing CPU-yield p95 beside the new field. No serial printing while timing.

**Prototype controls:** observe previous final strip once at next wait; ordinary strips are ignored; explicit flush still accounts for stopped last frame; a full queue drops a diagnostic but advances sequence; duplicate/stale replacement rejected. The pure replay below passed these five checks (host model only, no firmware). For a separately authorized candidate: one app image, queue OFF vs ON, equal 40/80/40 lease, frame oracle, #106 control plus one justified heavy scene. Track queue pushes/drops, observed inter-frame p50/p95, input service if the image exposes it, bytes/layout and task stack headroom. Preserve 40 MHz return and leave active app alone until approval.

```js
function replay(events) {
 let last = null, misses = 0, records = [], seq = -1, count = 0;
 for (const e of events) {
   if (e.t==="final_submit") {
     if (last!==null) throw Error("final DMA overwritten without fence");
     last=e.frame;
   } else if (e.t==="wait_return" || e.t==="flush_return") {
     if (last===null) continue;              // not a frame completion
     if (last<=seq) throw Error("duplicate or stale frame");
     seq=last; ++count;
     if (e.queueFree) records.push([last,e.tick,e.t]); else ++misses;
     last=null;
   }
 }
 return {records,misses,count,pending:last};
}
```
