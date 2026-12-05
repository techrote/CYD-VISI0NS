# Independent async-admission peer review

**Lifecycle/source and existing-model replay PASS. One telemetry-bound proof
needs a new corrected checkpoint; no firmware change is required for it.**
No shared or specimen source, old receipt, port or build environment was changed.
The [repeatable audit](review.py), [receipt](receipt-001.json) and
[console log](review-001.log) are new independent evidence only.

The source review covers portable `probe.cpp`, concrete `driver.cpp`, the
actual-main adapter and the previously reviewed Engine002 worker completion
contract. Existing host007 binaries were SHA-checked and rerun independently:
67 full native frame/state restoration cases,11 failure/cleanup branches and
the non-OTA main adapter pass. Host006 remains a historical receipt. All host007
inputs match at this review checkpoint; all24 target003 overlay hashes,10
target artifacts and82 resource-probe transitive dependencies match. The full
dirty shadow marker is present in the retained firmware binary. No target
execution, physical allocation, displayed async frame or FPS is established.

## Source findings

- Display/UART drain finishes before releasing Scene. The App object, live arena
  allocation and RGB565 strips remain. No rendering, App updates, touch/command
  parsing or OTA receiver service runs while the actor borrows the arena.
- Back76,800 B is requested before Engine control/synchronization/task admission.
  Engine parks its producer before baking the existing101,376 B primary span.
  The known live App allocation and actual internal back allocation satisfy the
  caller-ownership contract; generic endpoint checks alone would not prove it.
- Accepted work is drained; stop joins owner-memory completion. The concrete
  driver captures counters after stop, explicitly destroys/reconstructs Engine
  before freeing back and rebuilding synchronous state. Cached counters survive
  that destruction rather than reporting an empty fresh Engine.
- Stop failure returns with Engine/back retained and arena quarantined; main
  disables normal rendering. Ordinary post-release failures rebuild a fresh
  frame0 scene. Failed restoration leaves no Scene and remains not-ready.
- Seed/preset/model/palette/parameters/horizon/pause/HUD/compute are saved and
  restored. Direct Scene horizon refresh is essential for unchanged auto mode
  and nondefault parameters because App's fast path can otherwise skip it.
  This is a documented frame0 restart, not camera continuity.
- Target-only admission checks idle healthy App, selected/running normal VALID,
  prior first frame and touch readiness. Macro-off translation units and command
  dispatch remain gated. SerialInput counts busy external attempts before the
  new dispatch. New events drain individually and closure precedes the existing
  correlated status quartet. Timing anchors reset after UART closure.
- Host actual-main tests omit OTA and therefore cannot execute the target-only
  validity gate. Target003 compiles it; root still needs fresh integrated source,
  package, first-frame/VALID identity and physical admission checks. A20 ms idle
  opportunity does not prove deferred RTOS stack/TCB reclamation.

## Telemetry-bound correction

The preserved bounds002/003 tool parses the model's `%.6f` x/y fields into
Python floats, then uses JSON's shortest float representation to calculate a
synthetic maximum. `0.130000` and `0.870000` become `0.13` and `0.87`.
Each firmware field can occupy8 characters in the clamped[0,1] domain, so
that round-trip omits8 bytes from the combined end-event bound.

| Event including LF | Preserved bound | Float-width corrected |
|---|---:|---:|
| begin | 708 B | 708 B |
| resource | 268 B | 268 B |
| end | 1,115 B | **1,123 B** |

The independently corrected1123 B remains safely below the1535-byte formatter
limit and4095 usable ring. This is an evidence-calculation correction rather
than an observed overflow or lifecycle defect. Preserve old checkpoints and
issue a new bound receipt with fixed-width float accounting. Author and root
were notified before integration. Other advertised resource quantities are
clearly scoped: control2272/alignment8, Driver64, stack request8192 and TCB API
type344 are type/request evidence, not exact live allocator consumption.
