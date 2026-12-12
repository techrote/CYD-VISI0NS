# VISI0NS: 40/80 MHz LCD trial on lightweight FX

**Status: Experimental / HOLD.** Starts at 40 MHz; never a new default.
This is a different build target, not an FX transplant. Original Gate and
Plasma effects, stock renderers, ESP32 CPU (240 MHz), flash clock (40 MHz),
and touch SPI (separate bus) are unchanged. This trial's LCD read clock is
4 MHz; only the display **write** clock changes between cohorts.

## Build and install boundary

From a clean checkout of this branch, use the pinned PlatformIO stack:

```sh
pio run -e cyd-serial-ota-lcd-clock-trial
g++ -std=c++17 -Wall -Wextra -Werror -I. experiments/lcd-clock-trial/test_gate.cpp -o /tmp/visions-lcd-gate
/tmp/visions-lcd-gate
```

Output: `.pio/build/cyd-serial-ota-lcd-clock-trial/firmware.bin`.
The candidate is app-only, compiled for the classic 4 MiB CYD with
Arduino's dual-OTA layout (slot capacity `0x140000` at `0x10000` or
`0x150000`). Use only a layout/MAC-checked resident uploader bound to this
source commit and binary. Do not use `pio upload`, flash the generated
bootloader/table/OTA seed, or use the legacy 1.5 MiB uploader manifest on
this 1.25 MiB slot. Existing app-only OTA may transfer to the inactive slot
without physical BOOT mode, but activating the candidate restarts software.
Do not enter concurrent serial sessions. Keep the prior resident app
available for rollback. Device IDs must stay out of public evidence.

## Five-minute physical check (115200 serial, one command per line)

1. Confirm ordinary `status` reports the expected clean build, `ready:true`,
   and `lcd_hz:40000000`; confirm touch and the image look normal.
2. Send `lcd probe`. Brief full-screen patterns are expected. Three full
   RGB565 writes at 40 MHz, three at 80 MHz (only after an exact 40 MHz
   baseline), one 40 MHz return; each is read back separately via LCD GRAM.
   A valid response is `lcd_gram_probe` with `pass:true`, all mismatch
   counts zero, and `active_hz:40000000`. `4294967295` means not run or
   failed submission. An unreadable baseline is **inconclusive**, not
   evidence against 80 MHz, and cannot unlock 80. Pattern timings include
   pattern generation, byte conversion, submission and DMA drain, not
   readback.
3. Configure the comparison once, waiting for each status line before the
   next command: `cap 0`, `damage 0`, `transport window`, `pipeline 8`,
   `parallel 0`, `compute 0`, `hud 0`. Keep hands off and use the same
   scene seed, palette, parameters and preset in all three cohorts. Start
   with `scene gate`, then `preset 0`.
4. At 40 MHz run `@401 bench 96`; wait for `bench_end` and drained
   output. Then `lcd 80` and `@801 bench 96`; check the actual clock in
   `bench_begin`. Let it finish, return immediately with `lcd 40`, and
   run `@402 bench 96`. Repeat for `scene plasma`, preset 0, using
   distinct IDs or omitting IDs where the terminal supplies no tagging.
   The 80 MHz lease lasts 90 seconds and cannot be renewed while active;
   a mixed-clock bench is discarded. Requalify explicitly after ten
   minutes or on a new boot. At any time `lcd status` reports the readback
   gate and lease, and `lcd 40` restores stock speed.
5. Compare p50/p95/worst `interval_us`, `present_us`, `wait_us`,
   `raster_us` and `service_gap_us`; use `1e6 / p50(interval_us)` for
   median-equivalent FPS. Require 96 complete samples, identical final
   software frame/state hashes under matched inputs, equal transmitted
   pixels, zero new drops and no intervening commands. Compare both 40
   MHz witnesses to detect drift. Inspect actual panel at 80 MHz for
   stripes, colour errors, lost writes or tearing, and test touch outside
   timed windows. Stop at any persistent visual corruption/reset.

The probe is evidence about LCD GRAM on the tested board, not optical
scanout timing or a fleet-wide safety guarantee. Matched firmware sample
intervals are not optical refresh measurements. Panel tolerance, visual
acceptance, actual speedup and longer-run stability remain **NOT RUN** until
checked on hardware. Keep public results separate from UART logs carrying
MAC addresses; no board IDs in commits.
