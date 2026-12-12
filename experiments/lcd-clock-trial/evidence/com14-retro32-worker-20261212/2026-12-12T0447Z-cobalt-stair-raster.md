# COM14 Cobalt Stair Raster (#109) · 04:47 UTC

Exact resident Retro32 source `e17f005369fea167f882cbb3eb4d90b88bc69881`, app0 VALID, CORE0 / 16 rows / stream / PIPE1. Reused the boot qualification; no probe, flash, reset or NVS write. Three groups of 120 measured frames (360 total).

| SPI | Interval p50 | Interval p95 | Presents/s (p50) |
|---|---:|---:|---:|
| 40 MHz | 30766 µs | 30772 µs | 32.50 |
| 80 MHz | 15405 µs | 15410 µs | 64.91 |
| 40 MHz | 30766 µs | 30773 µs | 32.50 |

The firmware's serial4 and runtime frame 17 hashes matched `a618a3c0` in all three groups, also matching the [independent host oracle](https://github.com/techrote/CYD-VISI0NS/blob/4ff5a0b09596d1ba6b0afd42e8b51963e48ad723/experiments/lcd-clock-trial/evidence/com14-retro32-offline/2026-12-12T0402Z-next-oracles.md). At 80 MHz the cohort is near the wire limit, so no CORE1 rerun. This measures firmware throughput, not optical refresh, tearing, or all-frame exactness. No per-frame interval export; maxima unavailable.

Cleanup restored #133 live demo and verified 40 MHz, CORE0, qualification retained and lease zero. Next distinct ranked cohort: #110, pending rechecking completed cases.

```text
BENCH_CLOCK,write_hz=40000000,dual_rows=0
BEGIN,BENCH32,scenes=1,rows=16,samples=40,repetitions=3,warmups=3,frame_timing=render_plus_dma_submit_pipelined,interval_timing=task_yield,target_p95_us=31250,transfer=stream,pipe=1
BENCH_RESULT,target=32,id=109,name=retro32-cobalt-stair-raster,render_p50_us=30761,render_p95_us=30767,interval_p50_us=30766,interval_p95_us=30772,fps_p50_x100=3250,fps_p95_x100=3249,target_pass_p95=1
BENCH_HEAP,free=242628,largest=110580,min_free=236812,integrity=1
BENCH_ORACLE,scene=109,frame17=a618a3c0
END,BENCH32
RETRO_EXACTNESS,scene=109,serial4=a618a3c0,runtime=a618a3c0,pass=1
BENCH_CLOCK,write_hz=80000000,dual_rows=0
BEGIN,BENCH32,scenes=1,rows=16,samples=40,repetitions=3,warmups=3,frame_timing=render_plus_dma_submit_pipelined,interval_timing=task_yield,target_p95_us=31250,transfer=stream,pipe=1
BENCH_RESULT,target=32,id=109,name=retro32-cobalt-stair-raster,render_p50_us=15400,render_p95_us=15403,interval_p50_us=15405,interval_p95_us=15410,fps_p50_x100=6491,fps_p95_x100=6489,target_pass_p95=1
BENCH_HEAP,free=242628,largest=110580,min_free=236812,integrity=1
BENCH_ORACLE,scene=109,frame17=a618a3c0
END,BENCH32
RETRO_EXACTNESS,scene=109,serial4=a618a3c0,runtime=a618a3c0,pass=1
BENCH_CLOCK,write_hz=40000000,dual_rows=0
BEGIN,BENCH32,scenes=1,rows=16,samples=40,repetitions=3,warmups=3,frame_timing=render_plus_dma_submit_pipelined,interval_timing=task_yield,target_p95_us=31250,transfer=stream,pipe=1
BENCH_RESULT,target=32,id=109,name=retro32-cobalt-stair-raster,render_p50_us=30761,render_p95_us=30767,interval_p50_us=30766,interval_p95_us=30773,fps_p50_x100=3250,fps_p95_x100=3249,target_pass_p95=1
BENCH_HEAP,free=242628,largest=110580,min_free=236812,integrity=1
BENCH_ORACLE,scene=109,frame17=a618a3c0
END,BENCH32
RETRO_EXACTNESS,scene=109,serial4=a618a3c0,runtime=a618a3c0,pass=1
```
