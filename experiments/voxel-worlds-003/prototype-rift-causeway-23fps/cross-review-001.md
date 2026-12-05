# Cross-review 001: Solar Flux and Canopy Voxel

Read-only review of the isolated Solar Flux and Canopy Voxel C++ scenes,
their target tables, prototypes, visual evidence and qualification statements.
No source, hardware or COM changes were made. The additional Rift note reflects
the current camera revision (horizon 72, maximum depth 96).

## Findings

### Solar Flux

- **Source-level LX6/C++17 fit is good; target build remains pending.** The
  scene uses ordinary integer/fixed-point arithmetic, small per-frame float
  parameter conversions, `std::fill`/`memset`, and the shared integer sine
  table. There are no S3-only vector operations, large stack arrays, or
  per-frame allocations. The `State` layout has an exact `sizeof` assertion:
  5,232 bytes inside the advertised 6,144-byte arena allowance. The scene
  object itself is only a vptr and state pointer on the 32-bit target ABI.
  The checked-in Solar provenance says no target image was built.
- **The indexed tables are bounded and sized correctly.** The 4bpp material
  atlas is 2,048 bytes for 4,096 cells; the 80×60 silhouette mask is 600 bytes;
  `kRadiusXQ[80]`, `kRadiusYQ[60]`, `kRadialBand[257]` and
  `kUpperLimbY[320]` cover their access ranges. The radial terms can individually
  exceed 256 (observed maxima 547 and 508); the renderer sums them in `unsigned`
  then clamps to 256 before indexing the 257-entry LUT. Palette indices are
  clamped to 0–15. Filament endpoints clamp to 0–319 and the nonzero span guard
  makes Q16 interpolation division safe. The independent silhouette and
  radial checks are recorded in the host test/provenance.
- **Flash accounting is a payload subtotal, not the full scene footprint.**
  The documented 3,673-byte generated lookup payload sums correctly. It omits
  the `kFilaments` geometry table: `FilamentDef` has 10-byte target layout and
  12 entries, adding 120 bytes of read-only data, plus `SceneInfo` strings,
  metadata, code and linker alignment. Describe 3,673 bytes as generated lookup
  tables; the explicit arrays plus path definitions are at least 3,793 bytes.
  The scene has no large local arrays; exact Xtensa stack-frame sizes and linked
  flash usage are not supplied.
- **Visual composition matches the requested scene.** The host atlas has a
  large centered convex globe, starless black surround, and four animated
  filaments, with far-side loops disappearing at the silhouette. The body stays
  centered and constant in size. The restrained palette differences preserve
  a coherent solar identity across presets.
- **One hash manifest is stale.** All 22 paths in `provenance.json` match their
  recorded SHA-256 values. In contrast, none of the 17 entries in the adjacent
  `SHA256SUMS.txt` matches the current artifact at its listed relative path.
  Treat that file as an old checksum set or regenerate it before using it for
  provenance; the JSON manifest is the current matching record.
- **The 20 FPS statement is correctly unqualified.** README, work-count JSON
  and provenance all say the 50,000 µs every-sample gate is unmeasured and that
  there is no target build or physical result. The 4,800 candidate-cell and
  path work counts are host operation counts only. A useful no-quality-loss
  optimization to profile if needed is to build a compact active-path list per
  scanline instead of checking all four path slots for each output pixel.

### Canopy Voxel

- **The target code stays within generic classic-ESP32 capabilities.** Its
  raster, map and sprite work is integer/Q-format with the shared LX6 sine
  table. Float use is confined to the two clamped external parameter values;
  there are no S3 SIMD intrinsics, dynamic containers or per-frame heap
  allocations. `source-provenance.json` records an Xtensa C++17 syntax-only
  pass, but this is not a linked target build or an FPS measurement.
