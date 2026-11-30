# DUALCORE — repository comment snapshot

Source: https://github.com/techrote/CYD-VISI0NS/pull/10#issuecomment-7287770151

Posted: 2026-11-30T18:23:04Z; captured from PR conversation on 2026-11-30.
This is a historical snapshot; the live repository comment is authoritative.

## DUALCORE follow-up: classic ESP32 work partitioning

### What the firmware actually does

At PR head `c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13`, MODE 3 pins a priority-2, 3,072-byte worker to CPU0. For each 16-row strip, that worker renders one half while the calling task renders the other; the caller joins before submitting that strip. This is 15 dispatch/join pairs per frame at 16 rows (30 if configured for 8 rows). The caller is not explicitly pinned in this source. MODE 5 sends one state-step job per cellular/feedback frame: CPU0 reads the current state and writes the alternate state buffer while the caller renders the current state and streams tiles, then joins and swaps after the transfer drain. MODE 2 does the state step and rendering on the caller. The source paths are [worker/mode setup](https://github.com/techrote/CYD-VISI0NS/blob/c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13/experiments/physical-envelope-001/src/main.cpp#L91-L118), [frame dispatch and timing scopes](https://github.com/techrote/CYD-VISI0NS/blob/c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13/experiments/physical-envelope-001/src/main.cpp#L308-L372), and [fast state rendering](https://github.com/techrote/CYD-VISI0NS/blob/c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13/experiments/physical-envelope-001/src/lab_kernels.cpp#L148-L235).

### O2 pipeline measurements

All values below are medians in microseconds except mean FRI/FPS. Each case has 120 sampled frames per scene/strategy (three repetitions of 40); cadence is pooled from the raw FRI samples. FPS is 1,000,000 / mean FRI.

| Scene | Mode | FR frame | FRC main span | FRB worker span | FRW submit/wait | Mean FRI / FPS |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Plasma | 2 | 31,349 | 7,778 | 0 | 23,532 | 33,000 / 30.303 |
| Plasma | 3 | 31,120 | 4,277 | 0 | 26,803 | 32,000 / 31.250 |
| Interference | 2 | 31,392 | 8,429 | 0 | 22,926 | 33,000 / 30.303 |
| Interference | 3 | 31,142 | 4,649 | 0 | 26,454 | 32,000 / 31.250 |
| Cellular | 2 | 31,454 | 3,054 | 0 | 28,365 | 33,000 / 30.303 |
| Cellular | 5 | 31,014 | 2,605 | 457 | 28,370 | 32,000 / 31.250 |
| Feedback | 2 | 33,961 | 4,941 | 0 | 28,979 | 34,999 / 28.572 |
| Feedback | 5 | 30,971 | 1,952 | 2,994 | 28,979 | 32,000 / 31.250 |

MODE 3 cuts the measured main span for plasma/interference by about 3.5–3.8 ms, but FRW rises by about the same amount; complete FR improves only 0.23–0.25 ms. For cellular and feedback, total frame and cadence barely change. The split therefore demonstrates concurrent generation, but not a substantial end-to-end win in this setup. Per-strip notification/join work and shared-memory/DMA contention are plausible contributors to the extra FRW; these captures do not isolate their costs.

MODE 5 is a better fit for stateful scenes: feedback moves about 3 ms from the main span to the overlapping worker span, with FRW unchanged and FR improving by about 3 ms. Cellular’s change is smaller. Separately pooled medians are not additive, but FRC+FRB is approximately the MODE 2 FRC for both scenes: the step is moved and hidden under rendering/transfer, not eliminated. On three fresh O2 MODE 5 boots at rows=8, every scene’s mean FRI was 32,000 us (31.25 FPS); pooled worker spans were 455 us cellular and 2,993 us feedback. The three O3 rows=8 boots also held 32,000 us for all scenes, with 448 us and 2,614 us worker spans respectively.

FRB is a worker elapsed span that overlaps the frame, not CPU occupancy and not an additive frame cost. MODE 3 FRC includes its per-strip join wait. FRW is elapsed time inside the LCD submit/wait calls, not measured wire occupancy. FRI includes the loop’s 1 ms yield and scheduler/tick alignment; it is not panel scanout. For example, O3 MODE 2 plasma FR was 31,348 us versus O2’s 31,349 us, while FRI changed from 33 ms to 32 ms. That cadence step is not evidence of a compiler speedup.

### Memory interpretation and bounded next A/Bs

The captured CYD is ESP32-D0WD-V3, revision 3, two cores at 240 MHz, with no PSRAM API memory. The tile and state allocations use internal memory; MODE 5’s source and destination state arrays are distinct, but its renderer and worker read the same current-state array while the worker writes the next array. The ESP-IDF 4.4 SMP guide describes the dual cores’ symmetric shared memory and bus serialization; the [memory-types guide](https://docs.espressif.com/projects/esp-idf/en/v4.4/esp32/api-guides/memory-types.html) and [ESP32 Technical Reference Manual](https://www.espressif.com/sites/default/files/documentation/esp32_technical_reference_manual_en.pdf) document internal SRAM/DMA access. This makes bus contention possible, but no current measurement identifies SRAM-bank bandwidth, cache effects, or notification cost independently.

Recommended bounded follow-ups:
1. For MODE 3, compare 25/50/75 percent strip partitions at rows=8 and 16, keeping frame/scene phase, seeds, DMA strategy and output pixels fixed. Verify tile hashes before timing, and report the notification count with FR/FRC/FRW/FRI.
2. For MODE 5, compare one whole-state job with fixed row-band jobs on the same seed/phase and state hashes. Add a bounded internal-SRAM read/write load at 0/1/2 fixed passes plus a register-only control, pinned one core at a time; keep raster/state hashes constant and record buffer regions. This separates bus pressure from added computation more cleanly than changing the renderer and scheduler together.

### Provenance

Source digest: `dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5`. O2 firmware SHA-256: `53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315`; O3 application-only firmware SHA-256: `7cc486fafaf64b618f4401c3b86d2607979aab838814d68a419e3d78f06a1ea0` (IDF/LovyanGFX framework remained the O2 build). Raw serial capture SHA-256s:
- `final-a-o2-m2-r0`: `67c1243e96f1b90f52582334b7c3fcadc2f20f74b82b128c3032e2475c924f12`
- `final-a-o2-m3-r0`: `edc1c4a13ea0dbb7e870668a13bab05a53d49b7d02de9f6b3c5d5691b4b0b200`
- `final-a-o2-m5-r0`: `de46ffcb9e9e2eca7abfa820405501c32440ce1965fda279753168c8e8761de7`
- O2 MODE 5 rows=8 repeats: `c0be9f798e01334ea9d8802db1fb67b44455bce8423c09ec6d59d6e2c99344ff`, `cae635159f06451f3e61d0c03af43b3e5730c789565336a594d5c48d5a3b7f3d`, `54b8671126b0210033ab5e072cac6b32c9362b924fffe3942c2b3608addb334b`
- O3 MODE 2/3: `017d47f623699bf30c92feb2c188b75fda6482bc124d53b739be2b5e9eae822a`, `ed1705595c73fe4a93cf7d8c2e4a371dd1df80b39acac07976ac01bc9c2e8950`
- O3 MODE 5 rows=8 repeats: `db1eaf15b5b38835b97b5ef02653e9e54a3d083a2eccc6a4127cf716f5a7bbb7`, `edeaac740f99a007cfd93023dc6ec5a57244a1d38a409b75b5139e0e5ff808e8`, `1da784fc2ab5d22d0a24c2f740a68d5baa27808f315214514116cc453f4e17c3`


