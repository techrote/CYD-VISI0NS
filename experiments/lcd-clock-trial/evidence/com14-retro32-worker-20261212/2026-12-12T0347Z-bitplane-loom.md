# COM14 — #108 Bitplane Loom, 03:47 UTC

Physical scheduled test on 2026-12-12. Exact archived Retro32 #108 was the next unmeasured effect by the historical full 001 stream/16/PIPE1 interval p95 ranking (ID tie-break). Previously measured #17, #104, #105, #133 and #135 excluded. Next ranked: #109, then #110.

Installed worker source `e17f005369fea167f882cbb3eb4d90b88bc69881`, source fingerprint `310aee94b9f3b7efa89dcdaaf8eca1fa66339222aa837888968939bf0b052a4e`, app0 artifact SHA-256 `0f83b0655dbf884e6fe776180d82ee48b22151b6e65eceeb971a1d6bc90a63b9` (install receipt; not read back this run). Runtime exact source and app0/VALID verified. Existing per-boot 80 MHz qualification reused, no new probe. Repo-specified staged runner, COM14 only, exclusive mutex, serial render, 16-row stream with cross-frame pipelining (PIPE1). 120 measured intervals per clock, 360 total.

| LCD MHz | Interval p50 µs | Interval p95 µs | Median presents/s | Frame 17 |
|---:|---:|---:|---:|---|
| 40 | 30766 | 30772 | 32.50 | `9efcf09c` |
| 80 | 15405 | 15410 | 64.91 | `9efcf09c` |
| 40 | 30766 | 30773 | 32.50 | `9efcf09c` |

80 MHz reached the expected transfer ceiling, so no duplicate dual render run. Frame 17 matched the reference four-row render in all windows. This proves firmware transfer cadence and the sampled software render oracle, not optical refresh, visual tearing or full GRAM equality on this run. Bench's #133 demo, initial core mode and 40 MHz idle restored; no flash, reset, slot or persistent changes. Raw per-frame intervals were not exported by this image.

## Raw firmware benchmark receipts

```text
BENCH_CLOCK,write_hz=40000000,dual_rows=0
BEGIN,BENCH32,scenes=1,rows=16,samples=40,repetitions=3,warmups=3,frame_timing=render_plus_dma_submit_pipelined,interval_timing=task_yield,target_p95_us=31250,transfer=stream,pipe=1
BENCH_RESULT,target=32,id=108,name=retro32-bitplane-loom,render_p50_us=30761,render_p95_us=30767,interval_p50_us=30766,interval_p95_us=30772,fps_p50_x100=3250,fps_p95_x100=3249,target_pass_p95=1
BENCH_HEAP,free=246176,largest=110580,min_free=237404,integrity=1
BENCH_ORACLE,scene=108,frame17=9efcf09c
END,BENCH32
RETRO_EXACTNESS,scene=108,serial4=9efcf09c,runtime=9efcf09c,pass=1

BENCH_CLOCK,write_hz=80000000,dual_rows=0
BEGIN,BENCH32,scenes=1,rows=16,samples=40,repetitions=3,warmups=3,frame_timing=render_plus_dma_submit_pipelined,interval_timing=task_yield,target_p95_us=31250,transfer=stream,pipe=1
BENCH_RESULT,target=32,id=108,name=retro32-bitplane-loom,render_p50_us=15400,render_p95_us=15403,interval_p50_us=15405,interval_p95_us=15410,fps_p50_x100=6491,fps_p95_x100=6489,target_pass_p95=1
BENCH_HEAP,free=246176,largest=110580,min_free=237404,integrity=1
BENCH_ORACLE,scene=108,frame17=9efcf09c
END,BENCH32
RETRO_EXACTNESS,scene=108,serial4=9efcf09c,runtime=9efcf09c,pass=1

BENCH_CLOCK,write_hz=40000000,dual_rows=0
BEGIN,BENCH32,scenes=1,rows=16,samples=40,repetitions=3,warmups=3,frame_timing=render_plus_dma_submit_pipelined,interval_timing=task_yield,target_p95_us=31250,transfer=stream,pipe=1
BENCH_RESULT,target=32,id=108,name=retro32-bitplane-loom,render_p50_us=30761,render_p95_us=30767,interval_p50_us=30766,interval_p95_us=30773,fps_p50_x100=3250,fps_p95_x100=3249,target_pass_p95=1
BENCH_HEAP,free=246176,largest=110580,min_free=237404,integrity=1
BENCH_ORACLE,scene=108,frame17=9efcf09c
END,BENCH32
RETRO_EXACTNESS,scene=108,serial4=9efcf09c,runtime=9efcf09c,pass=1
```

Final LCD STATUS (selected fields): `{"write_hz":"40000000","qualified":"1","lease_ms":"0","dual_rows":"0","rows":"16","pipe":"1","transfer":"stream"}`.
