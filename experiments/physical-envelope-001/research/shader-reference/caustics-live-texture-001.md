# CAUSTICS-LIVE-001 — warped water/glass texture

**Retrieval tags:** CyberSand-inspired, caustics, water, glass, domain warp, fixed-point noise, RGB565, iridescence, live texture.

**Status:** standalone host-validated RGB565 kernel; not registered in the live gallery, target-built, or physically qualified. It is an original local interpretation informed by the CyberSand oil reference, not a line-for-line shader port.

## Visual structure

A dark navy and teal water/glass body carries broad, irregular pools. Two correlated scalar fields have unequal spatial scales and move at different rates; their overlap creates cyan, green, violet, and occasional warm caustic filaments. Four-count and seven-count curved contours share the field geometry. Sparse pearls use stable spatial hashes and brighten only when the fields align, so they shimmer with the texture instead of being redrawn as static stars. The output is direct native 320x240 RGB565: no scaling, text, HUD, glyphs, or independent overlay layer.

## Fixed-point construction

`prepareCausticsFx(tick)` builds two 81x61 planes at four-pixel sample spacing. Each node evaluates a smooth Q8 value-noise domain warp followed by three unequal FBM octaves weighted 55/30/15. Field A maps x/y over 20/18 logical units at phase `tick*2`; field B maps 13/23 units at `tick*3 + 17311`. The nominal clock is 30 ticks per second. Rendering bilinearly interpolates the scalar planes, then computes overlap, contours, hue and RGB565 per output pixel. Hue uses three phase-shifted integer triangle waves; shape and hue remain coupled to the same scalar fields.

Frozen full-frame FNV-1a hashes (little-endian RGB565 bytes): tick 17 `2ab09864`, tick 83 `96f37949`, tick 211 `6c80c365`. Between ticks 17 and 48, 74,008/76,800 pixels differ and mean absolute RGB-channel delta is 23/255. These are host measurements of motion, not a panel or frame-rate claim.

## State and integration

Two `uint8_t[81][61]` planes use 9,882 bytes. The reported kernel state is 9,887 bytes including a 32-bit prepared tick and one validity flag; the target linker may add alignment padding. There is no framebuffer or heap allocation. Preparation repeats only when the tick changes. The prepared fields are shared mutable state, so preparation/rendering must have one owner and must not overlap across tasks. Multiple strips for the same tick reuse the cache.

A normal caller only needs the rendering entry point; it auto-prepares on a new tick and supports absolute crops and strips:

```cpp
void vl::renderCausticsFx(uint16_t* dst, int x0, int y0, int width,
                          int rows, uint32_t tick);
```

At each new tick, preparation evaluates 4,941 nodes x two fields x five value-noise samples x four hash corners = **197,640 hash-cell corner evaluations**, plus interpolation and fixed-point arithmetic. Rendering samples both fields and expands color at each output pixel. The actual CYD CPU cost has not been measured; the preparation workload may be significant at live frame rates.

## Host qualification

`tools/material_caustics_check.cpp` verifies the frozen hashes, same-tick replay, 13-row strips, an arbitrary crop, invalid-input guard preservation, motion, and the 9,887-byte state budget. Host C++11 O2 and O3 builds pass with `-Wall -Wextra -Werror -fsanitize=address,undefined` and produce the same hashes. The integrated `cyd-materials-o2` and `cyd-materials-o3` target images now build successfully. Caustics uses the gallery's existing 9,882-byte shared workspace rather than adding static DRAM. The O2/O3 packages and exact build-source snapshot are under `evidence/material-caustics-prismatic-candidate-001/`. ESP32 timing, live LCD readback, and endurance remain open until the image is installed and measured on the mission CYD.
