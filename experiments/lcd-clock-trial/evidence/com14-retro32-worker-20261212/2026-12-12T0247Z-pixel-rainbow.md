# COM14 · Retro32 worker · #105 Pixel Rainbow

02:47 UTC slot. Exact resident worker source `e17f005369fea167f882cbb3eb4d90b88bc69881`, installed app SHA-256 `0f83b0655dbf884e6fe776180d82ee48b22151b6e65eceeb971a1d6bc90a63b9` per [installation receipt](README.md). Existing power-session qualification was reused, with no new probe, reset or flash. CORE 0, stream, 16 rows, PIPE1; original FX and frame-17 firmware oracle. Each case captured three 40-frame runs.

| LCD write clock | Samples | p50 interval (µs) | p95 interval (µs) | Presents/s at p50 | Frame 17 |
|---|---:|---:|---:|---:|---|
| 40 MHz | 120 | 30766 | 30772 | 32.50 | `19cab2b6` |
| 80 MHz | 120 | 15405 | 15409 | 64.91 | `19cab2b6` |
| 40 MHz | 120 | 30766 | 30772 | 32.50 | `19cab2b6` |

80 MHz stayed at the transfer ceiling, no dual-core follow-up warranted for this effect. Returned to 40 MHz, CORE 0 and the standard #133 live demo; qualification remained armed. These are presentation intervals, not optical refresh, visible tearing, or touch latency. The worker exports p50/p95, not individual intervals or maxima. Next: take the slowest historical 40 MHz p95 still untested from the pinned 36-effect cohort.

<details><summary>Sanitized firmware receipts</summary>

```json
{
  "device": "COM14",
  "source": "e17f005369fea167f882cbb3eb4d90b88bc69881",
  "id": 105,
  "dual": false,
  "qualification_reused": true,
  "probe": null,
  "complete": true,
  "restored": {
    "write_hz": "40000000",
    "qualified": "1",
    "lease_ms": "0",
    "dual_rows": "0",
    "rows": "16",
    "pipe": "1",
    "transfer": "stream"
  },
  "rows": [
    {
      "mhz": 40,
      "fx": "retro32-pixel-rainbow",
      "n": 120,
      "p50_us": 30766,
      "p95_us": 30772,
      "frame17": "19cab2b6",
      "receipts": [
        "BENCH_CLOCK,write_hz=40000000,dual_rows=0",
        "BEGIN,BENCH32,scenes=1,rows=16,samples=40,repetitions=3,warmups=3,frame_timing=render_plus_dma_submit_pipelined,interval_timing=task_yield,target_p95_us=31250,transfer=stream,pipe=1",
        "BENCH_RESULT,target=32,id=105,name=retro32-pixel-rainbow,render_p50_us=30761,render_p95_us=30767,interval_p50_us=30766,interval_p95_us=30772,fps_p50_x100=3250,fps_p95_x100=3249,target_pass_p95=1",
        "BENCH_HEAP,free=246176,largest=110580,min_free=237404,integrity=1",
        "BENCH_ORACLE,scene=105,frame17=19cab2b6",
        "END,BENCH32",
        "RETRO_EXACTNESS,scene=105,serial4=19cab2b6,runtime=19cab2b6,pass=1"
      ]
    },
    {
      "mhz": 80,
      "fx": "retro32-pixel-rainbow",
      "n": 120,
      "p50_us": 15405,
      "p95_us": 15409,
      "frame17": "19cab2b6",
      "receipts": [
        "BENCH_CLOCK,write_hz=80000000,dual_rows=0",
        "BEGIN,BENCH32,scenes=1,rows=16,samples=40,repetitions=3,warmups=3,frame_timing=render_plus_dma_submit_pipelined,interval_timing=task_yield,target_p95_us=31250,transfer=stream,pipe=1",
        "BENCH_RESULT,target=32,id=105,name=retro32-pixel-rainbow,render_p50_us=15400,render_p95_us=15404,interval_p50_us=15405,interval_p95_us=15409,fps_p50_x100=6491,fps_p95_x100=6489,target_pass_p95=1",
        "BENCH_HEAP,free=246176,largest=110580,min_free=237404,integrity=1",
        "BENCH_ORACLE,scene=105,frame17=19cab2b6",
        "END,BENCH32",
        "RETRO_EXACTNESS,scene=105,serial4=19cab2b6,runtime=19cab2b6,pass=1"
      ]
    },
    {
      "mhz": 40,
      "fx": "retro32-pixel-rainbow",
      "n": 120,
      "p50_us": 30766,
      "p95_us": 30772,
      "frame17": "19cab2b6",
      "receipts": [
        "BENCH_CLOCK,write_hz=40000000,dual_rows=0",
        "BEGIN,BENCH32,scenes=1,rows=16,samples=40,repetitions=3,warmups=3,frame_timing=render_plus_dma_submit_pipelined,interval_timing=task_yield,target_p95_us=31250,transfer=stream,pipe=1",
        "BENCH_RESULT,target=32,id=105,name=retro32-pixel-rainbow,render_p50_us=30761,render_p95_us=30767,interval_p50_us=30766,interval_p95_us=30772,fps_p50_x100=3250,fps_p95_x100=3249,target_pass_p95=1",
        "BENCH_HEAP,free=246176,largest=110580,min_free=237404,integrity=1",
        "BENCH_ORACLE,scene=105,frame17=19cab2b6",
        "END,BENCH32",
        "RETRO_EXACTNESS,scene=105,serial4=19cab2b6,runtime=19cab2b6,pass=1"
      ]
    }
  ]
}
```

</details>
