# Closed physical admission

**14/14 admission passes across 3 closed stages.** These are finite allocation/lifecycle/public scalar observations. The prepared cache was not displayed. No FPS, optical refresh, restored physical software hash or LCD GRAM claim.

Package source `3c8744f8eab50fea86a4654105c34ef2fd539aea`, full tree `5360b3680b078a676d659f088a297d78ed2b74b7b37c3dd013fed15dca714e52`, application `7bd22c2c8891721c1080e01f7f727580acaa457929cee38e1715d72b6601e51e` (847,040 B). Successful retained install/first-frame and live selected=running VALID are bound by the strict input audits; see manifest.json for exact paths and hashes.

## Stage outcomes

| Requested probes | Observed probes | Positive | Outcome | Resource stop reason |
| --- | --- | --- | --- | --- |
| 1 | 1 | 1 | ADMISSION_PASS | none |
| 3 | 3 | 3 | ADMISSION_PASS | none |
| 10 | 10 | 10 | ADMISSION_PASS | none |

Every phase table below preserves its individual probe. CSVs retain all fields, actual request IDs and resource observations. Deltas are **after − before** in bytes: negative free-heap delta means net consumption, positive means net recovery. These are sparse observed net changes, not allocator ownership or exact TCB/stack charges. The minimum-free API sums historical per-region low-watermarks; different regions can reach those lows at different times, so the sum can be below the actual simultaneous global minimum. It is not a measured phase-specific peak-use calculation. See the bound SDK semantics note in helper_files; do not combine the sum with largest-block or stack snapshots to invent a simultaneous peak.

## Configured baseline versus first phase

The first before-release observation follows command admission and may differ from the earlier configured-status baseline. Preserve this gap; returning to before-release does not prove recovery to pre-probe, pre-boot or theoretical free heap. The table makes no causal attribution for a difference.

| Stage | Configured free B | Before-release free B | Free gap B | Configured largest B | Before-release largest B | Largest gap B |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | 127196 | 126996 | -200 | 86004 | 86004 | 0 |
| 3 | 126996 | 126996 | 0 | 86004 | 86004 | 0 |
| 10 | 126996 | 126996 | 0 | 86004 | 86004 | 0 |

## Phase memory

![Phase memory](phase-memory.png)

### Stage 1, probe 1

| Phase | Free B | Largest B | Regional low sum B | Owner HWM remaining B | Pending RX |
| --- | --- | --- | --- | --- | --- |
| before-release | 126996 | 86004 | 121488 | 3868 | 0 |
| released | 127320 | 86004 | 121488 | 3868 | 0 |
| back-allocated | 50504 | 14324 | 44672 | 3868 | 0 |
| engine-started | 39648 | 14324 | 33816 | 3868 | 0 |
| job-promoted | 39648 | 14324 | 33816 | 3868 | 0 |
| engine-stopped | 50504 | 14324 | 33816 | 3868 | 0 |
| back-freed | 127320 | 86004 | 33816 | 3868 | 0 |
| idle-grace | 127320 | 86004 | 33816 | 3868 | 0 |
| restored | 126996 | 86004 | 33816 | 3868 | 0 |

### Stage 3, probe 1

| Phase | Free B | Largest B | Regional low sum B | Owner HWM remaining B | Pending RX |
| --- | --- | --- | --- | --- | --- |
| before-release | 126996 | 86004 | 33816 | 3852 | 0 |
| released | 127320 | 86004 | 33816 | 3852 | 0 |
| back-allocated | 50504 | 14324 | 33816 | 3852 | 0 |
| engine-started | 39648 | 14324 | 33816 | 3852 | 0 |
| job-promoted | 39648 | 14324 | 33816 | 3852 | 0 |
| engine-stopped | 50504 | 14324 | 33816 | 3852 | 0 |
| back-freed | 127320 | 86004 | 33816 | 3852 | 0 |
| idle-grace | 127320 | 86004 | 33816 | 3852 | 0 |
| restored | 126996 | 86004 | 33816 | 3852 | 0 |

### Stage 3, probe 2

