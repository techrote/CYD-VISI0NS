# PFX phase-cache physical A/B

Baseline and candidate use the same full mission board identity, optimization profile, parameter tuples, per-tuple transport and frame counts. Receipts, raw UART hashes, snapshot metadata, and each RGB565/PNG snapshot digest are verified before analysis. Timings are completed-frame service intervals.

Baseline SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Candidate SHA-256: `52d133b5deeecc62055486b33f9717d7befe1a171006ce2b39035083c06ae7cd`  
Frame hashes identical: **yes**  
Heap checks pass: **yes**

| Workload | Blend | Transport | Repeats | Baseline p95 (ms) | Candidate p95 (ms) | Change | Speedup | Free heap B→C | Largest block B→C | Min free B→C | Frame hash equal | Heap checks | GRAM captures |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | :---: | :---: | --- |
| 1×1 speed 8 | product | stream 16 / P1 | 5 | 38.505 | 44.318 | +5.813 ms | -15.10% | 236236→222796 | 110580→110580 | 226380→212940 | yes | pass | tick 17: match |
| 4×2 speed 8 | product | stream 16 / P1 | 5 | 109.755 | 145.546 | +35.791 ms | -32.61% | 236236→222796 | 110580→110580 | 226328→212888 | yes | pass | tick 17: match |
| 8×4 speed 8 | product | stream 16 / P1 | 5 | 312.222 | 437.009 | +124.787 ms | -39.97% | 236236→222796 | 110580→110580 | 226328→212888 | yes | pass | tick 17: match |

## Interpretation

**Reject cache candidate 001 as a performance optimization.** It preserved every tested RGB565 frame and GRAM readback, but was slower at every workload. At 1×1 it also moved the baseline from below the 24 FPS interval budget to above it.
At the heaviest tested workload, separate render/interval p95s were 312.216/312.222 ms for baseline and 437.003/437.009 ms for cache. The nearly equal values show that computation, rather than LCD transfer, sets this workload’s frame rate.
The candidate reduced free heap by 13,440 B; the largest contiguous free block changed by +0 B. Heap-integrity checks passed on both images. The extra coordinate tables therefore bought no throughput and consumed memory.

Full raw receipts, samples, event logs, serial bytes and snapshots remain in the listed input directories.
