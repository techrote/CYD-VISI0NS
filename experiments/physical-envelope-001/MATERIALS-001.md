# CYD materials 001 — CyberSand inspired visual suite

This independent continuation preserves the finished **OILSLICK** work and adds
24 standalone, full-screen RGB565 material interpretations for a classic ESP32
CYD. They reproduce visual cues and motion, not CyberSand's world simulation,
material state, alpha pipeline or lighting model.

## Scene set

| Serial scene | Appearance | Frame 17 FNV-1a, RGB565 little-endian | Shared cached state |
|---|---|---:|---:|
| `DEMO fire` | Tapered rising tongues, embers and a hot core | `4d7cb600` | thermal, 9,882 B |
| `DEMO smoke` | Dark billowing plume, curled rims and soot | `ffda810b` | vapour, 38,967 B |
| `DEMO steam` | Two pale swaying plumes, pearl ridges and glints | `42308b82` | vapour, 38,967 B |
| `DEMO acid` | Toxic green rolling contours, bubbles and fizz | `57068258` | liquids, 19,772 B |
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

The six independent cache payloads sum to **92,245 bytes**. On target, the
signal and nature families share one lazily allocated **9,882-byte** field
workspace, so the active cache payload is **82,357 bytes**. This keeps both
eight-scene portfolios within the classic CYD's internal memory without
reducing their field resolution. The linker RAM figure, driver/DMA allocations,
current/largest free internal heap and heap integrity are measured separately;
the workspace comes from heap after its first use. Kernels render directly
into the caller's RGB565 tile. Tested host crops and tiles reproduce full-frame
pixels.

## Preview and evidence

![Native host RGB565 preview of all 24 material scenes](evidence/material-gallery-002/materials-contact.png)

The contact sheet and per-effect GIFs under `evidence/material-gallery-002/`
are decoded from the 24-tick host RGB565 sequence in
`evidence/material-native-002/`. They demonstrate the animation and provide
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

The six independent C++11 checkers are `tools/material_thermal_check.cpp`,
`material_vapour_check.cpp`, `material_fluids_check.cpp`,
`material_wires_check.cpp`, `material_signal_check.cpp` and
`material_nature_check.cpp`. Each is run at O2 and O3 with ASan/UBSan in the
materials workflow.

To regenerate the full gallery in WSL (the output directories must exist):

```bash
cd /mnt/c/cyd-diviner/CYD-VISI0NS-materials-001/experiments/physical-envelope-001
g++ -std=c++11 -O3 -Wall -Wextra -Werror -fsanitize=address,undefined \
  -fno-omit-frame-pointer src/material_dispatch.cpp src/material_thermal.cpp \
  src/material_vapour.cpp src/material_fluids.cpp src/material_wires.cpp \
  src/material_signal.cpp src/material_nature.cpp tools/material_gallery.cpp \
  -o /tmp/material_gallery
/tmp/material_gallery evidence/material-native-002
python tools/material_gallery.py --input evidence/material-native-002 \
  --output evidence/material-gallery-002
```

## CYD commands

The materials image keeps the oil commands. New commands are:

```text
MATERIALCHECK                 # frozen hashes, repeatability, animation, heap
MATERIALFRAMES                # 24 effects x 3 repetitions x 40 samples
DEMO materials                # all 24 effects, 5 seconds each (120-second loop)
DEMO fire|smoke|steam|acid|water|mercury|lava|wires
DEMO neon|led|spark|charged-metal|circuitry|rocket|pipe|chainlink
DEMO foam|powder|ice|wet-stone|rust|plant|fungus|mite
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

Native checks and target-build results are recorded in `HANDOVER.md`. Until an
explicit COM28 installation and physical audition are logged, physical status
is **NOT RUN** for every new scene.
