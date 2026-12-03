# Retro HQ candidate 002: adds 24 HQ32 effects

Ready to flash. It has not run on hardware. The design notes, budgets, the
per-effect table and the qualification sequence are in
[HQ-EFFECTS-002.md](../../HQ-EFFECTS-002.md). The HQ30/HQ16 sets are described
in [HQ-EFFECTS-001.md](../../HQ-EFFECTS-001.md).

| Item | Value |
| --- | --- |
| Scenes | 212: catalog 0–139, `hq30-*` 140–163, `hq16-*` 164–187, `hq32-*` 188–211 |
| Source digest | `0937e48fe7d667d605693f73137ff87b68ddb36bc99933cb61e3bb4105f6ed0b` (embedded in both images) |
| O3 image | `firmware-o3.bin`, 589,296 B, SHA-256 `3d59cc11cb550a4f452d018133c9a82ef4b025bdd0becde8219d19368eb56300`, MD5 `68405338050ed62a37248b50162d9f4c` |
| O2 image | `firmware-o2.bin`, 580,992 B, SHA-256 `d3406f12442f4e3eaabfd483d1a5891b2f69e8f9e89317906c39ddee98138738`, MD5 `c244042e8b78bc4e7d71ee9732b58ee5` |
| Static RAM | 40,928 B |
| Run with | `XFER stream`, `ROWS 16`, `PIPE 1` (the firmware default is legacy/4/0) |

The host 212-scene checker passes at O2 and O3 under ASan/UBSan.
