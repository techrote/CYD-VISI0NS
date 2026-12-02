# Retro HQ candidate 001: HQ30 + HQ16 effect packs

Ready to flash. It has not run on hardware. The design notes, the per-effect
table, budgets and the full qualification sequence are in
[HQ-EFFECTS-001.md](../../HQ-EFFECTS-001.md).

| Item | Value |
| --- | --- |
| Scenes | 188: catalog 0–139, `hq30-*` 140–163 (30 fps), `hq16-*` 164–187 (16 fps) |
| Source digest | `500e5a925a7bf1c5787c004d538a5e3a04e13b154ca15be1dbee691ffc8f678c` (embedded in both images) |
| O3 image | `firmware-o3.bin`, 574,352 B, SHA-256 `03717e2a00726a5b06bcbf05d688de85ed92150fc6a4e118274ed057e8fc5cd6`, MD5 `034eb590f43202ef2ec221237488a195` |
| O2 image | `firmware-o2.bin`, 566,544 B, SHA-256 `a91ec017958bd04488e1d1caeef28567ec87c25171ef399d9ae8f621ae898630`, MD5 `30257e2701f29b9c315ae5f979cbf003` |
| Static RAM | 35,928 B |
| Default transport | `legacy` / rows 4 / pipe 0. Run HQ30 with `XFER stream`, `ROWS 16`, `PIPE 1`. |

Contents:

- `previews/`: native tick-17 PNG for each HQ effect, plus two contact sheets.
- `host-reference-tick17.csv`: FNV-32 frame hashes and checker verdicts.
- `host-tile-cost.txt`: x86 cost per 4-row tile.
- `source-snapshot.zip` and `build-manifest.json`: exact build inputs.

The host 188-scene checker passes at O2 and O3 under ASan/UBSan.
