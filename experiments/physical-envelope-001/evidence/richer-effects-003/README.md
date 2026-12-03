# Richer comparison candidate 003: motion continuity and Pearl Shell

**State:** O2/O3 builds and native checks pass. Ready for guarded physical
qualification after candidate 002 completes its current capture.

The 108-scene lineup and serial controls are preserved. Two renderers change:

- **Aperture Spiral:** retain eleven time bits for its half-speed wave. The
  former ten-bit reset caused a global image jump at default tick 512. The
  independent host comparison reduces adjacent-frame mean absolute RGB8 change
  from 72.30 to 0.65 at that boundary. Sparse cyclic-palette crossings remain;
  this does not claim continuity of every individual pixel/channel.
- **Pearl Shell:** precompute angular warp and light tables once per frame,
  using 3,072 additional bytes of static SRAM. Output is exact against candidate
  002's preserved renderer across the tested parameters, ticks and lookup modes.

No resolution, palette precision, dither or quality reduction is used. All 108
default tick-17 references are retained. Aperture frames after the old wrap
intentionally differ to correct the temporal discontinuity.

| Profile | Image bytes | SHA-256 |
| --- | ---: | --- |
| O2 | 575,440 | `bd8ed8b9ccdcf9445a5df61fb70571bcd6a35522ee7933883f2c82d4dbb49933` |
| O3 | 587,120 | `48ea0189438d637d74298e94431373a84eea3a9257ee1f95f198d171c4178979` |

Static RAM is 52,496 bytes. The exact internal polar table additionally reserves
76,800 bytes at startup when allocation succeeds. Transport remains stream16/
PIPE1 at 40 MHz LCD SPI and 240 MHz CPU.

The source ZIP and image identity pass `tools/richer_package_check.py`.
The authoritative target log is `checks/richer-candidate003-builds.log`; other
build logs retain earlier exploratory and negative results.

See [motion evidence](../../research/RICHER-MOTION-001.md),
[Pearl oracle evidence](../../research/RICHER-PEARL-001.md), and the
[main guide](../../RICHER-EFFECTS-001.md). Physical results remain tied to each
capture's exact image hash; candidate 002 results are not relabelled as 003.
