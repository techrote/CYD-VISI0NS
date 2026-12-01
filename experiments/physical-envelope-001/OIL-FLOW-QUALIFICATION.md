# Oil side mission — physical qualification and portable references

> Historical qualification of source `1849515e88b6590e0f4641f05ca924766c6d9864`,
> archived by PR #12 at `20dc3aafe921455482ca889df9d8e634eac41312`.
> These physical results do not qualify the changed Visual Compute Renaissance
> source. Current implementation and reproduction are documented in
> [Oil Compute Renaissance](OIL-COMPUTE-RENAISSANCE-001.md) and
> [Numerical Synthesis](NUMERICAL-SYNTHESIS.md).

This isolated continuation tests PR #11, preserves its original visual effect,
and adds three CyberSand-style marbled oil presets. Work is on
`lab/oilslick-physical-001`; the Foundation branch and original physical-lab
checkout are independent. No merge is authorized. The donor tree was read-only.

## Preserved and current specimens

The owner described the original physical effect as amazing while observing
that it did not look like oil, and requested preservation. Its exact source,
binary, snapshot and hashes are retained in
[IRIDESCENT-BANDS-001](IRIDESCENT-BANDS-001.md), tag
`visual/iridescent-bands-001`, and `evidence/oil-physical-image/`. `DEMO oil`
still selects that original renderer in the combined image.

The subsequent renderer reconstructs CyberSand's two domain-warped FBM fields,
curved contour ridges, subdued purple-gray body and correlated cosine colour.
It uses a deterministic integer noise realization and a 4-pixel scalar grid.
Sparkles, burning, liquid simulation and the surrounding material pipeline are
outside this specimen. Its RGB565 realization is deterministic across native
and target; the donor's floating-point noise realization differs.

| Command | Preset | Logical zoom | Motion rate |
| --- | --- | ---: | ---: |
| `DEMO oil2` | marbled-film | 2× | donor rate |
| `DEMO oil3` | broad-slick | 4× | ¾ donor rate |
| `DEMO oil4` | fine-eddies | 1× | donor rate |

Live ticks derive from elapsed time at nominal 30 ticks/s, so measured rendering
speed does not slow the deformation clock. `SNAP oil2/3/4 17` uses explicit
deterministic tick 17. The state wraps after 2^20 ticks, about 9.7 hours;
qualification here is much shorter. Coarse-grid contour bends are visible in
some native frames, most strongly in fine-eddies.

## Exact current hardware/image

Only COM28 was opened: ESP32-D0WD-V3 rev3.1, MAC `b8:bb:11:82:b2:24`, 4 MiB
flash, no initialized PSRAM, ILI9341 rotation 5, 320×240 RGB565, CPU 240 MHz,
flash 40 MHz and LCD writes/reads 40/4 MHz. No clocks or irreversible settings
were changed. Owner-authorized manual BOOT/reset preceded each flash, the MAC
was checked, and esptool verified the written application hash at `0x10000`.

- Firmware source commit: `1849515e88b6590e0f4641f05ca924766c6d9864`.
- Source digest: `d85669b61e50b9dd3f54a804fa9ff5f4e2d05078291530418f44326d48b5d5e2`.
- Installed `cyd-oil-o3`: 464,192 bytes; SHA-256
  `723dccc6b36bceb983beef74970de66074096606486424253baf98d67b25acf2`;
  runtime MD5 `3b5cbf22bd808d5dadca14e33efc8ef0`.
- Static RAM: 45,576 bytes. The kernel's combined storage accessor reports
  20,542 bytes, including the 256-byte cosine LUT in flash. Mutable kernel
  state is 20,286 bytes before alignment; the target build's static RAM
  difference is 20,312 bytes. Two pre-existing DMA tiles reserve 20,480 bytes.
- Builds: isolated oil O2/O3 and regular lab O2/O3 all pass. O3 applies to
  application sources; framework and display library retain configured O2.
- SDK/toolchain: Arduino ESP32 2.0.17 / IDF v4.4.7-dirty, Xtensa GCC
  8.4.0+2021r2-patch5, espressif32 7.1.3, LovyanGFX 1.2.32.

The [image archive](evidence/oil-flow-image/build-manifest.json) includes both
oil binaries, flash/debug ZIPs and exact firmware sources. The
[install log](evidence/install-oil-flow-o3.log) and
[smoke receipt](evidence/oil-flow-smoke-o3/receipt.json) bind the image to COM28.
Original and redesigned images are retained separately.

## Correctness and live appearance

The oil oracle checks all 65,536 RGB565 colours under all 16 ordered mask
combinations (1,048,576 cases), 1/2/4 planes at four phases, crops, invalid
inputs and 4/8/16-row partitions. The new flow check covers deterministic
replay, 4/8/16-row/crop equality, invalid input guards and `UINT32_MAX` ticks.
Both pass native O2/O3 ASan/UBSan and warnings as errors. Target flow frame-17
hashes match native: `3db6142e`, `e8d39a2e`, `6418ae66` for presets 0/1/2.

