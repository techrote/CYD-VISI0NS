# Merged native gallery, host-only

Generated from the clean native executable for source commit `4fd4fedf5f84` with `tools/voxel_renaissance_gallery.py`.

The 12 previews cover three presets each for `voxelworld`, `tidelock`, `renaissance` and `expedition`. Six newly added Renaissance/Expedition routes also have native-size animated WebP sequences. Each cohort compared serial and dual-core RGB565 output over 96 timed frames; frame and state hashes matched. This is native-host rendering evidence only. No LCD transfer or CYD panel was involved.

The first native benchmark-harness invocation exposed an oracle mistake: it compared archived renderer state hashes to the current implementation, although the independent test explicitly treats the archived renderer as a pixel oracle only. The harness fix is recorded in the integration source. The incomplete header-only CSVs from that rejected run were discarded; the corrected matched benchmark has its own output directory.
