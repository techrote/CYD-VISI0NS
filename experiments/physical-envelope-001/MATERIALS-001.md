# CYD materials 001 — CyberSand inspired visual suite

This independent continuation preserves the finished **OILSLICK** work and adds
26 standalone, full-screen RGB565 material interpretations for a classic ESP32
CYD. They reproduce visual cues and motion, not CyberSand's world simulation,
material state, alpha pipeline or lighting model.

## Scene set

| Serial scene | Appearance | Frame 17 FNV-1a, RGB565 little-endian | Shared cached state |
|---|---|---:|---:|
| `DEMO fire` | Tapered rising tongues, embers and a hot core | `4d7cb600` | thermal, 9,882 B |
| `DEMO smoke` | Dark billowing plume, curled rims and soot | `ffda810b` | vapour, 38,967 B |
| `DEMO steam` | Two pale swaying plumes, pearl ridges and glints | `42308b82` | vapour, 38,967 B |
| `DEMO acid` | Toxic green rolling contours, bubbles and fizz | `1eeac2bd` | liquids, 19,772 B |
| `DEMO water` | Blue/cyan warped caustics and moving glints | `727b6931` | liquids, 19,772 B |
| `DEMO mercury` | Chrome-like reflection bands and silver pins | `85f60c6c` | liquids, 19,772 B |
| `DEMO lava` | Broad basalt plates and incandescent seams | `767302ec` | thermal, 9,882 B |
| `DEMO wires` | Six bent jacketed strands with moving core packets | `83e02ce2` | wires, 3,845 B |
| `DEMO neon` | Layered cyan/magenta luminous tubes | `31319bdb` | signal, 9,891 B |
| `DEMO led` | Dense RGB indicator grid with travelling status pulses | `7caa5717` | signal, 9,891 B |
| `DEMO spark` | Hot branching discharges and electric arcs | `e77dd9fb` | signal, 9,891 B |
| `DEMO charged-metal` | Dark alloy with energized seams and blue pins | `1311fdf5` | signal, 9,891 B |
| `DEMO circuitry` | Traced board, pulsing vias and moving signal packets | `4257661c` | signal, 9,891 B |
| `DEMO rocket` | Burning launch trail, ascent and expanding burst | `6eee1a57` | signal, 9,891 B |
| `DEMO pipe` | Nested industrial pipes, joints and moving highlights | `f8c3d1d8` | signal, 9,891 B |
| `DEMO chainlink` | Perspective mesh fence with travelling reflected light | `0079c2ec` | signal, 9,891 B |
| `DEMO foam` | Cellular froth with soft edges and drifting bubbles | `7eb39b29` | nature, 9,888 B |
| `DEMO powder` | Fine particulate dunes and wind-carved ridges | `68c63cae` | nature, 9,888 B |
| `DEMO ice` | Glacial facets, cracks and cold specular glints | `3100ddcf` | nature, 9,888 B |
| `DEMO wet-stone` | Dark cobbles with moving water sheen | `242fdf80` | nature, 9,888 B |
| `DEMO rust` | Layered corroded plates, dark fissures and oxide runs | `cfe68661` | nature, 9,888 B |
| `DEMO plant` | Three full climbing vines with leaves and tendrils | `5eb7a01b` | nature, 9,888 B |
| `DEMO fungus` | Pale caps, gills and softly glowing spores | `53b33a7a` | nature, 9,888 B |
| `DEMO mite` | Iridescent segmented mite with articulated legs | `2fe0804e` | nature, 9,888 B |
| `DEMO caustics` | Warped liquid filaments, broad marbled pools and pearl ridges | `2ab09864` | shared field workspace, 9,882 B |
| `DEMO prismatic` | Interference bands, smooth domain warp and chromatic crossings | `3b9b58a3` | none |

The original six independent cache payloads sum to **92,245 bytes**. On target,
the signal, nature and caustics families share one lazily allocated
**9,882-byte** field workspace. Caustics adds no second field allocation, and
prismatic is stateless. This keeps the material field cache within the classic
CYD's internal memory without reducing field resolution. The linker RAM
figure, driver/DMA allocations,
current/largest free internal heap and heap integrity are measured separately;
the workspace comes from heap after its first use. Kernels render directly
into the caller's RGB565 tile. Tested host crops and tiles reproduce full-frame
pixels.

## Preview and evidence

![Native host RGB565 preview of the original 24 material scenes](evidence/material-gallery-002/materials-contact.png)

The original contact sheet and per-effect GIFs under
`evidence/material-gallery-002/` are decoded from the 24-tick host RGB565
sequence in `evidence/material-native-002/`. The extended 26-effect gallery,
including the live-texture previews, is under `evidence/material-gallery-003/`
with native references in `evidence/material-native-003/`. The previews
demonstrate the animation and provide
frozen frame 17 references; they are not LCD photographs or physical
qualification. The manifest records all 576 frames, frame hashes and source
paths. The compact retained raw evidence keeps exact frame 17 for all scenes;
the remaining sequence can be regenerated from the checked-in kernels.

## Reproducible build and native checks

