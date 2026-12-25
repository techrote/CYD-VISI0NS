# DMA preparation overlap 002

This is an opt-in, exact-output candidate for the Foundation voxel display
pipeline. It supplies an applicable shared-source patch and compiled host/target
evidence. No physical device or serial port was accessed. Keep the first
Stormglass l/m/n image unchanged; use this as the next matched image comparison.

The current pipeline renders the next strip while DMA reads its peer, then
waits for that DMA before asking the Lovyan sink to byte-swap and submit the new
strip. The swap is therefore serialized between transfers. This candidate moves
that same scalar RGB565 swap before the wait, after composition and native pixel
cache comparison/copy. The existing two strip buffers remain sufficient.

## Candidate behavior

`Sink::prepare(rect, pixels)` defaults to a no-op for existing sinks. The
`Config::prepare_before_wait` flag defaults off; the optional compile definition
`VISIONS_PREPARE_BEFORE_WAIT=1` selects it. Each Lovyan adapter validates the
unborrowed peer and converts it in place without issuing any LCD command.
`submit()` then starts DMA without swapping that prepared buffer again. With the
flag off, `submit()` retains the scalar conversion used by the baseline.

The hook runs only on changed blocks. Composition, dirty-tile comparison and
cache copies still see host-endian RGB565. The current DMA borrow is immutable
until `wait()` returns. Both adapters reject overlapping pending-buffer ranges,
duplicate preparations, mismatched prepared submissions, invalid rectangles,
non-DMA storage and unsuitable alignment. `endFrame()` releases any pending
borrow and cancels unsubmitted preparation state. No conversion work is handed
to a concurrent LCD task, and the final frame drain remains intact.

The patch adds `prepare_us` to frame/sample telemetry and
`prepare_before_wait` to `bench_begin`. Preparation time may overlap the prior
DMA; do not add it to DMA ownership as independent elapsed time. `submit_us`
keeps its legacy meaning when preparation is disabled and measures direct
submission when enabled. The sample-array addition is exactly **512 bytes**
(one uint32 × 128 samples), plus per-sink prepared/pending metadata and an
eight-byte `FrameStats` counter. There are no new per-frame heap allocations or
pixel buffers. The full target link must measure the actual static-RAM delta.

## Evidence

The [host receipt](evidence/host-build-001.log) compiles the generated candidate
versions of the actual Pipeline and Lovyan adapter source against the existing
host RTOS/LCD doubles:

- 120 exact native 320×240 frames across window/stream adapters, preparation
  off/on, strip rows 1/4/7/8/16/32 and a nontrivial RGB565 compositor.
- Pending-buffer overlap/immutability, double-preparation and mismatched-submit
  rejection, invalid/alignment/storage rejection, prepared-state cancellation.
- Exact native dirty-cache/unchanged-block skipping and full damage update.
- Failed preparation and wait followed by drained cleanup and successful
  recovery. The LCD double checks the borrowed buffer hash at completion.
- The existing adapter test also passes: exhaustive RGB565 conversion checks,
  RTOS worker lifecycle/failure checks and 60 exact full frames.

The deterministic timing model uses 15 strips, a 270 µs render, 200 µs scalar
conversion, 10 µs DMA submission and 2,048 µs transfer per strip. Its result is
**34,140 → 31,340 simulated µs**, because conversion for 14 strips can fit
under the preceding transfer. Both paths still perform 3,000 simulated µs of
conversion. These are chosen model inputs, not target measurements or an FPS
prediction. Actual SRAM contention, library behavior, timer cost, scheduler and
scene work can reduce the benefit.

An isolated classic ESP32 probe compiles/links the candidate display code with
Xtensa GCC 8.4.0, Arduino 2.0.17 and LovyanGFX 1.2.32. Candidate application
source is `-O3`; framework/library source is `-O2`. The current retention probe
reports 22,012 B static RAM and 312,709 B linked flash. Those include
Arduino/LovyanGFX and are not full application/runtime budgets. Volatile
function/member-pointer indirection and runtime-gated virtual dispatch retain
the candidate methods despite O3 and linker garbage collection. The gate is
false and never changed; the probe performs no panel initialization, worker
dispatch or rendering. It was not flashed and is not a usable CYD firmware
package. [The symbol receipt](evidence/target-symbols-002.json) verifies six
required preparation/submission/presentation/swap entry points are present in
the linked ELF, rather than merely in its translation-unit object.

The first probe attempt used global `-O3` and hit a compiler internal error in
LovyanGFX's floating gradient routine. Its [failed log](evidence/target-build-o3-global-FAILED.log)
is retained. Limiting O3 to application source passes; the
[successful original target log](evidence/target-build-001.log) preserves that
compile result. An independent review then found that this constructor-only
probe allowed the linker to discard all candidate rendering methods. That
first link is insufficient retention evidence. The corrected runtime-gated
probe and [new target log](evidence/target-build-002.log), together with the
six-symbol check above, supersede that boundary. They still do not establish
target execution or hardware performance.

## Reproduction and integration

The separate [live-control candidate](RUNTIME-CONTROL.md) adds `prepare 0/1`
for matched same-image experiments. It includes its own combined patch,
firmware-source model tests and truthful status/mode telemetry; the original
preparation-only patch remains preserved for comparison.

From the repository root:

```powershell
cmd /c experiments\voxel-worlds-003\prototype-dma-overlap-002\tools\build-host.cmd
python -m platformio run -d . -c experiments/voxel-worlds-003/prototype-dma-overlap-002/platformio.probe.ini -e dma-overlap-probe
python experiments/voxel-worlds-003/prototype-dma-overlap-002/tools/check_target_symbols.py
```

The host command uses Visual Studio 2022 Build Tools and Python 3. The generator
creates ignored candidate files and [prepare-before-wait.patch](prepare-before-wait.patch)
from the five shared inputs; it never edits those inputs. It asserts exact
source patterns instead of guessing when upstream code drifts. Base and
generated SHA-256 inputs are in [candidate-inputs.json](evidence/candidate-inputs.json).
The complete experiment inventory is [provenance.json](evidence/provenance.json).

After reviewing the patch, check/apply it to a disposable matched worktree:

```powershell
git apply --check experiments/voxel-worlds-003/prototype-dma-overlap-002/prepare-before-wait.patch
git apply experiments/voxel-worlds-003/prototype-dma-overlap-002/prepare-before-wait.patch
```

Build both images from the same source changes, with preparation disabled and
enabled via the Config default or application-source build definition. Both
images must inherit the resident-OTA environment and preserve its partitions,
first-frame self-test, final DMA drain and identity gates. Do not flash the
probe image. The shared source changes are inside the existing firmware-tree
fingerprint inputs; rebuild/package after applying or changing the flag.

For qualification, hold 240 MHz CPU / 40 MHz SPI, route, palette, preset,
parameters, seed, horizon, strip size, parallel modes, HUD and cap constant.
Collect at least two repeated 96-frame cohorts per configuration, including
window/stream and busy/quiet update scenes. Check full software frame/state
hashes and controller readback where available, then interval p50/p95/p99/max,
prepare/submit/wait/present timing, counts, telemetry loss, heap, largest block
and service gaps. Keep a changed-quality variant out of this exact-output A/B.
Only the measured complete intervals can establish a speed benefit.
