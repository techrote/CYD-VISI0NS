# Polar Aurora: layered voxel curtains

A host-only study of three independently moving aurora sheets above a low
polar ridge. The main visual structure is made from 2x2 native-pixel cells:
folded curtains have long hanging pleats, translucent overlap, and a little
height shear. Two stepped, parallax ridges ground the view. The sky has no
text, HUD, cockpit, stars, or scaled intermediate image.

## Preview

![Polar Aurora at native 320x240](preview.png)

The 96-frame loop lasts 5.76 seconds at 60 ms per frame. The three curtains
move at different rates, so their transparent overlap changes while the
foreground ridges drift more slowly.

![Polar Aurora motion](motion.gif)

The contact sheet samples six equally spaced native-resolution frames:

![Polar Aurora contact sheet](contact-sheet.png)

## Reproduce

From this directory:

```powershell
python -m pip install -r requirements.txt
python render.py --frames 96 --frame-ms 60
python compare_baseline.py
```

The render command writes `preview.png`, `motion.gif`, and
`contact-sheet.png`. Use `--frames`, `--frame-ms`, or `--outdir` to change
the animation or output location. Each effect frame is rendered directly at
320x240. The contact sheet is a separate review artifact.

`compare_baseline.py` re-renders all 96 frames through both the archived
per-pixel compositor and the optimized tile compositor. It compares both the
indexed aurora buffers and complete output frames byte-for-byte.

## Rendering technique

- Three world-like curtain layers each sample 160 horizontal cells and stack
  2x2 native pixel voxels vertically. Fold phase changes across the curtain
  height to bend long light beams while the top and lower edge undulate in
  world space.
- The layers have separate phase speeds and are composited far-to-near through
  a four-level alpha lookup table. Its 16x16x4 entries select the nearest of
  16 RGB565-quantized colors. Varying the LUT blend keeps the aurora soft
  without a full RGB overlay or a wide palette.
- Every aurora cell is an aligned 2x2 tile. Its four destination indices are
  identical after the aligned background and prior tile passes. The renderer
  performs one blend-table lookup for the tile, then stores the result to all
  four pixels. Four pixel stores remain; only repeated palette lookups are
  removed.
- The ridge uses two independent height profiles with 2x4 native-pixel steps.
  Camera phase affects each ridge at a different parallax rate. The silhouettes
  occlude the lower part of the aurora.
- No 3D volume is stored. Curves and pleats are generated as the frame is
  drawn; this keeps world-state small while making the renderer's per-cell
  computation the tradeoff.

## Lookup optimization and evidence

The preserved renderer performed one blend lookup for each of four pixels in
an active tile. The optimized renderer performs one lookup and replicates its
index to the same four pixels. Across the complete loop:

| Measure | Baseline | Optimized | Change |
|---|---:|---:|---:|
| Active aurora cells | 1,110,132 | 1,110,132 | Identical |
| Blend lookup operations | 4,440,528 | 1,110,132 | 3,330,396 fewer (75%) |
| Blend lookups per active cell | 4 | 1 | 75% fewer |
| Aurora RGB pixel buffers | — | — | All 96 frames byte-identical |
| Complete RGB output frames | — | — | All 96 frames byte-identical |

The mean across the loop is 11,563.875 active tiles and 38,432 ridge pixel
writes per frame. Each active 2x2 tile still writes four output bytes. This
reduces compositing lookup work, not pixel traffic, rendering cell count, or
LCD transfer bytes. These are operation counts from the host implementation,
not cycles or frames per second.

The full candidate-cell bound is 3 layers × 160 columns × 65 vertical sample
cells (maximum 31,200 candidate voxels/frame); the active count excludes cells
below the light threshold. Background initialization touches 76,800 indexed
pixels per frame.

| Item | Representation | Bytes / cost | Status |
|---|---|---:|---|
| Indexed output frame | 320x240, one byte per pixel | 76,800 B | Current representation |
| Palette | 16 RGB565-quantized colors | 48 B | Constant / flash candidate |
| Blend lookup | 16 destination × 16 source × 4 alpha levels | 1,024 B | Constant / flash candidate |
| World voxel map | None; three curve layers and two ridges are procedural | 0 B | Current design |
| Optional packed output | 4-bit indices | 38,400 B | Unimplemented alternative |

The blend optimization relies on aligned equal-valued destination tiles. The
baseline comparison covers the complete indexed aurora and output buffers for
all 96 frames and protects that visual invariant for this exact scene.

A plausible embedded path could keep the 1 KiB blend table and palette in flash
and use the existing 76,800-byte indexed frame, with the rest of the renderer
state kept to fixed-point phases and a few column values. A packed 4bpp frame
could halve the buffer, but nibble read/modify/write and RGB565 expansion
costs need measurement. Full-screen RGB565 transfer still sends 153,600 bytes;
palette depth does not reduce SPI wire traffic.

The high-level host loop uses floating-point sine and cosine calls. A target
port should use fixed-point phase accumulators, the existing sine table, and
small precomputed vertical-envelope values before judging performance. This
prototype has **not** been ported, target-built, flashed, or measured on the
CYD. The arena estimate excludes task stacks, display buffers, driver state,
and other application allocations; it is not a claim that the scene fits the
actual free SRAM.

## Evidence and provenance

- Optimized renderer: `render.py`
- Archived per-pixel baseline: `render_reference_baseline.py`
- Full-frame comparison: `compare_baseline.py`
- Requirements: Pillow 13.0.0 (Python 3.13.16 for this generated set)
- Render command: `python render.py --frames 96 --frame-ms 60`
- Comparison command: `python compare_baseline.py`
- Preview: native 320x240 PNG; 15 distinct RGB colors
- Animation: 96 frames, 320x240, 60 ms/frame; 15 distinct RGB colors
- Contact sheet: 960x480 review image sampled from frames 0, 16, 32, 48, 64,
  and 80
- Comparison result: 96/96 indexed aurora buffers and complete RGB frames
  byte-identical; 1,110,132 active cells; 4,440,528 to 1,110,132 blend lookups

SHA-256:

| Artifact | SHA-256 |
|---|---|
| `render.py` | `175FDF63226F81928A16E91FD4300B432990738BB0EAC628A5DEB650E0783C62` |
| `render_reference_baseline.py` | `6FE9EFD60785029AA10CA3CE240225DB4791E2E988BAA079584E8343FC19BFBD` |
| `compare_baseline.py` | `8A671ED8BA020C1A904B96210223B74E5563D68D9E8DBEE2C1C96C3BDBF8881E` |
| `preview.png` | `6F8857D0ACBC9ACDB847AFE4D20D7C3F1D1964B73589A17F0CBD599E72027101` |
| `motion.gif` | `2B2427AB999020C4B7946B1AD0E952A30BD1C13A8EA5A14791BC7845AD2C37F5` |
| `contact-sheet.png` | `5D8A9629E435D8477598E0754829C1CC82C607C86885B08C4817EF70E2956254` |

`render.py` and `compare_baseline.py` pass Python bytecode compilation. The
generated dimensions, frame count, duration and color count were checked with
Pillow. No target performance result is claimed.
