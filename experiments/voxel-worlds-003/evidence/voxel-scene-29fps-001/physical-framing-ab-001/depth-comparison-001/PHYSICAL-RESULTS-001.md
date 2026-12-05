# Saltglass physical draw-depth comparison

Mission board MAC: `b8:bb:11:82:b2:24`. All candidates are O2 app-only images at 240/40/40 MHz (CPU/flash/LCD), 320×240, no PSRAM, same source-tree fingerprint `ecb014ae275ebe0176319b0b60b49b5ff912b29eabf603a41d056f028416d23f`.

Each candidate was installed in turn and measured on the CYD: Saltglass preset 0, x=0.5, eye-height y=1.0, automatic horizon, stream transport, 16-row pipeline, parallel rendering and computation enabled; six 96-frame cohorts per image; 576 full-frame samples per depth.

| Max depth | App SHA-256 | Projection visits/frame (bound) | Visit reduction vs72 | Median ms | p95 ms | Max ms | Raster median ms | Present median ms | 12 FPS all samples | 20 FPS all samples |
|---:|---|---:|---:|---:|---:|---:|---:|---:|---|---|
| 48 | `73e1e33bb875…` | 7,680 | 33.3% | 37.010 | 37.175 | 37.190 | 3.774 | 33.727 | PASS | PASS |
| 56 | `3b8531d42062…` | 8,960 | 22.2% | 37.001 | 37.177 | 37.229 | 3.809 | 33.735 | PASS | PASS |
| 72 | `bd241542e986…` | 11,520 | 0.0% | 37.000 | 37.019 | 37.049 | 3.845 | 33.869 | PASS | PASS |

All 1,728 benchmark samples transferred all 76,800 pixels, used one fixed step per frame, had zero telemetry loss and produced stable per-candidate software frame/state hashes. Exact binary/source/UART hashes are in `analysis.json`.

## Finding

Depth 56 reduces the source-level projection-visit bound by 22.2%, and depth 48 by 33.3%. The physical frame interval stays around 37 ms at each setting. This is not a useful FPS gain on the complete LCD path; it is optional render-work headroom that could be traded for richer geometry only if the changed far-field appearance is acceptable. Keep depth 72 as the quality default. Host previews and their pixel-difference counts are in `../native-framing-audition-003/`; those are not LCD readbacks.

## Evidence paths

- `../depth48-benchmark-001/` — six-cohort physical capture, raw UART and JSON.
- `../depth56-benchmark-001/` — six-cohort physical capture, raw UART and JSON.
- `../depth72-benchmark-001/` — full-quality current-image repeat, six cohorts.
- `../depth48-install-001/`, `../depth56-install-001/`, `../depth72-install-001/` — read-only MAC/tree/OTA slot/VALID post-install evidence.
- `../candidates/depth-48/`, `../candidates/depth-56/`, `../candidates/depth-72/` — exact nested app-only packages/manifests.

Reproduce with:

```powershell
python experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/analyze_physical_depth_sweep.py
```

No COM ports other than the mission CYD COM28 were touched. COM16 and COM27 remained untouched.