The [live audition receipt](evidence/oil-flow-live-audition-o3/receipt.json)
records approximately 35 seconds each for oil3, oil2 and oil4, followed by
STOP transitions, memory views and SELFTEST. There were no observed reset or
panic records. The owner positively assessed every live preset, stating:

> Which one looks closest to cybersand is irrelevant, they all look absolutely amazing!

This records the actual live-panel preference without claiming exact donor
shader equivalence or measured optical scanout.

## Initial measured budget

The [MODE 2 / ROWS 8 report](evidence/oil-flow-o3-m2-r0-report/report.md)
validates the receipt, serial hash, complete raw timing grid and native
pre/post full-frame controls. Each entry pools 3 repetitions × 40 frames.
The [second fresh-boot report](evidence/oil-flow-o3-m2-r1-report/report.md)
repeats the result at 9.615 software FPS for every preset; maximum observed
completion interval is 104.207 ms. Its `OILCHECK` also verifies the preserved
original mask renderer against all twelve frozen native hashes on this image.

| Preset | Mean completion interval | Software FPS | p95 | Maximum |
| --- | ---: | ---: | ---: | ---: |
| marbled-film | 104.004 ms | 9.615 | 104.007 ms | 104.206 ms |
| broad-slick | 104.004 ms | 9.615 | 104.010 ms | 104.146 ms |
| fine-eddies | 104.002 ms | 9.615 | 104.002 ms | 104.063 ms |

Typical recorded spans are 26.7–26.8 ms for field preparation, 50.5 ms for
scalar interpolation/colour, and 25.5 ms for display submission/waits. Full
render-through-DMA-drain is about 102.9 ms; completion intervals include the
one-millisecond yield. The separate spans are wall times and do not directly
sum to CPU occupancy. Live uses its elapsed-time clock; timing sweeps use
consecutive explicit ticks. Optical presentation rate is unmeasured.

After warmup, internal free heap is 230,788 bytes and the largest block is
110,580 bytes. The new kernel uses static state with no dynamic allocations.
The first use of display paths retained 832 bytes relative to the initial
smoke's free heap; compare subsequent warmed allocation phases for stability.

All three [physical LCD GRAM snapshots](evidence/oil-flow-lcd-o3/index.json)
match native frame-17 references exactly: 230,400 RGB565 pixels with zero
differences. The [comparison receipt](evidence/oil-flow-lcd-comparison.json)
records source/image and raw-stream hashes. These static controller-memory
checks complement the owner's live-panel feedback.

The final broad-slick audition uses a bounded 120-second monitored hold, then
`--leave-demo` releases the serial port with `DEMO oil3` still animating. Its
[receipt](evidence/oil-flow-live-broad-final/receipt.json) is complete and
records 120.157 seconds with no observed reset/panic and `end_state=live_demo`.
`STOP` returns firmware to idle. No host test process is required to keep the
final animation running.

The final [raw-evidence audit](evidence/oil-campaign-audit.json) passes for 11
complete captures bound to four archived images. All 16 oil/flow validator,
report and live-control tests pass under normal Python and `python -O`.
Snapshot comparison tools compile, both native sanitizer profiles pass, all
four target build environments pass, and `git diff --check` is clean. These
are bounded specimen checks, not multi-hour endurance qualification.

This first physical image is compute-limited. Future work can target exact
channel-quantization lookup tables, hoisted bilinear expansion, and independent
multicore comparisons. Keep the accepted appearances and hashes as controls.

## Reproduce and retrieve

From the lab directory, use a Python environment with pyserial and Pillow:

```powershell
python tools/capture.py --profile O3 `
  --firmware evidence/oil-flow-image/cyd-oil-o3.bin `
  --output evidence/unique-flow-run --commands REBOOT 'MODE 2' 'ROWS 8' ID `
  SELFTEST FLOWCHECK FLOWFRAMES FLOWCHECK MEM
python tools/flow_report.py evidence/unique-flow-run evidence/unique-flow-report `
  --firmware evidence/oil-flow-image/cyd-oil-o3.bin `
  --native-log evidence/oil-flow-native/native-o2.log
```

Do not open a competing serial session. These tools never flash. Reproducing
the archived source uses `src/oil_flow.cpp`, `src/oil_flow.h` and
`tools/oil_flow_check.cpp` from its recorded source archive, with C++17 and
O2/O3 or sanitizers as appropriate. The changed integration source also links
`src/visual_noise.cpp`; use its current reproduction commands rather than
treating this historical file list as the current build recipe.

Start other agents at the [shader reference index](research/shader-reference/INDEX.md).
It links two independent model cards, source identifiers, equations, units,
numeric parameters, portable source and labelled reference/native previews.
`index.json` supports retrieval; `cybersand-oil.parameters.json` exposes the
numeric model for reimplementation in other environments.
