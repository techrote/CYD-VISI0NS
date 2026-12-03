# PFX specialized-blend physical A/B — 4×2 and 8×4, all blend modes

**Status:** matched physical O3 A/B and baseline recovery complete. The
candidate is equivalent and faster in all eight tested workload/mode pairs;
the retained baseline image is restored and left running `live_pfx`.

## Method

One mission CYD was tested serially on COM28. The guarded application-only
flasher verified MAC `b8:bb:11:82:b2:24` before writing the candidate at
`0x10000`. No other connected specimens or flash regions were touched. Both
images ran on the same classic ESP32 at 240 MHz with an ILI9341 panel and
40 MHz write SPI, at native 320×240 RGB565 resolution. No scaling, overlays,
or quality-reducing options were used.

For both 4 layers × detail 2 and 8 layers × detail 4, all four blend modes were
measured using stream transfer, 16-row chunks, pipeline 1, phase 0, speed 8,
hue 128, and scale Q8 512. Each configuration ran five 120-frame
measurements. Before/after LCD GRAM readbacks were captured at frame tick 17.
The reported interval is the completed render/transfer service interval, not
the LCD's optical scanout refresh.

## Results

P95 complete-frame interval by blend mode; lower is faster. Percent is the
candidate reduction from the baseline interval.

| Layers × detail | Blend mode | Baseline p95 | Candidate p95 | Reduction | RGB565 hash |
|---|---|---:|---:|---:|---|
| 4×2 | Average-sum | 127.808 ms | 98.139 ms | 23.214% | `61665cb1` |
| 4×2 | Product | 109.755 ms | 99.752–99.755 ms | 9.111% | `d047bd56` |
| 4×2 | Absolute difference | 123.937–123.938 ms | 104.266–104.267 ms | 15.872% | `24b1d556` |
| 4×2 | Sign-gated | 109.755 ms | 97.171 ms | 11.466% | `54616bef` |
| 8×4 | Average-sum | 384.432 ms | 277.388 ms | 27.850% | `8d1c1111` |
| 8×4 | Product | 312.222–312.223 ms | 290.600–290.601 ms | 6.922% | `66946086` |
| 8×4 | Absolute difference | 371.540–371.541 ms | 309.300–309.308 ms | 16.751% | `559239db` |
| 8×4 | Sign-gated | 312.222–312.223 ms | 278.998–278.999 ms | 10.641% | `f7202cb0` |

All eight comparisons have exact RGB565 frame-hash matches. The comparison
tool reports all paired before/after GRAM snapshots equal, all heap-integrity
checks passing, and all workloads faster. Across runs, free heap was 236,236
bytes and the largest block was 110,580 bytes. Candidate minimum free heap was
226,380 bytes; baseline minimum was 226,328 bytes. The kernel specialization
does not allocate additional RAM.

After the candidate sweeps, the baseline O3 image was restored using the same
MAC-guarded application-only flow and verified against its retained SHA-256.
A five-repeat 4×2 product recovery cohort reproduced 109.755 ms interval p95
and hash `d047bd56` in every repeat, passed heap integrity in all five, and
ended with firmware state `live_pfx`. Its receipt is in
`baseline-recovery/`; restoration was logged in `flash-restore-baseline-002.log`.

## Provenance and reproduction

| Image | SHA-256 | Embedded source digest |
|---|---|---|
| Baseline O3 | `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb` | `b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a` |
| Candidate O3 | `52994501c944adfd5f9ac0341f64657d43f844b0a660efa29f3df06caf15644e` | `ff769721be5a7bd2e5c350f3f1cccd66e38586874116269ab1afd4cae7dcf2d8` |

Raw machine-readable evidence is in `baseline-4x2-blends/`,
`candidate-4x2-blends/`, `baseline-8x4-blends/`, and
`candidate-8x4-blends/`. Strict comparison summaries are in `compare-4x2/` and
`compare-8x4/`. `flash-candidate-002.log` records the guard, write, and image
verification. The source-level code review and earlier single-mode campaign
are documented in the parent directory.

Reproduce either strict comparison with:

```powershell
python experiments/physical-envelope-001/tools/compare_pfx_special_blend_ab.py `
  --baseline experiments/physical-envelope-001/evidence/retro-pfx-special-blend-001/physical-ab-002/baseline-4x2-blends `
  --candidate experiments/physical-envelope-001/evidence/retro-pfx-special-blend-001/physical-ab-002/candidate-4x2-blends `
  --output experiments/physical-envelope-001/evidence/retro-pfx-special-blend-001/physical-ab-002/compare-4x2
```

Substitute the `8x4` directory names to verify the heavier configuration.
Sweep receipts record each exact command, identity, provenance, parameter
tuple, transfer configuration, raw measurement lines, and snapshots.

## Interpretation and next step

The specialized kernel improves all tested blend modes while preserving
pixel-exact output. The largest measured reduction here is average-sum at
8×4 (27.85%); product remains the least improved high-load mode (6.92%). This
is a computational optimization result, not a claim that the 8×4 workloads
meet 24 or 30 FPS. The board is left on the retained baseline O3 PFX firmware,
with the 4×2 product scene active.
