# Solar Flux voxel target implementation notes

The isolated candidate implementation is `src/population/solar_flux_voxel.cpp`, with `solar_flux_voxel.h` and generated `solar_flux_voxel_tables.h` beside it. It is not registered in the population list, and the unified target build and physical cycle measurements are pending.

## Frame data flow

1. Keep `target_tables.h` and its generated arrays in flash. The 4bpp material atlas is 2,048 bytes; the exact 80×60 one-bit stepped silhouette is 600 bytes; per-cell radial terms, a 257-entry shade table and upper-limb y table add 857 bytes; three small RGB565 palettes add 96 bytes and filament core/main/halo colors add 72 bytes. The source also has twelve 10-byte `FilamentDef` records (120 bytes), for **3,793 bytes of authored read-only data**. Check the linked target map for actual `.rodata` placement and deduplication.
2. Allocate `uint8_t cell_colors[2400]` for a packed 4bpp palette-index field, `int16_t filament_y[4][320]`, one byte-sized four-bit active-path mask per output row, path extrema and clipped x bounds, phase/frame fields, a horizon-control byte and a four-entry far-before-near path order. The exact state and `SceneInfo.state_bytes` are both 5,248 bytes. The packed voxel field is semantic surface data, not a scaled final image. No 320×240 shadow buffer or per-frame heap allocation is used.
3. During `update`, advance the orbital phase. Visit the 80×60 projected voxel cells once (4,800 bounded cells). Check the exact silhouette bit. For an inside cell, sum the precomputed radial terms, clamp to 256 and use the shade LUT; shift the 4bpp world material atlas by longitude, add the small plate/facula adjustment, and store the resulting 4-bit color index. Build the four filament-y arrays from the shared integer sine table and `kUpperLimbY` table. Body diameter remains fixed while longitude and filament anchors move.
4. In `renderSpan`, select `source_y = y - aim_shift` once for the span (`aim_shift=0` for the default). Read the appropriate nibble from `solar_cells[(cell_y*80+cell_x)>>1]`, check the exact silhouette mask to select black outside the globe, map palette indices directly to RGB565, and write every requested native pixel. Reuse the cell's color for the remaining pixels of that 4×4 voxel on the same scanline. This writes the panel's native 320×240 image directly; it performs no whole-image resize or bilinear interpolation.
5. Read the row path mask once and build a local far-before-near list of active paths. Paint the base span while recording silhouette membership in a 10-byte local cell bitmap. For each active path, clip x to its inclusive bounds and read `filament_y` only in that interval. Far-side membership reuses the cached bit for each 4-pixel cell; near-side paths brighten their center and one-pixel halo. The explicit per-span arrays use 14 bytes total (10-byte bitmap + four-entry path list), before scalar spills. A full-width row call does four path-mask tests per row (960/frame); with segmented strips the bound is four tests per `renderSpan` call. Host operation counts and the frozen-baseline parity harness are in `path-work-counts.json` and `native-parity-001/`; neither establishes target timing.

The explicit solar horizon override is a view-aim control because this scene has no terrain horizon: row 88 is neutral and the whole globe/filament image shifts by `requested_row - 88` native pixels. Clamp the shift to ±239; the common row range 32..144 therefore gives shifts of ±56 pixels. Newly uncovered edges are black. `FrameContext.horizon_row=-1` or `setHorizonRow(-1, params)` restores the centered default; a valid `RenderContext.horizon_row` overrides the stored aim for that span and `-1` defers to the scene state. Sampling remains native-resolution with no scaling.

`setHorizonRow(int16_t row, const Parameters& params)` applies the row immediately, using current `params.y` to rebuild filament geometry at the existing phase. It does not increment frame/phase or rebuild the photosphere. Call it only after prior render workers and display transfers have drained; the current app loop provides that serialization point.

```cpp
const int source_y = y - aim_shift; // zero for effective row == -1/default
const uint8_t active = active_path_mask[source_y]; // once per span
uint8_t inside_cell_bits[10] = {}; // populated while painting the base span
paint_base_span_and_record_silhouette(source_y, x, count, dst, inside_cell_bits);
for (path : far_before_near_active_paths(active)) {
  const int left = max(x, filament_x0[path]);
  const int right = min(x + count, filament_x1[path] + 1);
  for (int px = left; px < right; ++px) {
    const bool on_sun = far_side(path) && cached_cell_bit(inside_cell_bits, px >> 2);
    dst[px - x] = overlay_path(path, px, source_y, on_sun, dst[px - x]);
  }
}
```

The production implementation should keep clipping and far-side visibility explicit. If a row worker renders in parallel, `update` must finish first and all `Scene` data must remain immutable until every worker and DMA transfer has drained.

## Qualification gates

- Integrate as an optional scene without changing the normal startup scene or touch mappings.
- Build O2 using the pinned experimental OTA environment; package the app only with the full firmware-input fingerprint.
- Capture `ota_self_test` PASS from the retained serial session and verify `image_state=2` before visual audition.
- Test presets 0–2 at 320×240, HUD off, fixed 240 MHz CPU/40 MHz LCD, matched seed and parameters. Exercise serial and worker/pipeline modes as separate matched pairs.
- Collect at least 300 full-orbit samples per preset after warmup. Every `interval_us` sample must be `<= 50,000` (20 FPS floor), with no repeated frame/hash stall, `qualification_reject=false`, animation advancing, and heap/largest-block values recorded.
- If the goal fails, preserve the full-quality renderer. Keep any lower-quality variants separately named and optional.

At the 20 FPS floor the full-frame period is at most 50 ms. Sending 153,600 bytes of RGB565 at 40 MHz has a 30.72 ms wire-time lower bound, leaving roughly 19.28 ms for work that DMA cannot hide. The 40 MHz CYD must measure the real overlap; host counts cannot establish it.
