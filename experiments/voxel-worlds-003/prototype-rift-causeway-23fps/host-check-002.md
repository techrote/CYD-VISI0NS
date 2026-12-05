# Rift Causeway camera revision 002 — host route check

- Native viewport: 320×240.
- Camera horizon: row 72 (previously row 96).
- Ray depth: 96 world cells (previously 128), sampled every 2 cells.
- Maximum host ray samples: 48 per column; total bound 15,360 samples per frame.
- Host renderer: `render.py`, Pillow; work counts are operation counts, not ESP32 timings.
- Two independent 36-frame runs: `generated-v3/` and `generated-v3-repeat/`.

The JSON comparison checked all 108 per-frame RGB hashes and map-sample counts. Both runs match exactly, and every preset has 36 unique frame hashes.

| Preset | Maximum map samples/frame | Maximum estimated terrain overdraw writes/frame |
|---|---:|---:|
| Amber Rift | 5,630 | 74,211 |
| Blue Glass Rift | 6,353 | 73,631 |
| Cinder Crown | 6,081 | 73,826 |

The counters exclude sky and arch work. They do not establish a target frame rate.
