# COM13 · what the strip service-gap metric can and cannot prove

05:37 UTC · exact source review plus synthetic pacing model, no board activity. Physical [4 vs 8](https://github.com/techrote/CYD-VISI0NS/commit/6bd37d03b0172c88128bac3e60d5b834b6b26635) and [8 vs 16](https://github.com/techrote/CYD-VISI0NS/commit/54c4107906d4025a705d891b27e313cdd78d6728) found roughly 572/1,127/2,236 µs internal service-gap p95 but unchanged 83 ms Kinetic frame pacing. Those physical data are hardware telemetry, not actual touch samples.

In exact #40 `b5271a652c80dd8f44f04100ce1e496241a8c3b3`, [pipeline accounting](https://github.com/techrote/CYD-VISI0NS/blob/b5271a652c80dd8f44f04100ce1e496241a8c3b3/src/display/pipeline.cpp#L86-L111) measures callback arrival inside present. [Touch acquisition](https://github.com/techrote/CYD-VISI0NS/blob/b5271a652c80dd8f44f04100ce1e496241a8c3b3/src/platform/esp32/main.cpp#L203-L217) has its own **8 ms minimum**. [Loop dispatch and simulation](https://github.com/techrote/CYD-VISI0NS/blob/b5271a652c80dd8f44f04100ce1e496241a8c3b3/src/platform/esp32/main.cpp#L495-L534) dispatches input only in the idle benchmark state and doesn't poll inside `app->step()`. A touch acquired during presentation still waits until the next loop to change the scene. Firmware status maxima are cumulative, not per-benchmark percentiles.

An ideal constant present cadence would round the three callbacks to 8.008/9.016/8.944 ms acquisition spacing, not 0.572/1.127/2.236 ms. A toy loop with 47 ms unserviced simulation and 34.27 ms presentation, using those spacings only to generate callback opportunities, shows worst synthetic gaps ~49.24/54.22/54.44 ms over 20 cycles. Real service opportunities and phase vary; **these are synthetic, neither a physical estimate nor measured input latency**. The non-monotonic quantization case is why the smaller callback statistic cannot by itself qualify a touch setting.

**Actionable next test:** don't rerun strip rows just to infer touch. A fixed repeatable input witness must run with bench idle, same scene/row/compute/preset and device clock; acquisition and dispatch must be timestamped separately. Use existing cumulative maxima only to detect a *new high*, not to compare a new run that stays below a historical high. For a real A/B percentile, separately approve a bounded per-epoch trace or independent optical input-to-visible-change measurement. With no such trace today keep stream/8, and use the faster simulation path rather than promising 4-row touch improvement. No flash or source changes.

```js
function cycle({service, sim, present, cycles=20}) {
  let last=-8000, acquired=[], calls=[];
  for(let n=0;n<cycles;++n){
    const frame=n*(sim+present);
    calls.push(frame);
    for(let t=service;t<=present;t+=service) calls.push(frame+sim+t);
  }
  for(const t of calls) if(t-last>=8000){acquired.push(t);last=t;}
  const intervals=acquired.slice(1).map((t,i)=>t-acquired[i]);
  return {acquired:acquired.length, lo:Math.min(...intervals), hi:Math.max(...intervals)};
}
```