| Phase | Free B | Largest B | Regional low sum B | Owner HWM remaining B | Pending RX |
| --- | --- | --- | --- | --- | --- |
| before-release | 126996 | 86004 | 33816 | 3852 | 0 |
| released | 127320 | 86004 | 33816 | 3852 | 0 |
| back-allocated | 50504 | 14324 | 33816 | 3852 | 0 |
| engine-started | 39648 | 14324 | 33816 | 3852 | 0 |
| job-promoted | 39648 | 14324 | 33816 | 3852 | 0 |
| engine-stopped | 50504 | 14324 | 33816 | 3852 | 0 |
| back-freed | 127320 | 86004 | 33816 | 3852 | 0 |
| idle-grace | 127320 | 86004 | 33816 | 3852 | 0 |
| restored | 126996 | 86004 | 33816 | 3852 | 0 |

### Stage 3, probe 3

| Phase | Free B | Largest B | Regional low sum B | Owner HWM remaining B | Pending RX |
| --- | --- | --- | --- | --- | --- |
| before-release | 126996 | 86004 | 33816 | 3852 | 0 |
| released | 127320 | 86004 | 33816 | 3852 | 0 |
| back-allocated | 50504 | 14324 | 33816 | 3852 | 0 |
| engine-started | 39648 | 14324 | 33816 | 3852 | 0 |
| job-promoted | 39648 | 14324 | 33816 | 3852 | 0 |
| engine-stopped | 50504 | 14324 | 33816 | 3852 | 0 |
| back-freed | 127320 | 86004 | 33816 | 3852 | 0 |
| idle-grace | 127320 | 86004 | 33816 | 3852 | 0 |
| restored | 126996 | 86004 | 33816 | 3852 | 0 |

### Stage 10, probe 1

| Phase | Free B | Largest B | Regional low sum B | Owner HWM remaining B | Pending RX |
| --- | --- | --- | --- | --- | --- |
| before-release | 126996 | 86004 | 33816 | 3836 | 0 |
| released | 127320 | 86004 | 33816 | 3836 | 0 |
| back-allocated | 50504 | 14324 | 33816 | 3836 | 0 |
| engine-started | 39648 | 14324 | 33816 | 3836 | 0 |
| job-promoted | 39648 | 14324 | 33816 | 3836 | 0 |
| engine-stopped | 50504 | 14324 | 33816 | 3836 | 0 |
| back-freed | 127320 | 86004 | 33816 | 3836 | 0 |
| idle-grace | 127320 | 86004 | 33816 | 3836 | 0 |
| restored | 126996 | 86004 | 33816 | 3836 | 0 |

### Stage 10, probe 2

| Phase | Free B | Largest B | Regional low sum B | Owner HWM remaining B | Pending RX |
| --- | --- | --- | --- | --- | --- |
| before-release | 126996 | 86004 | 33816 | 3836 | 0 |
| released | 127320 | 86004 | 33816 | 3836 | 0 |
| back-allocated | 50504 | 14324 | 33816 | 3836 | 0 |
| engine-started | 39648 | 14324 | 33816 | 3836 | 0 |
| job-promoted | 39648 | 14324 | 33816 | 3836 | 0 |
| engine-stopped | 50504 | 14324 | 33816 | 3836 | 0 |
| back-freed | 127320 | 86004 | 33816 | 3836 | 0 |
| idle-grace | 127320 | 86004 | 33816 | 3836 | 0 |
| restored | 126996 | 86004 | 33816 | 3836 | 0 |

### Stage 10, probe 3

| Phase | Free B | Largest B | Regional low sum B | Owner HWM remaining B | Pending RX |
| --- | --- | --- | --- | --- | --- |
| before-release | 126996 | 86004 | 33816 | 3836 | 0 |
| released | 127320 | 86004 | 33816 | 3836 | 0 |
| back-allocated | 50504 | 14324 | 33816 | 3836 | 0 |
| engine-started | 39648 | 14324 | 33816 | 3836 | 0 |
| job-promoted | 39648 | 14324 | 33816 | 3836 | 0 |
| engine-stopped | 50504 | 14324 | 33816 | 3836 | 0 |
| back-freed | 127320 | 86004 | 33816 | 3836 | 0 |
| idle-grace | 127320 | 86004 | 33816 | 3836 | 0 |
| restored | 126996 | 86004 | 33816 | 3836 | 0 |

### Stage 10, probe 4

| Phase | Free B | Largest B | Regional low sum B | Owner HWM remaining B | Pending RX |
| --- | --- | --- | --- | --- | --- |
| before-release | 126996 | 86004 | 33816 | 3836 | 0 |
| released | 127320 | 86004 | 33816 | 3836 | 0 |
| back-allocated | 50504 | 14324 | 33816 | 3836 | 0 |
| engine-started | 39648 | 14324 | 33816 | 3836 | 0 |
| job-promoted | 39648 | 14324 | 33816 | 3836 | 0 |
| engine-stopped | 50504 | 14324 | 33816 | 3836 | 0 |
| back-freed | 127320 | 86004 | 33816 | 3836 | 0 |
| idle-grace | 127320 | 86004 | 33816 | 3836 | 0 |
| restored | 126996 | 86004 | 33816 | 3836 | 0 |