From `experiments/physical-envelope-001`:

```powershell
pio run -e cyd-materials-o2 -e cyd-materials-o3
python -m unittest discover -s tools -v
```

The eight independent C++11 checkers are `tools/material_thermal_check.cpp`,
`tools/material_vapour_check.cpp`, `tools/material_fluids_check.cpp`,
`tools/material_wires_check.cpp`, `tools/material_signal_check.cpp`,
`tools/material_nature_check.cpp`, `tools/material_caustics_check.cpp` and
`tools/material_prismatic_check.cpp`. Each is run at O2 and O3 with ASan/UBSan
in the materials workflow.

To regenerate the full gallery in WSL (the output directories must exist):

```bash
cd /mnt/c/cyd-diviner/CYD-VISI0NS-materials-001/experiments/physical-envelope-001
g++ -std=c++11 -O3 -Wall -Wextra -Werror -fsanitize=address,undefined \
  -fno-omit-frame-pointer src/material_dispatch.cpp src/material_thermal.cpp \
  src/material_vapour.cpp src/material_fluids.cpp src/material_wires.cpp \
  src/material_signal.cpp src/material_nature.cpp src/material_caustics.cpp \
  src/material_prismatic.cpp tools/material_gallery.cpp -o /tmp/material_gallery
/tmp/material_gallery evidence/material-native-003
python tools/material_gallery.py --input evidence/material-native-003 \
  --output evidence/material-gallery-003
```

## CYD commands

The materials image keeps the oil commands. New commands are:

```text
MATERIALCHECK                 # frozen hashes, repeatability, animation, heap
MATERIALFRAMES                # 26 effects x 3 repetitions x 40 samples
DEMO materials                # all 26 effects, 5 seconds each (130-second loop)
DEMO fire|smoke|steam|acid|water|mercury|lava|wires
DEMO neon|led|spark|charged-metal|circuitry|rocket|pipe|chainlink
DEMO foam|powder|ice|wet-stone|rust|plant|fungus|mite
DEMO caustics|prismatic
SNAP <effect> 17              # read RGB565 pixels from LCD GRAM
MATERIALSTRESS 1800           # 30-minute gallery rotation; STOP ends early
```

`MATERIALFRAMES` separates cache preparation, raster time, LCD submission/wait,
total render-through-DMA completion and completion interval including a 1 ms
yield. It does not call LCD completion time the panel presentation rate. Use
`tools/capture.py` with explicit O2/O3 images to retain serial samples and
source/image hashes. `tools/screenshots.py` captures selected effects from LCD
GRAM; `tools/compare_screenshots.py` compares readback to the native RGB565
reference.

## Provenance and physical status

The visual reference is CyberSand's `godot/shaders/material_palette.gdshader`
and its flair map in `godot/scripts/material_appearance_lut.gd`, pinned to
read-only snapshot `5ae183cf2bce98fe667801a7b609a586bfc274be` and shader
SHA-256 `f686ca416b5b011751ddd5d38a24824742d01cb8d489b46710ee1f1fbb2a09c1`.
The reference cards record visual cues, portable equations, tests and
approximations. CyberSand's `LICENSE_STATUS.md` says no public license has been
selected for the original work. These are independent owner-directed
adaptations: no donor shader code was copied and the donor repository remains
unchanged.

## Physical baseline qualification

The 24-scene baseline is physically installed and qualified on the
owner-designated COM28 CYD (`ESP32-D0WD-V3`, revision 3, 240 MHz, 4 MB flash,
no PSRAM). The verified O3 application image is
`evidence/material-image-001/cyd-materials-o3.bin`, SHA-256
`0e43e973b37d1da66ac36906924fbd5f25f7b01a20b2d227033655604b6c481b`; its
source digest is `e95f0476d9ddccdd0493070703e6a0f32853053b9f7b949269b3569d3438f80b`.
The flash and capture receipts, raw serial evidence, O2/O3 packages, and exact
manifest remain under `evidence/material-image-001/`, `material-flash-o3.log`,
and the per-run folders below. The image belongs to the accepted materials
baseline source revision before the later acid, portrait, and Delta-V-inspired
candidates.

`MATERIALCHECK` passed all 24 deterministic/animated RGB565 checks with heap
integrity intact. `MATERIALFRAMES` collected 3×40 samples per scene and its
validated report is in `evidence/material-report-o3-001/`. Twenty-four LCD
GRAM screenshots and their raw RGB565 captures are in
`evidence/materials-lcd-o3-001/`; `tools/compare_screenshots.py` reports zero
different pixels for every one versus the native tick-17 image. These are
controller-GRAM readbacks, not photographs or a measurement of panel scanout.

The 30-minute `MATERIALSTRESS 1800` run completed 10,940 frames with no error
records. Heap integrity passed; free internal heap remained 148,472 bytes and
the largest block remained 110,580 bytes before and after. The reported
53,724-byte low-water value is the since-boot minimum, not the post-run free
heap. A post-stress `ID SELFTEST MEM MATERIALCHECK` receipt also passed.

