# PFX specialized-blend physical A/B

Matched O3 firmware comparison on the mission ESP32-D0WD-V3. Both sides use phase 0, speed 8, hue 128, scale 512, stream16/PIPE1, 120 frames × 5 repeats per tuple, fixed LCD SPI 40 MHz and CPU 240 MHz. Raw UART and snapshot artifacts are checksum-validated by the analyzer before timing aggregation.

Status: **A_B_COMPLETE_EQUIVALENT_SPEEDUP**  
Baseline O3: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Specialized O3: `52994501c944adfd5f9ac0341f64657d43f844b0a660efa29f3df06caf15644e`  
Exact RGB565 frame hashes: **True**  
Before/after and cross-image GRAM matches: **True**  
Heap integrity in every repeat: **True**  
Every tested workload faster: **True**

| Workload | Blend | Repeats | Baseline p95 ms | Specialized p95 ms | Frame time change | Speedup | Hash/GRAM | Free heap B→C | Largest block B→C |
| --- | --- | ---: | ---: | ---: | ---: | ---: | :---: | ---: | ---: |
| 1×1 | average-sum | 5 | 40.772 | 35.272 | -13.49% | +13.49% | yes | 236236→236236 | 110580→110580 |
| 1×1 | product | 5 | 38.504 | 36.249 | -5.86% | +5.86% | yes | 236236→236236 | 110580→110580 |
| 1×1 | absolute-difference | 5 | 40.123 | 33.988 | -15.29% | +15.29% | yes | 236236→236236 | 110580→110580 |
| 1×1 | sign-gated | 5 | 38.504 | 33.976 | -11.76% | +11.76% | yes | 236236→236236 | 110580→110580 |
| 4×2 | product | 5 | 109.755 | 99.756 | -9.11% | +9.11% | yes | 236236→236236 | 110580→110580 |
| 8×4 | product | 5 | 312.223 | 290.601 | -6.92% | +6.92% | yes | 236236→236236 | 110580→110580 |

## Interpretation

This optimization spends flash on four compile-time blend variants and keeps the same framebuffer and parameter math. Judge the result by both the lower-load 1×1 rows and the compute-bound 4×2/8×4 rows. These are completed-frame service intervals; LCD scanout cadence and subjective smoothness are separate observations.

The raw evidence and exact build provenance remain in the sibling baseline/candidate cohort directories and `build-manifest.json`.