### Stage 10, probe 5

| Phase | Free B | Largest B | Regional low sum B | Owner HWM remaining B | Pending RX |
| --- | --- | --- | --- | --- | --- |
| before-release | 126996 | 86004 | 33816 | 3836 | 0 |
| released | 127320 | 86004 | 33816 | 3836 | 0 |
| back-allocated | 50504 | 14324 | 33816 | 3836 | 0 |
| engine-started | 39648 | 14324 | 33816 | 3836 | 0 |
| job-promoted | 39648 | 14324 | 33816 | 3836 | 0 |
| engine-stopped | 50504 | 14324 | 33816 | 3836 | 0 |
| back-freed | 127320 | 86004 | 33816 | 3836 | 0 |
| idle-grace | 127320 | 86004 | 33816 | 3836 | 0 |
| restored | 126996 | 86004 | 33816 | 3836 | 0 |

### Stage 10, probe 6

| Phase | Free B | Largest B | Regional low sum B | Owner HWM remaining B | Pending RX |
| --- | --- | --- | --- | --- | --- |
| before-release | 126996 | 86004 | 33816 | 3836 | 0 |
| released | 127320 | 86004 | 33816 | 3836 | 0 |
| back-allocated | 50504 | 14324 | 33816 | 3836 | 0 |
| engine-started | 39648 | 14324 | 33816 | 3836 | 0 |
| job-promoted | 39648 | 14324 | 33816 | 3836 | 0 |
| engine-stopped | 50504 | 14324 | 33816 | 3836 | 0 |
| back-freed | 127320 | 86004 | 33816 | 3836 | 0 |
| idle-grace | 127320 | 86004 | 33816 | 3836 | 0 |
| restored | 126996 | 86004 | 33816 | 3836 | 0 |

### Stage 10, probe 7

| Phase | Free B | Largest B | Regional low sum B | Owner HWM remaining B | Pending RX |
| --- | --- | --- | --- | --- | --- |
| before-release | 126996 | 86004 | 33816 | 3836 | 0 |
| released | 127320 | 86004 | 33816 | 3836 | 0 |
| back-allocated | 50504 | 14324 | 33816 | 3836 | 0 |
| engine-started | 39648 | 14324 | 33816 | 3836 | 0 |
| job-promoted | 39648 | 14324 | 33816 | 3836 | 0 |
| engine-stopped | 50504 | 14324 | 33816 | 3836 | 0 |
| back-freed | 127320 | 86004 | 33816 | 3836 | 0 |
| idle-grace | 127320 | 86004 | 33816 | 3836 | 0 |
| restored | 126996 | 86004 | 33816 | 3836 | 0 |

### Stage 10, probe 8

| Phase | Free B | Largest B | Regional low sum B | Owner HWM remaining B | Pending RX |
| --- | --- | --- | --- | --- | --- |
| before-release | 126996 | 86004 | 33816 | 3836 | 0 |
| released | 127320 | 86004 | 33816 | 3836 | 0 |
| back-allocated | 50504 | 14324 | 33816 | 3836 | 0 |
| engine-started | 39648 | 14324 | 33816 | 3836 | 0 |
| job-promoted | 39648 | 14324 | 33816 | 3836 | 0 |
| engine-stopped | 50504 | 14324 | 33816 | 3836 | 0 |
| back-freed | 127320 | 86004 | 33816 | 3836 | 0 |
| idle-grace | 127320 | 86004 | 33816 | 3836 | 0 |
| restored | 126996 | 86004 | 33816 | 3836 | 0 |

### Stage 10, probe 9

| Phase | Free B | Largest B | Regional low sum B | Owner HWM remaining B | Pending RX |
| --- | --- | --- | --- | --- | --- |
| before-release | 126996 | 86004 | 33816 | 3836 | 0 |
| released | 127320 | 86004 | 33816 | 3836 | 0 |
| back-allocated | 50504 | 14324 | 33816 | 3836 | 0 |
| engine-started | 39648 | 14324 | 33816 | 3836 | 0 |
| job-promoted | 39648 | 14324 | 33816 | 3836 | 0 |
| engine-stopped | 50504 | 14324 | 33816 | 3836 | 0 |
| back-freed | 127320 | 86004 | 33816 | 3836 | 0 |
| idle-grace | 127320 | 86004 | 33816 | 3836 | 0 |
| restored | 126996 | 86004 | 33816 | 3836 | 0 |