This qualifies the original 24-scene O3 baseline. The caustics/prismatic
extension was then built at O2/O3, installed and physically checked. Its exact
source snapshot, image, serial measurements and LCD comparisons are preserved
under `evidence/material-caustics-prismatic-candidate-001/`. The O2 image
SHA-256 is `8907c5bfa64ee422ad2c26f09321c305300afacb983dd0df2381e4bc43b58783`;
O3 is `30cdaafd86caca8f97e09d8b046d7d3011926d4121476fc8e2d788dd49aa48b2`.
Build source digest is
`e77ab40b34d178212a552c3dc228adbf2f50a802c160ab2efd0b6baa23128fcb`.

The one-versus-two plume portrait steam comparison is preserved under
`evidence/material-steam-stream-ab-candidate-001/`. At row-4 DMA, 120 full
frames per variant gave 188,344 µs versus 196,009 µs raster medians (3.91%
faster for one stream) and 324,199 µs versus 331,854 µs full-frame medians
(2.31% faster). The second plume is removed, while field generation and shared
pixel work remain; the normal two-stream scene remains the default.

The plume-free portrait variants requested for smoke and steam are physically
auditioned in `evidence/material-vapour-fullscreen-candidate-001/`. Both O2/O3
builds pass. The O3 image was installed on the MAC-confirmed mission CYD; each
live mode ran for 20 seconds and its frame-17 LCD GRAM capture is preserved.
`MATERIALCHECK` and `MATERIALPORTRAITCHECK` passed for the unchanged defaults.
Matched mode-0 cohorts of 3×40 samples for all 26 effects were measured at
row-4, row-8, and row-16 on the same image. Median-of-effects full-frame p50s
were 143,138 µs, 154,570 µs, and 156,949 µs respectively; row-4 was 7.99% faster
than row-8 and 9.65% faster than row-16. Full per-effect rows and comparisons
are in `row-size-comparison-o3-mode0-002/`.

The row-4 O3 gallery then passed a 600-second `MATERIALSTRESS` rotation with
4,067 completed frames, no stop/error, `heap_ok=1`, 53,652 bytes minimum free
heap, 142,932 bytes free before versus 142,292 after, and the 110,580-byte
largest block unchanged. Post-reboot `SELFTEST`, `MEM`, all 26 material hashes,
portrait geometry/hash checks, and heap integrity passed. The test ended with
15 seconds of live fullscreen steam. Firmware SHA-256 is
`29716673baaafcbce7b8b6fa3106a66c0be98a413aad4c6e3b0662f767c5cd86`; its
source digest is
`53e9e7bd5e04e747500d89e964bb326f4ad09b4de7020c4406b7457f98df39c2`.

The follow-on fixed-field fullscreen experiment is physically audited under
`evidence/material-vapour-no-pan-candidate-001/`. Its O3 image
(`da053ca20b5aa31adf83dc62f41f625b75001cd9c34b0faa289f9982a1dc55f1`)
passes boot, memory, all 26 material hash, and portrait checks. For 3×40
row-4 frames, fixed-field smoke completed in 184,707 µs median versus 299,619 µs
moving (+38.35% service improvement); fixed-field steam took 190,099 µs versus
305,923 µs (+37.86%). The approximately 116 ms saving is field preparation:
raster time changed by less than 1% and slightly regressed, while submit/wait
was unchanged. This variant fixes the spatial texture and lets highlights
flicker in place, so it is an optional motion style rather than a default
quality-preserving kernel optimization. Four live 10-second scene auditions
and paired LCD GRAM captures completed; a separate long endurance run was not
performed for this experiment.

The owner rejected that first frozen-field treatment because it showed sparkle
flicker without a swirl. A corrected fixed-camera swirl is physically qualified
in `evidence/material-vapour-no-pan-swirl-candidate-002/`. The cached base field
is animated with a bounded two-axis Q8 domain warp; displacement fades across
the outer eight pixels and isolated soot/glint overlays are disabled. On the
O3 image (`3b1426f4f237942cc0ad11954c21bd212fb87736032962c6961c2db821207f49`),
row-4 DMA timing (3×40 frames per variant) gives median full-frame times of
298,944→195,631 µs for smoke and 306,949→197,206 µs for steam. These 34.56% and
35.75% service gains come from skipping ~116 ms of field preparation; raster
time rises slightly and LCD submit/wait remains ~17.5 ms. Ticks 17, 77, and 137
were captured from display GRAM: adjacent snapshots differ at 71,856/76,800 and
71,780/76,800 pixels, so the camera-anchored field visibly evolves instead of
only sparkling. Boot/self-test, 65,536-byte internal DMA allocation, all 26
material hashes, portrait validation, and heap integrity passed. The capture,
raw timing, source digest, firmware, and tick screenshots are preserved under
the candidate directory. The CYD was left running fullscreen steam swirl.

The acid redesign and normal portrait variants have physical LCD readback and
the portrait images match their native references. Delta-V world and standalone
cockpit scenes also have separate physical output, timing, and endurance
qualification recorded in `HANDOVER.md` and their candidate evidence folders.
