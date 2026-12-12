# COM14 Retro32 · upper bound on further FPS gains

05:02 UTC · Software-only postprocessing of authenticated physical receipts, not a new panel measurement. Exact worker `e17f005369fea167f882cbb3eb4d90b88bc69881`. Latest physical [#106](https://github.com/techrote/CYD-VISI0NS/blob/d147c612df597e856370d591aa15cff5e15bfadc/experiments/lcd-clock-trial/evidence/com14-retro-pacing/2026-12-12T0417Z-diamond-sun.md), [#108](https://github.com/techrote/CYD-VISI0NS/blob/9f5d70cb87d1372b1c95000308cc8cb24f6119ad/experiments/lcd-clock-trial/evidence/com14-retro32-worker-20261212/2026-12-12T0347Z-bitplane-loom.md), [#109](https://github.com/techrote/CYD-VISI0NS/blob/4eeb8a9fa41aec4387d5951fa5c66dc87c94a583/experiments/lcd-clock-trial/evidence/com14-retro32-worker-20261212/2026-12-12T0447Z-cobalt-stair-raster.md) all use full 320×240 RGB565 stream/16/PIPE1. CORE0 80 MHz p95 was 15,410 µs, 50 µs over the 15,360 µs payload-only floor. Even eliminating every last non-wire interval would improve p95-derived throughput by at most **0.326%** at the same payload and SPI clock. #106 CORE1 measured 15,409 µs, consistent with that limit. This neither measures spare CPU capacity nor says compute is free; under overlapping DMA, meaningful CPU work can already be hidden in the same interval.

**Next cohort:** #110 Acid Honeycomb then #112 Aqua Interference, after confirming no newer physical receipt. Expected frame 17 `53a5f76f` then `ec1b24bf` from [pinned archived host tests](https://github.com/techrote/CYD-VISI0NS/blob/4ff5a0b09596d1ba6b0afd42e8b51963e48ad723/experiments/lcd-clock-trial/evidence/com14-retro32-offline/2026-12-12T0402Z-next-oracles.md). Serial CORE0 40→80→40 first. For the same payload, skip throughput-only CORE1 when 80 p95 is within 0.5 ms of floor; if above, inspect the timing and queue pressure before assigning the excess to raster. If the two 40 MHz p95 controls disagree by >150 µs, investigate drift first. These are triage thresholds, not admission requirements, and don't apply to optical refresh, max frame time, or other transfer shapes. Work for the spare core should add useful diagnostics, not chase a theoretical ~0.3% on these effects. Do not change the installed guard or routine clock qualification.

Host audit tested the three known cases and five synthetic controls: 720 µs overhead asks for profiling, return drift diverts to isolation, and truncated/missing-sample/below-wire input is rejected. The input is normalized from already validated complete firmware receipts; this is not a substitute for authenticating them.

```js
function audit(rows) {
 if(rows.length!==3 || rows.map(x=>x.hz).join()!=="40000000,80000000,40000000") throw Error("clock order");
 const floor=r=>320*240*16e6/r.hz;
 for (const r of rows) if(r.n!==120 || !Number.isFinite(r.p50) || !Number.isFinite(r.p95) || r.p50<floor(r) || r.p95<r.p50) throw Error("invalid full-frame sample accounting");
 if(Math.abs(rows[2].p95-rows[0].p95)>150) return {verdict:"return-drift"};
 const fast=rows[1], excess=fast.p95-floor(fast), budget=500;
 return {verdict:excess<=budget?"near-wire; skip CORE1 throughput run":"profile before CORE1",
         wire_us:floor(fast), excess_p95_us:excess, p95_speedup_ceiling_pct:100*(fast.p95/floor(fast)-1)};
}

```
