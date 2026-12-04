# VOXEL-WORLDS-001

**Scope:** three first-person voxel landscapes inside the independent Foundation
scene registry: Cloudsea Archipelago, The Amber Rift and Lumenopolis.

The renderer draws every output pixel directly at **320×240**. It uses an
indexed 8-bit working image and the shared RGB565 palette expansion; it does
not enlarge a low-resolution view. There are no text or benchmark overlays in
the scene image. The output remains the standard Foundation scene, palette and
parameter interface.

## Worlds

| Preset | Scene | Visual construction |
|---:|---|---|
| 0 | Cloudsea Archipelago | Seven separated floating mesas, stepped cliff shelves, occasional crystal peaks, a low drifting cloud bank and a low forward flight path through an island gap. |
| 1 | The Amber Rift | A winding 3-cell animated river, 2-cell dark wet banks, an alluvial floor, terraced canyon walls and a hazy outer mesa. |
| 2 | Lumenopolis | Coherent 8×8 building lots, broad orthogonal avenues, a civic plaza, ring roads, a central spire, stable lit windows and lane marks that converge toward the city centre. |

All scenes use the same classic-ESP32-friendly heightfield projection. Each
world has a 128×128 byte height map and a 4-bit material map; lighting is
derived from the neighboring heights while projecting. The camera advances
front-to-back through 168 depth samples per screen ray. The map wraps in both
directions and represents a repeating terrain tile. There are no overhangs or
caves: steep height changes against Air cells provide the floating island
edges.

## Controls

Use the Foundation UART protocol while the application is running:

```text
status
scene voxelworld
preset 0
palette 2
params 0.5 0.5
```

`preset 0..2` selects the world. Parameter X changes steering; parameter Y
changes altitude. The gallery uses palette 2 for Cloudsea, 1 for the Rift and
0 for Lumenopolis. `next` and `previous` navigate scenes; board touch navigation
uses the Foundation touch UI.

The native renderer can make exact-size previews from the repository root:

```powershell
build-voxel-worlds/Release/visions.exe render --scene voxelworld --preset 0 --palette 2 --frames 45 --out out/cloudsea.bmp
build-voxel-worlds/Release/visions.exe render --scene voxelworld --preset 1 --palette 1 --frames 45 --out out/amber-rift.bmp
build-voxel-worlds/Release/visions.exe render --scene voxelworld --preset 2 --palette 0 --frames 45 --out out/lumenopolis.bmp
```

The retained PNGs in [`previews/`](previews/) are exact 320×240 native-host
renderer output converted losslessly to PNG. They are not LCD captures.

### Native previews

![Cloudsea Archipelago, native-resolution host render](previews/cloudsea-archipelago.png)

![The Amber Rift, native-resolution host render](previews/amber-rift.png)

![Lumenopolis, native-resolution host render](previews/lumenopolis.png)

## Resource budget

| Allocation | Bytes |
|---|---:|
| Height map (128 × 128 bytes) | 16,384 |
| Packed material map (4 bits × 128 × 128 cells) | 8,192 |
| Native indexed projection (320 × 240 bytes) | 76,800 |
| **Scene Arena use** | **101,376** |
| Foundation scene Arena ceiling (144 KiB) | 147,456 |
| Remaining budget below that ceiling | 46,080 |

The 101,376-byte request is a single contiguous internal-SRAM Arena allocation.
On the first physical startup attempt, the previous 125,952-byte variant failed:
free internal heap was 236,700 bytes, but the largest block was only 110,580 B
after the display and DMA buffers. Packing the 10-value material enum to four
bits per cell and deriving lighting from the same height neighbours removed
24,576 Arena bytes without quantizing the native indexed frame. The redesigned
request leaves 9,204 B against that observed largest block; confirm the actual
largest block and live allocations again on hardware before accepting it.
Scene update/render timing, touch responsiveness and sustained cycling remain
physical qualification gates.

## Rendering refinements

The projection preserves native pixels while avoiding a variable integer
division for every depth sample. A 338-byte read-only Q16 reciprocal table covers
depths 2–168; bounded quotient correction restores exact C++ truncation toward
zero for positive and negative numerators. Materials that do not need vertical
elevation compute shade and distance fog once per visible voxel sample, then
fill its vertical span; the detailed path remains for canyon strata, lit city
windows and spire flecks. Avenue lane accents still apply only at the projected
surface edge. The 4-bit material packing and derived lighting preserve the
previous 8-bit output codes. These changes add no full-frame quantization.

Cloudsea's moving cloud veil is generated only over unoccluded sky in a bounded
108-row band. It uses two sine-table evaluations per eligible sky pixel and
adds no memory. Its actual frame cost still needs target timing; the upper bound
is 69,120 table lookups per Cloudsea frame before island occlusion.

The compact host frame hashes for seed `0x574f524c`, 45 scene updates, and the
gallery palettes (2, 1, 0) are `b6d8c0bd5f34813e`, `b3b8f0e652cb5d1b`, and
`c414961091d317b8`, matching the earlier 125,952-byte renderer exactly. New
state hashes are `097c03010e0b69bb`, `c1ae521386eae24f`, and
`f819baf20e0b1edb`. The exact render commands appear above; physical smoothness
and FPS are not inferred from these hashes.

## Build and qualification status

From the repository root:

```powershell
python -m platformio run -e cyd
cmake -S . -B build-voxel-worlds -G "Visual Studio 17 2022" -A x64 -DVISIONS_BUILD_TESTS=OFF
cmake --build build-voxel-worlds --config Release --target visions
```

The current target build is O2, classic ESP32 at the Foundation defaults of
240 MHz CPU and 40 MHz LCD SPI. Native rendering and the target compile confirm
the code is buildable. They do not qualify the physical frame rate, SRAM block
availability, animation quality on the ILI9341, or endurance. No FPS claim is
made for these worlds yet.

The existing 39-preset population qualification receipt predates this scene;
the new voxel worlds have not been included in that historical test cohort.

## Source

- Scene implementation: [`src/population/worlds.cpp`](../../src/population/worlds.cpp)
- Registry: [`src/population/population.cpp`](../../src/population/population.cpp)
- Arena contract: [`include/visions/scene.h`](../../include/visions/scene.h)
- Renderer gallery: [`tools/gallery.py`](../../tools/gallery.py)
