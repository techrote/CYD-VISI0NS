# Compact / phase-table physical comparison

Compact recovery, 23 December 2026: the report, analysis, campaign journal and
paired CSV were supplied for review. Raw streams, source capsules, native pixels,
and replay tools remain on Main; no independent raw replay was performed here.
The outcomes below are the donor's recorded hardware results, not a new run.

**Status: physically complete, raw-audited, final A6 verified.** On 2026-12-09, the mission CYD at COM28 ran compact B → phase C → phase C → compact B. Each candidate image was returned to the clean A6 firmware before the next leg. The completed journal says `COMPLETE_A6_VALID`; its final board probe confirms the mission MAC, App0 at `0x10000`, and `VALID` state.

## Acceptance and repeatability

| Measure | Result |
| --- | ---: |
| Exact candidate installs / verified A6 returns | 4 / 4 |
| Timed samples | 2,304 across 24 cohorts |
| Samples over the 100 ms / 10 FPS hard limit | **0** |
| Cohort medians at or under 83.333 ms / 12 FPS aim | **24 / 24** |
| Fixed-four native frame/state endpoints | 6 / 6 exact |
| Ordinary-trace native frame/state endpoints | 6 / 6 exact |
| Tagged status-probe transcripts independently replayed | **12 / 12** |

The interval metrics are firmware software-present timings, not optical LCD scanout measurements. The candidate is pixel and state exact, but no LCD GRAM readback or separate human visual review was performed in this comparison.

## Paired performance

The B column averages the two compact installs (`b1`, `b2`); C averages the two phase-table installs (`c1`, `c2`). Each workload/scene has 96 timed intervals per install. “p50 change” uses the mean of the two installed cohort medians. Positive percentages mean the phase image was faster.

| Workload | Scene | B → C frame p50 (ms) | B → C simulation p50 (ms) | Frame p50 change | Worst interval B → C (ms) |
| --- | --- | ---: | ---: | ---: | ---: |
| Fixed4 | Spectral Dunes | 51.001 → 50.004 | 16.287 → 16.013 | +1.95% | 51.108 → 51.050 |
| Fixed4 | Crystal Floodlands | 50.002 → 50.000 | 15.869 → 15.719 | +0.004% | 51.075 → 50.313 |
| Fixed4 | Lumenopolis control | 40.193 → 40.767 | 7.147 → 7.375 | −1.43% | 42.190 → 42.182 |
| Ordinary trace | Spectral Dunes | 50.999 → 50.001 | 16.283 → 15.977 | +1.96% | 51.038 → 50.215 |
| Ordinary trace | Crystal Floodlands | 50.006 → 49.999 | 16.018 → 15.869 | +0.013% | 51.077 → 51.072 |
| Ordinary trace | Lumenopolis control | 40.906 → 40.941 | 7.633 → 7.872 | −0.084% | 42.135 → 42.152 |

The exact lookup saves about 1 ms per displayed frame on Spectral Dunes in both workloads. The simulation portion improves by 1.69–1.88% there and 0.93–0.95% on Crystal Floodlands. Crystal's full-frame median is already pinned close to a 50 ms timing quantum, so its faster simulation does not visibly lower the complete-frame p50 in this timing path. Lumenopolis does not use either phase table. It is the layout control: its fixed-four timing regresses by 0.575 ms at p50 (and 3.19% in simulation), while ordinary playback is 0.035 ms slower. This deterministic fixed-work control regression merits a code-layout follow-up before unconditional promotion.

### Memory and flash

| Resource | Compact B | Phase C | Change |
| --- | ---: | ---: | ---: |
| Application image | 975,888 B | 976,048 B | +160 B |
| Static RAM | 42,876 B | 42,876 B | 0 |
| Worlds scene arena | 101,376 B | 101,376 B | 0 |
| Per-sample free heap | 127,284–127,288 B | 127,284–127,288 B | 0 |
| Minimum sampled largest free block | 86,004 B | 86,004 B | 0 |
| Lifetime minimum free heap | 121,544 B | 121,544 B | 0 |
| Reported `loop_stack_hwm_bytes` | 4,028–4,060 B | 4,028–4,060 B | no observed reduction |
| Reported `worker_stack_hwm_bytes` | 3,452 B | 3,452 B | 0 |