### Stage 10, probe 10

| Phase | Free B | Largest B | Regional low sum B | Owner HWM remaining B | Pending RX |
| --- | --- | --- | --- | --- | --- |
| before-release | 126996 | 86004 | 33816 | 3836 | 0 |
| released | 127320 | 86004 | 33816 | 3836 | 0 |
| back-allocated | 50504 | 14324 | 33816 | 3836 | 0 |
| engine-started | 39648 | 14324 | 33816 | 3836 | 0 |
| job-promoted | 39648 | 14324 | 33816 | 3836 | 0 |
| engine-stopped | 50504 | 14324 | 33816 | 3836 | 0 |
| back-freed | 127320 | 86004 | 33816 | 3836 | 0 |
| idle-grace | 127320 | 86004 | 33816 | 3836 | 0 |
| restored | 126996 | 86004 | 33816 | 3836 | 0 |

## Observed allocation and restoration deltas

Back requests 76,800 B; control requests 2,272 B at alignment 8; producer stack requests 8,192 B. The 344-byte StaticTask_t API size is not a measured dynamic TCB charge. Engine 4 B and Driver 64 B are static baseline types. No theoretical sum is substituted for these actual phase deltas.

| Probe | Back free Δ B | Back largest Δ B | Engine-start free Δ B | Live loan free Δ B | Engine-stop free Δ B | Back-free free Δ B | Restore free Δ B | Whole-probe free Δ B |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1:1 | -76816 | -71680 | -10856 | -87672 | 10856 | 76816 | -324 | 0 |
| 3:1 | -76816 | -71680 | -10856 | -87672 | 10856 | 76816 | -324 | 0 |
| 3:2 | -76816 | -71680 | -10856 | -87672 | 10856 | 76816 | -324 | 0 |
| 3:3 | -76816 | -71680 | -10856 | -87672 | 10856 | 76816 | -324 | 0 |
| 10:1 | -76816 | -71680 | -10856 | -87672 | 10856 | 76816 | -324 | 0 |
| 10:2 | -76816 | -71680 | -10856 | -87672 | 10856 | 76816 | -324 | 0 |
| 10:3 | -76816 | -71680 | -10856 | -87672 | 10856 | 76816 | -324 | 0 |
| 10:4 | -76816 | -71680 | -10856 | -87672 | 10856 | 76816 | -324 | 0 |
| 10:5 | -76816 | -71680 | -10856 | -87672 | 10856 | 76816 | -324 | 0 |
| 10:6 | -76816 | -71680 | -10856 | -87672 | 10856 | 76816 | -324 | 0 |
| 10:7 | -76816 | -71680 | -10856 | -87672 | 10856 | 76816 | -324 | 0 |
| 10:8 | -76816 | -71680 | -10856 | -87672 | 10856 | 76816 | -324 | 0 |
| 10:9 | -76816 | -71680 | -10856 | -87672 | 10856 | 76816 | -324 | 0 |
| 10:10 | -76816 | -71680 | -10856 | -87672 | 10856 | 76816 | -324 | 0 |

## Job completion and remaining stack

| Probe | Classification | Accepted | Completed | Contexts | Promoted | Sequence | Prepared frame | Producer HWM B | Sync errors |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1:1 | ADMISSION_PASS | 1 | 1 | 3 | 1 | 1 | 3 | 7416 | 0 |
| 3:1 | ADMISSION_PASS | 1 | 1 | 3 | 1 | 1 | 3 | 7432 | 0 |
| 3:2 | ADMISSION_PASS | 1 | 1 | 3 | 1 | 1 | 3 | 7432 | 0 |
| 3:3 | ADMISSION_PASS | 1 | 1 | 3 | 1 | 1 | 3 | 7432 | 0 |
| 10:1 | ADMISSION_PASS | 1 | 1 | 3 | 1 | 1 | 3 | 7432 | 0 |
| 10:2 | ADMISSION_PASS | 1 | 1 | 3 | 1 | 1 | 3 | 7432 | 0 |
| 10:3 | ADMISSION_PASS | 1 | 1 | 3 | 1 | 1 | 3 | 7432 | 0 |
| 10:4 | ADMISSION_PASS | 1 | 1 | 3 | 1 | 1 | 3 | 7432 | 0 |
| 10:5 | ADMISSION_PASS | 1 | 1 | 3 | 1 | 1 | 3 | 7432 | 0 |
| 10:6 | ADMISSION_PASS | 1 | 1 | 3 | 1 | 1 | 3 | 7432 | 0 |
| 10:7 | ADMISSION_PASS | 1 | 1 | 3 | 1 | 1 | 3 | 7432 | 0 |
| 10:8 | ADMISSION_PASS | 1 | 1 | 3 | 1 | 1 | 3 | 7432 | 0 |
| 10:9 | ADMISSION_PASS | 1 | 1 | 3 | 1 | 1 | 3 | 7432 | 0 |
| 10:10 | ADMISSION_PASS | 1 | 1 | 3 | 1 | 1 | 3 | 7432 | 0 |