- **The arena and bounded work match the source.** The three arena arrays total
  exactly 101,376 bytes and `init` checks that allocation. The target march is
  35 samples per column (depth 2 through 36), or 11,200 map samples/frame.
  Tree construction is capped at 108 anchors; the selected sprite tiers cap at
  4/7/11/12 (34 total). Host evidence reports up to 2,042 row-run visits and
  45,710 sprite pixel writes per frame. Terrain projection writes disjoint
  columns when a `ComputeExecutor` is supplied; tree overlays run afterward.
- **The `evidence-native-010` sprite tables are internally valid.** Its
  manifest verifies all 14 evidence files. The 8,200-byte 2bpp pixel payload,
  1,138 three-byte row descriptors, all 16 sprite offsets/strides/dimensions,
  and every descriptor's row and x-span are within bounds and agree with the
  checked-in C++ asset arrays. The documented sprite subtotal is 11,614 bytes.
  It excludes the 16 `Sprite` descriptors (about 160 bytes on Xtensa), the
  198-byte RGB source palettes, strings/metadata and code. The source also
  carries a 344-byte runtime RGB565 table in its scene object.
- **Heap-object and stack totals still need target measurement.** The arena
  does not include the fixed object arrays: 108 `Tree`s, 48 tier candidates,
  34 visible-tree records, the 172-entry color table, and route state. Their
  32-bit Xtensa layout is approximately 2,052 bytes including the vptr and
  pointers; that is a source-layout estimate, not a compiler-reported
  `sizeof`. No large local stack arrays or recursion are visible. Root should
  record target `sizeof(CanopyVoxel)`, internal free heap, largest block and
  compiler stack-frame usage in the unified build.
- **There is a source-to-evidence fingerprint gap.** The `evidence-native-010`
  assets and their own SHA manifest verify, but the source hashes in
  `source-provenance.json` no longer match the current working tree:
  `canopy_voxel.cpp` is `0f24dd1d…180739eb` now vs `d4ecf736…0fee934b`
  recorded; `render_canopy_voxel.py` is `48ab1f3c…61190dba` now vs
  `290aabbb…f4e429a2` recorded. Other listed sources and the evidence manifest
  still match. The host images may still be visually representative, but the
  current source has not been proven to generate this exact evidence. Refresh
  the host evidence/provenance for the current source and repeat the syntax
  check against its new fingerprint. The old syntax-pass statement must not be
  treated as verification of edited source until that is done.
- **The host composition is effective, with an intentional depth tradeoff.**
  The creek remains legible between stepped banks; varied world-locked tree
  sprites add scale and parallax without runtime scaling. Since the tree layer
  is painted after the terrain without a per-pixel terrain depth buffer, far
  tree spans can overlay foreground ground; the README describes this as
  limited ground occlusion. The host audition looks coherent, but LCD review
  should check tree feet and foreground-bank overlap.
- **The 20 FPS target is correctly unqualified.** README, provenance and
  `evidence-native-010/work-counts.json` identify the strict <=50,000 µs gate as
  not measured and reserve physical qualification for root. The evidence is
  fixed-point host imagery/work counts, not target timing.

## Rift Causeway camera direction

The current Rift candidate already moves meaningfully in the requested
direction: horizon row 72 (from 96) and depth 96 cells (from 128) reveal more
near ground and cut the ray-sample ceiling by 25% to 15,360/frame. I would keep
this as the comparison baseline rather than push its default further before
LCD audition. If a stronger isometric/close-ground read is wanted, a separately
named H64/depth80 A/B is reasonable: it would move the horizon up eight more
pixels and reduce the sample ceiling to 12,800 (16.7% below current), while
losing some distant rib/gate context and increasing the risk of a compressed,
repeating canyon. Neither projection-work reduction predicts a measured
inter-present improvement; foreground fill and LCD transfer still need the
strict every-sample <=50,000 µs physical gate.

## Qualification boundary

These are source, table, host-evidence and visual-review findings only. Solar
Flux has no target image; Canopy has only the recorded syntax-only check for its
older source fingerprint. Neither 20 FPS target is qualified. Keep both
candidate claims explicitly gated on a unified classic ESP32 build, recorded
arena/object/heap/stack accounting, and every post-warmup inter-present sample
at or below 50,000 µs in each preset.