The two read-only phase maps occupy 192 B in flash-mapped data. Compiler analysis reports a 16 B increase in the `riftTangent` frame; the run-time stack readings above do not show lower remaining loop stack. Other task stack and timing details are retained in the packet's target resource report (`../worlds-compact-phase-target-001/target-resources.json`, retained on Main; not included).

## Firmware and tool provenance

| Arm | Image SHA-256 | Full source tree SHA-256 | Manifest SHA-256 |
| --- | --- | --- | --- |
| Compact B | `8991dda33a729dbcfaf18af756e5b6d3345b37902d816a6fbcef832c1af35a0e` | `848d8cdc45356fea210b2ea8966281b30fab08eb4ef290d53af5fb6b55c8de8c` | `8220d7bf6674ad4ddfb1679c3c582975c669a59373c0600d034a2d9bc3ed2822` |
| Phase C | `d1ede046444c53b0a591ccad133bb2a429e2fb26df6963e20a00005724a7384b` | `e4bf87547eb00d336dc088415f75d0972de63a2f899cd119f9396022edc1fd09` | `b316ac1fa6019cad28b596bcad6f11f371d1d651aa1efc41fae5263f6af3b30a` |
| Restored A6 | `a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da` | `ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b` | `322e5e2199ae74f768356f1f4cce8dc2d98fc843ea2ad6b8b5fe039ab8d1927a` |

Compact and phase packages are O3 source snapshots of commit `3e421b287d07fcf4fbac6575c4233b4d7c53262a`; each declares its distinct dirty source-tree fingerprint. Candidate output is native 320×240 RGB565 at the verified 240 MHz CPU and 40 MHz LCD clocks. The candidate bytes match the exact packages admitted by the physical runner. The runner's coordinator SHA-256 was `1d68683374bb35a785ad070123d5aca152731b05a5bf273635520862db00cc7e` and its pinned raw adapter is listed in the candidate packet's `SHA256SUMS`.

The operator performed app-only resident OTA over COM28 at 115200 baud with DTR/RTS low. No BOOT/RESET, ROM flashing, clock change or access to COM16/COM27 occurred. Every candidate install passed the first-frame startup self-test and reached `VALID`; all four A6 return receipts and final tagged status are retained.

## Evidence and reproduction on Main

- [Campaign journal and all four leg directories](campaign.json) (subfolders `b1`, `c1`, `c2`, `b2` retain install/return receipts, raw UART logs, captures, and analysis results)
- Candidate build, source and native parity packet (`../worlds-compact-phase-target-001/README.md`, retained on Main; not included)
- Every successful precondition, return-start and return-end probe replay (`probe-audit.json`, retained on Main; not included)
- Independent raw-stream review (`independent-review.md`, retained on Main; not included)
- Recomputed per-cohort data (`cohort-summary.csv`, retained on Main; not included), [paired summary](paired-summary.csv), and [machine-readable analysis](analysis.json)

The following commands describe the donor’s original audit. Their scripts and raw inputs remain on Main and are not runnable from this compact recovery:

```powershell
python -B experiments/voxel-worlds-003/evidence/worlds-compact-phase-target-001/campaign.py --audit
python -B experiments/voxel-worlds-003/evidence/worlds-compact-phase-target-physical-001/audit_probes.py
python -B experiments/voxel-worlds-003/evidence/worlds-compact-phase-target-physical-001/analyze.py
```

The first command independently replays eight capture streams, eight OTA transcripts and the final A6 status proofs. The second covers the other 12 successful tagged status transcripts. The third re-derives the paired tables and checks the hard-floor/median-aim classification from the raw campaign results. Candidate build inputs, frozen source ZIPs, native parity receipts and exact step-504 RGB565 references are in the linked candidate packet.
