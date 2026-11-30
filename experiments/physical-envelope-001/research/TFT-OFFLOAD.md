# TFT-OFFLOAD — repository comment snapshot

Source: https://github.com/techrote/CYD-VISI0NS/pull/10#issuecomment-7287918350

Posted: 2026-11-30T18:29:09Z; captured from PR conversation on 2026-11-30.
This is a historical snapshot; the live repository comment is authoritative.

## TFT offload follow-up: controller scroll vs rectangle writes

**Scope and provenance.** I reviewed the lab source at [c7a4e2c](https://github.com/techrote/CYD-VISI0NS/blob/c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13/experiments/physical-envelope-001/src/main.cpp) and the saved [capture receipt](https://github.com/techrote/CYD-VISI0NS/blob/c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13/experiments/physical-envelope-001/evidence/campaign-20261130-165602/receipt.json) plus [summary](https://github.com/techrote/CYD-VISI0NS/blob/c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13/experiments/physical-envelope-001/evidence/campaign-20261130-165602/summary.csv). That historical O2 capture identifies firmware SHA256 `a8ddfc09e9c28c1314c43e7c1939f914b5ca86dcc690ceb50a29b9a5f0c8f80e`, source digest `f3d7ebbdafefc6ff1c31612ec625483adb671fd46c186c07bc7753d909e59f5a`, an ESP32-D0WD-V3 rev3 at 240 MHz, ILI9341, SPI write 40 MHz/read 4 MHz. These readings are from that capture, not a rerun of the current O3 build. All follow-up experiments below are **NOT RUN**.

**Native controller scroll is different from LovyanGFX `scroll()`.** The [ILI9341 DS V1.11](https://robu-prod-media.s3.ap-south-1.amazonaws.com/uploads/2018/02/ILI9341_v1.11.pdf) defines `VSCRDEF` (0x33) as top-fixed, scrolling and bottom-fixed *frame-memory line* counts; for the 320-line controller they must sum to 320 for defined scrolling. `VSCRSADD` (0x37) changes the first frame-memory line mapped after the top-fixed area. This remaps retained GRAM rather than copying every retained pixel, but the newly exposed strip still needs pixel data. The datasheet says a new pointer/picture takes effect at the next panel scan to avoid tearing, and says 0x37 is ignored in controller Partial mode.

The pinned LovyanGFX 1.2.32 [`LGFXBase.cpp`](https://github.com/lovyan03/LovyanGFX/blob/1.2.32/src/lgfx/v1/LGFXBase.cpp) routes its software `scroll()` through panel `copyRect`; [`Panel_Device.inl`](https://github.com/lovyan03/LovyanGFX/blob/1.2.32/src/lgfx/v1/panel/Panel_Device.inl) implements that copy by reading and rewriting rows or columns through `readRect`/`writeImage` with a temporary buffer. It does not perform the ILI9341 pointer-only scroll. The current raw test prints `software_lgfx_scroll=copyRect` as a comparator label; it did **not** time or run that software path.

**What the physical capture measured.** `PARTIAL` is ordinary DMA rectangle transfer in normal display mode, not ILI9341 controller Partial mode. It times `startWrite + pushImageDMA + waitDMA + endWrite`; each rectangle has 2 warmups and 40 samples, with the same prefilled source buffer reused, and a 1 ms delay outside timing. Thus the reported byte count is payload size, not a count of pixels whose value changed between samples.

| RGB565 rectangle | Payload | Median | Measured payload rate |
|---|---:|---:|---:|
| 320×1 | 640 B | 156 µs | 4.10 MB/s |
| 320×8 | 5,120 B | 1,076 µs | 4.76 MB/s |
| 320×16 | 10,240 B | 2,109 µs | 4.85 MB/s |
| 160×120 | 38,400 B | 7,786 µs | 4.93 MB/s |
| 80×60 | 9,600 B | 1,977 µs | 4.86 MB/s |
| 40×30 | 2,400 B | 515 µs | 4.66 MB/s |

`SCROLL` set rotation 6 (portrait 240×320), `VSCRDEF=(0,320,0)`, then timed 160 raw 0x37 writes advancing by two lines, spaced 10 ms apart: median/p95/p99 12 µs, max 16 µs. It wrote no newly exposed strip during the sweep and measured command submission/completion only. It therefore establishes neither a complete scrolling-workload rate nor visible smoothness. The experiment used portrait rotation 6; the normal renderer uses landscape rotation 5. Scroll addresses refer to frame-memory lines: MADCTL ML changes line ordering and MV transposes axes, so the visible scroll direction and usable bounds in rotation 5 remain unqualified. No captured scanout/TE timing or owner-confirmed visual scroll acceptance exists.

**Bounded next comparisons (NOT RUN).** First, render a color-coded moving ticker or interference field with native 0x37 plus 1–2 exposed-line writes, full-frame shifted redraw, and LovyanGFX `scroll()/copyRect`; report total bytes, CPU time, transfer time and stable frame cadence across wrap. Repeat with axis markers in portrait 6 and renderer landscape 5; confirm the visual direction and wrap on the actual panel before adopting it. Second, use a moving oscilloscope trace/sparkle or sparse cellular patch to compare one bounding dirty rectangle, several merged rectangles and full-frame redraw, including changed-pixel count separately from bytes sent. Find the measured merge threshold, then inspect tearing/ghosting at the intended cadence. Keep ordinary rectangle updates distinct from ILI9341 Partial mode; do not combine Partial mode with VSCRSADD.

