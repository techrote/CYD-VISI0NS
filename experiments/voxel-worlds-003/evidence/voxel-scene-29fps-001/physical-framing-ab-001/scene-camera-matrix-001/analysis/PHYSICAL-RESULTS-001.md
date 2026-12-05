# Physical voxel-scene camera sweep

- Firmware SHA-256: `bd241542e986a061536fc5541a446bdfeb090b0f6ff38f8967ca34423039987c`
- Source tree SHA-256: `ecb014ae275ebe0176319b0b60b49b5ff912b29eabf603a41d056f028416d23f`
- Source-run UART/result hashes are listed in `analysis/analysis.json`.
- Scope: 99 cohorts, 9,504 timed frames, 320×240 full-frame transfer.
- Acceptance metric: every sample interval ≤83,333 µs (12 FPS floor).
- All cohorts were serial-isolated; every frame used one fixed simulation step, and no telemetry drops were observed.
- Horizon overrides (auto/42/32) changed the software frame hash in all 33/33 tested scene/preset/param-Y groups.
- Exploratory frame hashes show distinct low/high `param_y` output in 42/45 scene/preset/horizon groups; Canopy preset 1 is the exception. `param_y` semantics vary by scene.

| Scene | Preset | param Y | Horizon row | Cohorts | Median ms | p95 ms | Max ms | Median FPS | 12 FPS all samples |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| canopy | 0 | 0.00 | auto | 1 | 41.944 | 42.385 | 42.800 | 23.84 | PASS |
| canopy | 0 | 0.00 | 32 | 1 | 41.952 | 42.350 | 42.801 | 23.84 | PASS |
| canopy | 0 | 0.00 | 42 | 1 | 41.946 | 42.380 | 42.778 | 23.84 | PASS |
| canopy | 0 | 1.00 | auto | 1 | 41.965 | 42.279 | 42.760 | 23.83 | PASS |
| canopy | 0 | 1.00 | 32 | 1 | 41.998 | 42.324 | 42.794 | 23.81 | PASS |
| canopy | 0 | 1.00 | 42 | 1 | 41.992 | 42.376 | 43.139 | 23.81 | PASS |
| canopy | 1 | 0.00 | auto | 1 | 41.374 | 42.170 | 42.419 | 24.17 | PASS |
| canopy | 1 | 0.00 | 32 | 1 | 41.317 | 42.185 | 42.354 | 24.20 | PASS |
| canopy | 1 | 0.00 | 42 | 1 | 41.515 | 42.196 | 42.407 | 24.09 | PASS |
| canopy | 1 | 1.00 | auto | 1 | 41.773 | 42.227 | 42.443 | 23.94 | PASS |
| canopy | 1 | 1.00 | 32 | 1 | 41.622 | 42.213 | 42.441 | 24.03 | PASS |
| canopy | 1 | 1.00 | 42 | 1 | 41.788 | 42.218 | 42.436 | 23.93 | PASS |
| canopy | 2 | 0.00 | auto | 1 | 42.000 | 42.965 | 43.049 | 23.81 | PASS |
| canopy | 2 | 0.00 | 32 | 1 | 42.045 | 43.017 | 43.209 | 23.78 | PASS |
| canopy | 2 | 0.00 | 42 | 1 | 42.029 | 43.000 | 43.168 | 23.79 | PASS |
| canopy | 2 | 1.00 | auto | 1 | 42.041 | 42.993 | 43.075 | 23.79 | PASS |
| canopy | 2 | 1.00 | 32 | 1 | 42.082 | 43.052 | 43.242 | 23.76 | PASS |
| canopy | 2 | 1.00 | 42 | 1 | 42.071 | 43.043 | 43.271 | 23.77 | PASS |
| riftvoxel | 0 | 0.00 | auto | 1 | 38.041 | 38.131 | 38.214 | 26.29 | PASS |
| riftvoxel | 0 | 0.00 | 32 | 1 | 37.000 | 37.984 | 38.125 | 27.03 | PASS |
| riftvoxel | 0 | 0.00 | 42 | 1 | 37.031 | 38.112 | 38.145 | 27.00 | PASS |
| riftvoxel | 0 | 1.00 | auto | 1 | 38.008 | 38.460 | 39.093 | 26.31 | PASS |
| riftvoxel | 0 | 1.00 | 32 | 1 | 38.025 | 38.110 | 38.126 | 26.30 | PASS |
| riftvoxel | 0 | 1.00 | 42 | 1 | 38.004 | 38.091 | 38.119 | 26.31 | PASS |
| riftvoxel | 1 | 0.00 | auto | 1 | 38.047 | 38.121 | 38.135 | 26.28 | PASS |
| riftvoxel | 1 | 0.00 | 32 | 1 | 37.020 | 38.100 | 38.128 | 27.01 | PASS |
| riftvoxel | 1 | 0.00 | 42 | 1 | 37.993 | 38.106 | 38.170 | 26.32 | PASS |
| riftvoxel | 1 | 1.00 | auto | 1 | 38.005 | 38.919 | 39.051 | 26.31 | PASS |
| riftvoxel | 1 | 1.00 | 32 | 1 | 38.006 | 38.104 | 38.121 | 26.31 | PASS |
| riftvoxel | 1 | 1.00 | 42 | 1 | 38.001 | 38.062 | 38.111 | 26.32 | PASS |
| riftvoxel | 2 | 0.00 | auto | 1 | 38.042 | 38.129 | 38.189 | 26.29 | PASS |
| riftvoxel | 2 | 0.00 | 32 | 1 | 37.000 | 38.036 | 38.187 | 27.03 | PASS |
| riftvoxel | 2 | 0.00 | 42 | 1 | 37.018 | 38.088 | 38.169 | 27.01 | PASS |
| riftvoxel | 2 | 1.00 | auto | 1 | 38.009 | 38.092 | 39.034 | 26.31 | PASS |
| riftvoxel | 2 | 1.00 | 32 | 1 | 38.020 | 38.109 | 38.164 | 26.30 | PASS |
| riftvoxel | 2 | 1.00 | 42 | 1 | 38.007 | 38.104 | 38.132 | 26.31 | PASS |
| saltglass | 0 | 0.00 | auto | 1 | 37.000 | 37.027 | 37.043 | 27.03 | PASS |
| saltglass | 0 | 0.00 | 32 | 1 | 37.000 | 37.025 | 38.071 | 27.03 | PASS |
| saltglass | 0 | 0.00 | 42 | 1 | 37.000 | 37.025 | 37.040 | 27.03 | PASS |
| saltglass | 0 | 1.00 | auto | 1 | 37.000 | 37.020 | 37.050 | 27.03 | PASS |
| saltglass | 0 | 1.00 | 32 | 1 | 36.999 | 37.021 | 38.097 | 27.03 | PASS |
| saltglass | 0 | 1.00 | 42 | 1 | 37.001 | 37.014 | 38.094 | 27.03 | PASS |
| saltglass | 1 | 0.00 | auto | 1 | 37.000 | 37.021 | 37.036 | 27.03 | PASS |
| saltglass | 1 | 0.00 | 32 | 1 | 37.000 | 37.013 | 37.071 | 27.03 | PASS |
| saltglass | 1 | 0.00 | 42 | 1 | 37.000 | 37.018 | 37.030 | 27.03 | PASS |
| saltglass | 1 | 1.00 | auto | 1 | 37.000 | 37.020 | 37.051 | 27.03 | PASS |
| saltglass | 1 | 1.00 | 32 | 1 | 37.000 | 38.077 | 38.108 | 27.03 | PASS |
| saltglass | 1 | 1.00 | 42 | 1 | 37.000 | 37.023 | 38.100 | 27.03 | PASS |
| saltglass | 2 | 0.00 | auto | 1 | 37.000 | 37.023 | 37.107 | 27.03 | PASS |
| saltglass | 2 | 0.00 | 32 | 1 | 36.998 | 37.042 | 37.109 | 27.03 | PASS |
| saltglass | 2 | 0.00 | 42 | 1 | 36.998 | 37.054 | 37.093 | 27.03 | PASS |
| saltglass | 2 | 1.00 | auto | 1 | 36.999 | 37.024 | 37.058 | 27.03 | PASS |
| saltglass | 2 | 1.00 | 32 | 1 | 37.004 | 38.083 | 38.084 | 27.02 | PASS |
| saltglass | 2 | 1.00 | 42 | 1 | 37.000 | 37.045 | 38.084 | 27.03 | PASS |
| solarflux | 0 | 0.50 | auto | 1 | 36.998 | 37.005 | 37.095 | 27.03 | PASS |
| solarflux | 0 | 0.50 | 32 | 1 | 38.006 | 38.144 | 38.147 | 26.31 | PASS |
| solarflux | 0 | 0.50 | 42 | 1 | 38.009 | 38.133 | 38.143 | 26.31 | PASS |
| solarflux | 1 | 0.50 | auto | 1 | 37.000 | 37.004 | 37.113 | 27.03 | PASS |
| solarflux | 1 | 0.50 | 32 | 1 | 38.007 | 38.134 | 38.143 | 26.31 | PASS |
| solarflux | 1 | 0.50 | 42 | 1 | 38.008 | 38.153 | 38.157 | 26.31 | PASS |
| solarflux | 2 | 0.50 | auto | 1 | 36.999 | 37.004 | 37.137 | 27.03 | PASS |
| solarflux | 2 | 0.50 | 32 | 1 | 38.006 | 38.136 | 38.251 | 26.31 | PASS |
| solarflux | 2 | 0.50 | 42 | 1 | 38.006 | 38.126 | 38.249 | 26.31 | PASS |
| tidelock | 0 | 0.00 | auto | 1 | 50.046 | 51.984 | 52.106 | 19.98 | PASS |
| tidelock | 0 | 0.00 | 32 | 1 | 49.005 | 50.012 | 50.086 | 20.41 | PASS |
| tidelock | 0 | 0.00 | 42 | 1 | 49.927 | 50.116 | 50.252 | 20.03 | PASS |
| tidelock | 0 | 1.00 | auto | 1 | 51.999 | 52.077 | 53.081 | 19.23 | PASS |
| tidelock | 0 | 1.00 | 32 | 1 | 51.993 | 52.078 | 52.974 | 19.23 | PASS |
| tidelock | 0 | 1.00 | 42 | 1 | 51.995 | 52.070 | 52.994 | 19.23 | PASS |
| tidelock | 1 | 0.00 | auto | 1 | 49.023 | 50.073 | 50.138 | 20.40 | PASS |
| tidelock | 1 | 0.00 | 32 | 1 | 48.000 | 48.087 | 48.102 | 20.83 | PASS |
| tidelock | 1 | 0.00 | 42 | 1 | 48.034 | 49.056 | 49.080 | 20.82 | PASS |
| tidelock | 1 | 1.00 | auto | 1 | 50.974 | 51.042 | 51.073 | 19.62 | PASS |
| tidelock | 1 | 1.00 | 32 | 1 | 50.016 | 51.012 | 51.036 | 19.99 | PASS |
| tidelock | 1 | 1.00 | 42 | 1 | 50.016 | 51.045 | 51.097 | 19.99 | PASS |
| tidelock | 2 | 0.00 | auto | 1 | 50.951 | 52.052 | 52.189 | 19.63 | PASS |
| tidelock | 2 | 0.00 | 32 | 1 | 49.015 | 50.021 | 50.097 | 20.40 | PASS |
| tidelock | 2 | 0.00 | 42 | 1 | 49.973 | 50.099 | 50.181 | 20.01 | PASS |
| tidelock | 2 | 1.00 | auto | 1 | 52.999 | 53.064 | 53.124 | 18.87 | PASS |
| tidelock | 2 | 1.00 | 32 | 1 | 52.993 | 53.065 | 53.112 | 18.87 | PASS |
| tidelock | 2 | 1.00 | 42 | 1 | 53.002 | 53.079 | 53.135 | 18.87 | PASS |
| voxelworld | 0 | 0.00 | auto | 1 | 46.001 | 46.075 | 46.118 | 21.74 | PASS |
| voxelworld | 0 | 0.00 | 32 | 1 | 46.000 | 46.092 | 46.115 | 21.74 | PASS |
| voxelworld | 0 | 0.00 | 42 | 1 | 46.000 | 46.083 | 46.129 | 21.74 | PASS |
| voxelworld | 0 | 1.00 | auto | 1 | 47.002 | 47.035 | 47.101 | 21.28 | PASS |
| voxelworld | 0 | 1.00 | 32 | 1 | 46.002 | 46.026 | 46.050 | 21.74 | PASS |
| voxelworld | 0 | 1.00 | 42 | 1 | 46.985 | 47.026 | 47.046 | 21.28 | PASS |
| voxelworld | 1 | 0.00 | auto | 1 | 49.011 | 50.008 | 50.253 | 20.40 | PASS |
| voxelworld | 1 | 0.00 | 32 | 1 | 47.009 | 48.007 | 48.304 | 21.27 | PASS |
| voxelworld | 1 | 0.00 | 42 | 1 | 48.000 | 49.062 | 49.241 | 20.83 | PASS |
| voxelworld | 1 | 1.00 | auto | 1 | 55.000 | 55.994 | 56.059 | 18.18 | PASS |
| voxelworld | 1 | 1.00 | 32 | 1 | 54.000 | 54.035 | 54.073 | 18.52 | PASS |
| voxelworld | 1 | 1.00 | 42 | 1 | 55.000 | 55.040 | 55.054 | 18.18 | PASS |
| voxelworld | 2 | 0.00 | auto | 1 | 45.004 | 45.094 | 45.154 | 22.22 | PASS |
| voxelworld | 2 | 0.00 | 32 | 1 | 44.001 | 44.109 | 44.145 | 22.73 | PASS |
| voxelworld | 2 | 0.00 | 42 | 1 | 43.996 | 44.071 | 44.113 | 22.73 | PASS |
| voxelworld | 2 | 1.00 | auto | 1 | 47.099 | 48.076 | 48.108 | 21.23 | PASS |
| voxelworld | 2 | 1.00 | 32 | 1 | 45.998 | 46.133 | 46.185 | 21.74 | PASS |
| voxelworld | 2 | 1.00 | 42 | 1 | 46.012 | 47.000 | 47.060 | 21.73 | PASS |

Pooled result: median 41.751 ms, p95 52.974 ms, maximum 56.059 ms; 12 FPS all-sample gate PASS.

## Limits

These measurements are physical UART benchmark results, not photographs or LCD GRAM readback. Software frame hashes identify the rendered buffer. A single 96-frame cohort per configuration is an exploratory comparison; repeat promising camera settings before qualification. `param_y` means camera eye height on terrain worlds, canopy density on Canopy and flare lift on Solar Flux, so comparisons must be interpreted within each scene.

Reproduce with:

```powershell
python experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/analyze_scene_camera_matrix.py
```
