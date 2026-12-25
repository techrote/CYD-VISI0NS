## Status: Draft/HOLD

This preserves twelve Stormglass v2c–v2n worlds, independently reusable exact kernels, measured pipeline/worker/batching gains, and a comprehensive rendering/optimisation guide. Normal builds retain32 scenes; gated LMN has39, gated Amber has42. PR #27 is merged. Measured exact changes retain detail, camera, resolution and clocks.

## Current installed image

Mission COM28/MAC `b8:bb:11:82:b2:24`, classic ESP32-D0WD-V3, CPU240/LCD40 MHz, native320×240,4 MiB/no PSRAM.

- Clean source `d37ada07f373afb637caaf85b8f28df4fee2aa23`.
- Full tree `501db7c670e64a313c1cf9c655aed040c8476057d8e8e08def924d14530c6a48`.
- App SHA256 `1abe1bbb7624fb444f15a450f81ab1736612aa851fed24d5bbfb34816bdd735b`.
- BIN803,856 B, linked program803,493 B, static RAM42,876 B.
- Resident install retained first-frame PASS; selected/running `0x190000` VALID.
- AppO3/dependenciesO2,101,376 B arena,20,480 B DMA strips.

Latest nonreset status confirms ready worker p0, step54,266, heap127,276/largest86,004 B, zero input/telemetry losses and unchanged VALID identity. COM28 closed. Endpoint liveness is not uninterrupted endurance.

## Amber: combined comparison and isolated attribution

The [initial report](https://github.com/techrote/CYD-VISI0NS/blob/lab/stormglass-v2ijk-001/experiments/voxel-worlds-003/evidence/amber003-physical-001/PHYSICAL-RESULTS-001.md) retains **48 ABBA cohorts/4,608 timed intervals**, preset0: equal N1/N4 work plus ordinary cap0/30 traces. All48 final native image/state pairs match.

| Variant vs reference | Fixed N1/N4 complete P50 reduction | Ordinary cap0 average FPS |
|---|---:|---:|
| Cache only | −0.09/−0.15% |18.217 vs18.371 reference|
| Cache+math |5.37/5.38%|19.366|
| Cache+math+worker |20.14/21.26%|23.080|

Cache-only regression is preserved. Reference→worker includes math changes. Ordinary endpoints differ and have their own native keys; all measured ordinary drop/clamp deltas are zero. All4,608 intervals pass12 FPS; none24/28.

The [completed same-image follow-up](https://github.com/techrote/CYD-VISI0NS/blob/lab/stormglass-v2ijk-001/experiments/voxel-worlds-003/evidence/amber003-followup-001/README.md) adds **48 cohorts/4,608 intervals** across presets0/1/2,N1/N4:

- Cache→math with compute0: complete P50 **5.38–5.58% lower**.
- Same worker alias compute0→1: **15.46–16.69% lower**.
- All24 repeat pairs improve P50/P95/P99/maximum; all48 final pairs match24 fresh native keys.
- Worker averages22.87–23.00 FPS, peaks23.35–23.69. Every interval passes12 FPS; none28.

Combined Amber scope:96 cohorts/9,216 intervals/**96 cohort-final** native pairs, not native/optical verification of every displayed frame. Candidates add252 B live heap vs reference. Timed heap/largest minima127,276/86,004 B; loop/worker stack high-water4,028/3,452 B remaining. Exact binary, raw UART, analyses, native pixels, install receipts and compiler ELF/map archive are retained. Do not multiply gains across baselines/images.

## Earlier image-specific gains

| Experiment | Physical scope | Result |
|---|---|---|
| Lantern conservative depth | Original LMN image, within60 cohorts/5,760 frames | Update15.557→11.262 ms serial,8.069→5.802 ms worker; complete52.014→48.000 and44.998→42.829 ms |
| Breakwater interleaving | Same original image | Update18.737→9.088 ms, complete55.115→45.786 ms; grouped-four tied |
| Free-peer swap before DMA wait | Separate49c8377 image,24 cohorts/2,304 frames | Complete P50 3.60–7.27% lower across six groups; repeats/tails/native pairs pass |
| Exact catch-up batching | Separate6802 image,72 cohorts/6,912 presents | Four-context complete P50 31.56/53.00/38.65% lower L/M/N; ordinary averages18.74→25.00 /8.55→18.22 /14.25→23.40 FPS |

Batching retains every supplied simulation context, skipping only intermediate projection in proven static-map scenes. Other scenes use sequential fallback. N1 gains are negligible; small tail regressions remain documented. Visibility-only Lantern, ocean split32 and reduced-depth neutral/negative findings remain intact.

## Reusable documentation

- [Guide and retrieval index](https://github.com/techrote/CYD-VISI0NS/blob/lab/stormglass-v2ijk-001/docs/voxel-techniques/README.md): measured wins/losses, resource budgets, evidence levels and adoption.
- [Rendering](https://github.com/techrote/CYD-VISI0NS/blob/lab/stormglass-v2ijk-001/docs/voxel-techniques/RENDERING.md): packed maps, skyline traversal, camera coherence, material detail, framing, ocean/forest/sun/filaments/aurora.
- [Kernels](https://github.com/techrote/CYD-VISI0NS/blob/lab/stormglass-v2ijk-001/docs/voxel-techniques/KERNELS.md): exact domains, signed stepping, fog/shade hoists, partitioning, batching and grain LUT/masks.
- [Pipeline](https://github.com/techrote/CYD-VISI0NS/blob/lab/stormglass-v2ijk-001/docs/voxel-techniques/PIPELINE.md):30.720 ms bus floor, strips, DMA lifetime, byte order, contention, scheduler amplification, telemetry and producer/front ownership.
- [Current board](https://github.com/techrote/CYD-VISI0NS/blob/lab/stormglass-v2ijk-001/docs/CURRENT-STATE.md), [performance ledger](https://github.com/techrote/CYD-VISI0NS/blob/lab/stormglass-v2ijk-001/docs/PERFORMANCE.md) and durable handover identify exact checkpoints.

## Pending experiments and hold

Frozen double-index002 has host lifecycle/native parity and real FreeRTOS compilation evidence. Its separate admission overlay passes67 native frame0 restores/11 fault branches/full target build. **Physical allocation/task admission and displayed async FPS remain pending.** Restoration restarts frame0, without camera-time continuity.

The local32-byte grain LUT/mask candidate passes1,054,392 selector cases/1,560 images/8,220 state checks and Xtensa object compilation. Five-mode text adds8,590 B, object4 B; physical timing pending. Predicate counts are not cycle forecasts.

D37 source workflows pass, including all five Foundation jobs and Amber sanitizer gate. Signed-zero/trailing-decimal telemetry proof undercounts are corrected while old receipts stay frozen; firmware/raw captures are unchanged. Publication commits have separate CI/validation receipts.

Keep **Draft/HOLD** for broader controls/routes, owner motion, LCD GRAM/optical cadence, physical touch and longer endurance. No universal default or production qualification is claimed.
