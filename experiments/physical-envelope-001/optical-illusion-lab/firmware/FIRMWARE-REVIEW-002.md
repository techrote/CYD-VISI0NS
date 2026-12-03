# Combined shader audition firmware review 002

Date: 2026-12-03  
Scope: read-only review of the 18-scene adapter and command/benchmark behavior.

## Findings closed

- All six new effects write logical RGB565 words to the existing native
  320×240, double-buffered 16-row tile path. The established byte swap is still
  applied once to the tile that is not owned by DMA. No extra full-frame buffer
  or render-time allocation was added.
- The flow, caustics and optics pack calls use their declared controls and
  native-resolution APIs. The optics adapter multiplies the shared phase by
  four to cancel that pack's internal quarter-rate temporal scale; the same
  firmware speed and phase therefore produce a common phase step across the
  shader families.
- If `BENCH` arrives during auto-tour, firmware snapshots the current scene
  phase before disabling auto. The fixed-control capture script then sets all
  controls explicitly, waits for `BENCH_DONE`, and verifies every reported
  control, scene identity, heap-integrity result and source digest.
- Shader `cancel` scales amplitude by `(strength × (255-cancel))/255`. An
  amplitude of zero can retain a dark or color base in some packs; the API and
  README do not claim that every effect reaches uniform black.
- The 0–511 phase range and speed cap of eight make the optics phase
  normalization multiply safe in 32-bit arithmetic.

## Validation evidence

- Full integrated O2 and O3 firmware builds pass with `-Wall -Wextra -Werror`.
- Flow, caustics and optics packs pass their independent oracle and native C++
  RGB565 comparisons; each also has classic ESP32 O2/O3 translation-unit
  builds. The caustics harness includes stitched 16-row strips and a
  nonzero-origin rectangle.
- Existing 12-scene qualification summaries remain readable by the revised
  analysis tool; backward-compatibility was checked on a temporary copy.

## Remaining qualification

All six new shader effects have completed three fixed-control 120-frame timing
cohorts on the flashed O3 image with stable heap and DMA-block reports. Two
exceeded 24 fps; four did not. The auto-tour is running again. Human LCD review
and sustained endurance remain open, and the prior 12-scene FPS measurements
remain separately attributable to the earlier application image.

Reviewer: `/root/shader_flow` (read-only integration review, including the
three closed control/benchmark findings above). No hardware was accessed.
