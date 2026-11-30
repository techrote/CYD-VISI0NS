# LX6-DSP — repository comment snapshot

Source: https://github.com/techrote/CYD-VISI0NS/pull/10#issuecomment-7287495130

Posted: 2026-11-30T18:12:02Z; captured from PR conversation on 2026-11-30.
This is a historical snapshot; the live repository comment is authoritative.

**LX6-DSP follow-up: classic ESP32 assembly, MAC16, fixed point and packed pixels**

Source-based assessment for PHYSICAL-ENVELOPE-001. The qualified graphics firmware remains unchanged; the proposals below are **NOT RUN** unless explicitly identified as existing physical measurements. No instruction-count calculation is presented as measured throughput.

The relevant chip is the classic ESP32-D0WD-V3 at 240 MHz. Its installed Xtensa configuration enables scalar FP, MAC16, hardware loops, MIN/MAX, SEXT and CLAMPS; it does not supply S3 vector instructions. The matching official [IDF v4.4.7 core configuration](https://github.com/espressif/esp-idf/blob/v4.4.7/components/xtensa/esp32/include/xtensa/config/core-isa.h) is the capability reference. MAC16 uses signed halfword operands, paired word loads and a 40-bit accumulator; Espressif's bundled implementation shows the actual [MAC16 load/multiply schedule](https://github.com/espressif/esp-dsp/blob/9b4a8b42b98f2f7cd614e47bb4d159acbe500bee/modules/dotprod/fixed/dsps_dotprod_s16_m_ae32.S).

**What is already measured**

These are medians from the complete O2 cohort `final-a-o2-m2-r0`, 768 samples per case (3 repetitions × 256), using `esp_timer_get_time()` wall time:

| Matched workload | Reference | Competing kernel | Ratio |
|---|---:|---:|---:|
| Toroidal Life, 128×96, packed state | 5,965 µs | 292 µs, 32-cell bit-sliced | 20.43× |
| RGB565 blend, 320×16 pixels, weight 7/16 | 619 µs | 470 µs, packed RB/G arithmetic | 1.32× |
| Feedback cross stencil, 128×96 | 2,532 µs | 1,738 µs, rolling byte loop | 1.46× |

The paired final state/output fingerprints agree. These are kernel measurements, not whole-frame speedups. Displayed cellular/feedback simulation uses 160×120 state expanded 2×; do not relabel the 128×96 isolated cases as full-resolution simulation.

Exact provenance: source [`c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13`](https://github.com/techrote/CYD-VISI0NS/commit/c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13), source digest `dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5`, image SHA256 `53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315`. Cohort receipt/raw/summary reside under `experiments/physical-envelope-001/evidence/final-a-o2-m2-r0/`; raw RX SHA256 `67c1243e96f1b90f52582334b7c3fcadc2f20f74b82b128c3032e2475c924f12`. These newer evidence files are pending the campaign's next archive commit at the time of this comment. The [kernel source](https://github.com/techrote/CYD-VISI0NS/blob/c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13/experiments/physical-envelope-001/src/lab_kernels.cpp), [Life source](https://github.com/techrote/CYD-VISI0NS/blob/c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13/experiments/physical-envelope-001/src/life_bits.cpp) and [measurement runner](https://github.com/techrote/CYD-VISI0NS/blob/c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13/experiments/physical-envelope-001/src/main.cpp) are already pinned.

**Bounded optimizations worth testing**

1. **Life: reduce memory and count-plane work before assembly.** Current portable `loadWord` decodes four bytes; inspected O2 object code retains byte loads/shifts. Add a separate aligned, word-storage implementation while preserving the existing unaligned portable fallback and explicit bit order. Roll previous/current/next words across each row so adjacent outputs reuse loaded words; peel toroidal edges. A second independent competitor can omit the fourth count plane: eight neighbors produce counts 0..8, and count 8 has low three bits 000, which cannot match 2 or 3. Therefore the high count bit is unnecessary for the B3/S23 decision. Validate that algebra against all 512 local 3×3 patterns and existing narrow/short torus oracles. **Both variants NOT RUN.** The 160-pixel demonstration has only five words per row, so setup/register-spill cost can dominate.

2. **RGB565: batch two pixels without changing color arithmetic.** Existing packed blending already exploits separated RB fields; O2 disassembly already uses a hardware `loop`, `mull/mul16u`, halfword loads and stores. Merely rewriting that loop in assembly has no established gain. A bounded competitor can use aligned 32-bit pair loads/stores, unpack each halfword, apply the current exact formula, and use a scalar odd-pixel tail. Do not multiply two adjacent 16-bit pixels as one 32-bit packed value: weight products need extra bits and can cross lanes or overflow. Do not feed `color & 0xf81f` directly into signed MAC16: it can exceed 32767. Test all endpoint/clamped weights, odd lengths, legal aliases and alignment offsets against the retained channel oracle. **Pair batching/assembly NOT RUN.**

3. **Feedback: a two-lane integer stencil is more directly matched than per-pixel DSP calls.** Put two unsigned byte cells in 16-bit-spaced lanes, form `4*C + U + D + L + R`, and shift/mask each lane. A lane sum is at most 2040, so this particular weighted sum fits 11 bits without inter-lane carry. Apply decay, sparse excitation and saturation separately per lane initially: packed subtraction can borrow across lanes, and this behavior must match the existing scalar result exactly. Peel wrap edges and preserve 1/2-cell fallback cases. Packing/unpacking cost may outweigh reduced arithmetic. **NOT RUN.** Calling a reduction routine once per pixel, or converting a whole byte field to S16 for five taps, is not an established win.

4. **MAC16: target longer weighted filters, not packed color or Boolean Life.** For a new 8/16/32-tap separable blur/field, compare ordinary C against a small pinned LX6 MAC16 loop using the upstream scheduling pattern. Use internal, word-aligned, padded input/coefficient storage, explicit tap order and scalar tails. Prove a bound on the sum of absolute products plus rounding below the signed 40-bit range; choose output scaling and saturation deliberately. The bundled `dsps_dotprod_s16_ae32` requires at least 4 inputs and returns a rounded/scaled int16 result, not a raw 32-bit accumulator ([wrapper](https://github.com/espressif/esp-dsp/blob/9b4a8b42b98f2f7cd614e47bb4d159acbe500bee/modules/dotprod/fixed/dsps_dotprod_s16_ae32.S)). That rounding contract differs from the feedback kernel's unsigned floor shift. Include halos, byte↔S16 conversion and intermediate traffic in the complete-field result. **New MAC16 graphical filter NOT RUN.**

5. **Q15 oscillator: preserve quality while testing scheduling.** Current code already uses an unsigned wrapping phase accumulator and 256-entry interpolated Q15 table. For an unrolled/assembly competitor preserve `a + floor(((b-a)*fraction +128)/256)`, including negative deltas and wrap. Substituting C signed division truncation would change negative rounding. The bounded intermediate fits int32 here; avoid C signed overflow/left shifts in generalized versions. MAC16 does not remove the LUT gathers. ESP-DSP's paired complex nearest-LUT oscillator changes the output/quality contract and should be reported as a separate experiment. **Additional oscillator scheduling NOT RUN.**

**Assembly, memory and measurement constraints**

Use small out-of-line routines with the windowed Xtensa ABI; account for general registers and special state (`SAR`, loop registers, MAC registers/accumulator). The SDK's [context frame](https://github.com/espressif/esp-idf/blob/v4.4.7/components/xtensa/include/xtensa/xtensa_context.h) and [extra-state definitions](https://github.com/espressif/esp-idf/blob/v4.4.7/components/xtensa/esp32/include/xtensa/config/tie.h) are the primary references. Keep ISR and task interactions explicit; do not hide missing clobbers in inline assembly. Audit first/last loads and nonzero first samples: the bundled generic signed16 multiply has a previously documented static first-output concern, so it is not a trusted packed-color shortcut.

Allocate byte/halfword/float work arrays in internal byte-addressable DRAM and verify actual alignment; retain DMA-capable LCD buffers. `MALLOC_CAP_32BIT` alone permits IRAM and forbids byte/halfword accesses, and float instructions cannot use instruction RAM as ordinary float data. See [IDF4.4.7 capability rules](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32/api-reference/system/mem_alloc.html) and the [explicit float restriction](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/mem_alloc.html).

Test one hot routine in IRAM only as a separate code-placement A/B; record IRAM/data-heap cost. Do not change clocks or the qualified image. For short timings use a pinned-core cycle counter and warm/cold-cache cohorts, then retain ordinary interrupt-enabled wall-time/frame distributions. Hardware loops already emitted by the compiler, instruction counts and upstream cycle tables do not establish the speed of a new schedule. Espressif documents these measurement/cache effects in the matching [IDF4.4.7 performance guide](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32/api-guides/performance/speed.html).

Acceptance requires exact output first, guarded buffers and meaningful native/target oracles, then repeated isolated timings and complete displayed-frame cadence from a newly identified image. Current 40 MHz full-screen RGB565 wire time is theoretically 30.72 ms before overhead; CPU savings can increase workload capacity without increasing displayed FPS. No new assembly, MAC16 visual kernel, IRAM placement, or pair-pixel implementation has been physically qualified by this review.