A successful owner-memory completion ACK/join precedes Engine destruction, back free and App restoration. FreeRTOS owns its separate task stack/TCB after exit; the 20 ms idle-grace observation and later sparse heap samples do not prove exactly when deferred RTOS reclamation occurred. HWM means remaining bytes, not stack used.

## Settled repeat stability

| Probe | Idle gap s | Free B | Largest B | Regional low sum B | Free vs configured B | Largest vs configured B | Free idle Δ B | Largest idle Δ B | App frame |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1:1 | 1.005848 | 126996 | 86004 | 33816 | -200 | 0 | 0 | 0 | 0 |
| 3:1 | 1.0056995 | 126996 | 86004 | 33816 | 0 | 0 | 0 | 0 | 0 |
| 3:2 | 1.0052205 | 126996 | 86004 | 33816 | 0 | 0 | 0 | 0 | 0 |
| 3:3 | 1.0049955 | 126996 | 86004 | 33816 | 0 | 0 | 0 | 0 | 0 |
| 10:1 | 1.0046132 | 126996 | 86004 | 33816 | 0 | 0 | 0 | 0 | 0 |
| 10:2 | 1.0061688 | 126996 | 86004 | 33816 | 0 | 0 | 0 | 0 | 0 |
| 10:3 | 1.005357 | 126996 | 86004 | 33816 | 0 | 0 | 0 | 0 | 0 |
| 10:4 | 1.005883 | 126996 | 86004 | 33816 | 0 | 0 | 0 | 0 | 0 |
| 10:5 | 1.0071934 | 126996 | 86004 | 33816 | 0 | 0 | 0 | 0 | 0 |
| 10:6 | 1.0205837 | 126996 | 86004 | 33816 | 0 | 0 | 0 | 0 | 0 |
| 10:7 | 1.0071284 | 126996 | 86004 | 33816 | 0 | 0 | 0 | 0 | 0 |
| 10:8 | 1.0083547 | 126996 | 86004 | 33816 | 0 | 0 | 0 | 0 | 0 |
| 10:9 | 1.0075381 | 126996 | 86004 | 33816 | 0 | 0 | 0 | 0 | 0 |
| 10:10 | 1.0085022 | 126996 | 86004 | 33816 | 0 | 0 | 0 | 0 | 0 |

Settled snapshots follow at least one second without host TX. Three strictly descending free-heap values **or** largest-block values stop progression; a stop is diagnostic evidence rather than proof of a leak. No instantaneous equality, byte-perfect reclamation or long endurance is inferred. All raw phase values and idle deltas remain available.

## Restoration and limits

The strict audits require all public controls preserved and paused App frame 0, not camera-time continuity. Pre/post public x/y are observed at five decimals; saved-end parameters at six decimals must agree within 5.6e-6. They are not raw float bits. Native restoration tests and successful scalar/frame-0 telemetry do not observe the restored device pixels.

The probe has no physical frame-0 software hash or LCD GRAM capture. A later bench reselects/reinitializes the scene and cannot establish what restore left behind. No UART, touch or OTA command is allowed during the arena loan; host timeout does not cancel firmware. Negative or uncertain closure must stop further operations. This report does not qualify active front leases, displayed asynchronous overlap, touch during the loan, optical cadence or long endurance.

## Provenance

The reporter reruns the frozen strict analyzer and compares the complete saved analysis, raw transactions, derived summaries, prior-run chain and full package/install identity. It checks every input hash again after writing. No raw source or capture is modified. The manifest binds report/helper and reused analyzer inputs independently of earlier frozen receipts.
