# COM14 · Gate and Plasma at 40/80 MHz

Exact candidate `31d39fdc0f3d1c61e686e21576e0639e90e7f2df`, app SHA-256 `409ae28e704b488b1fdad515b79bf4917b352a676b899d7af4c543688b7d5865`. Resident UART OTA wrote the 933,328-byte clean app to 0x150000, verified it, and acknowledged COMMIT. The software restart selected 0x150000 and reported image state 2 (VALID), display and touch ready at 40 MHz. Prior resident app retained at 0x10000. Initial ROM-mode board was restarted into the old receiver beforehand; no further manual BOOT/RESET needed for activation.

LCD GRAM probe at 4 MHz read: zero errors in all three 40 MHz, all three 80 MHz and one 40 MHz return patterns. Median write (including pattern generation) 38.418→23.014 ms. On this single COM14 panel, 80 MHz passed the exact readback gate.

| Effect | First 40 MHz | 80 MHz | Return 40 MHz |
|---|---:|---:|---:|
| Gate | 13.514 FPS | 13.699 FPS | 13.513 FPS |
| Plasma | 14.954 FPS | 15.152 FPS | 14.958 FPS |

96 samples in each of six windows, preset 0, cap off, HUD off, 8-row window transport, serial raster/compute, damage off. Within each effect the state/frame hashes, scene parameters and 7,372,800 transmitted pixels per window matched. All benchmark records were collected; two cumulative telemetry drops first appeared at the start of Plasma and did not increment during its later matched windows. Do not claim no drops over the entire session. [Sanitized measurements](samples.json).

CPU raster time (~66.5 ms Gate / ~58.8 ms Plasma) dominated; DMA waits fell roughly 0.5 ms per frame. Measured effect cadence improved only ~1.3%. Optical/thermal/touch-under-motion and other boards remain unqualified. Returned to 40 MHz and restored previous scene/settings. Next, repeat matched dual-core + stream cohorts rather than making 80 MHz a default.
