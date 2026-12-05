# Stormglass v2e — Polar Lead

**Status:** isolated prototype; not in the scene registry, not in a firmware image, and not physically qualified.

The only firmware-style scene source is [`src/stormglass_v2e.cpp`](src/stormglass_v2e.cpp). It exports `visions::population::makeStormglassV2e()` and deliberately does not add a registry entry. The host-only preview program is [`tools/render_preview.cpp`](tools/render_preview.cpp).

## Visual direction

Polar Lead is a low forward flight through a dark sea-ice channel. Eight separated, shallow floes alternate along the route. Their block-stepped brash rims and crevasses create lateral landmarks while gaps keep the view from turning into a continuous canyon wall. Water planes bend through a protected central lead. Two aurora curtains cross the sky: a broad, softly folded ribbon and a thinner higher strand. Their per-column shapes and colors are cached once per update, so drawing the background does not call the sine table for each pixel.

This scene is intentionally distinct from the other Stormglass prototypes: it uses separated ice pans and overhead aurora rather than a basalt reef canyon, offshore rock stacks, continuous wave walls, or a sunset window. The presets are **INK LEAD** (cobalt aurora), **BLUE RIBBON** (palette-driven cyan), and **ALPENGLOW CHANNEL** (warm aurora and ice highlights). The latter two colored looks use a small preset-specific RGB565 tint for aurora/ice; water and the rest of the scene continue to use the selected application palette.

`x` controls forward drift. `y` controls eye height from 23 to 37 world units. The existing horizon control contract is supported and clamps requested rows to 32–144. The preview has no text, HUD, scaling, or other overlays.

## Storage and per-frame work

The scene allocates exactly **101,376 bytes** from the arena:

| Buffer | Bytes |
|---|---:|
| 128×128 height map, 8-bit | 16,384 |
| 128×128 material map, 4-bit packed | 8,192 |
| Native 320×240 indexed image | 76,800 |
| **Total** | **101,376** |

The source asserts this exact arena use, a scene object smaller than 4,096 bytes, and a maximum projection of **52 depth samples × 320 columns = 16,640 height/material samples per frame**. The per-column loop can stop early when the projected terrain covers the view. The object holds 2,160 bytes of fixed sky/aurora column caches plus pointers and scalar state; the reciprocal table occupies 418 bytes of program data. The world map is built once at scene initialization; normal updates move the camera, update cached aurora columns, and reproject the indexed frame. No PSRAM, dynamic update-time allocation, secondary image, or background renderer is used.

If the engine supplies a compute executor, projection partitions columns among workers. Each worker writes a disjoint column range. Without it, the same path runs serially. The source is classic-ESP32-safe fixed-point/integer projection code; only the shared parameter normalization at the update boundary uses floats.

The projection bound is not an FPS result. LCD transfer, the ESP32 compiler/toolchain, scene transitions and sustained thermal/power behavior still need target measurement.

## Native build and previews

The scene and preview harness were compiled together with MSVC 19.38 using C++17, `/O2`, `/W4`, `/EHsc`, and `/fp:precise`; the build completed without warnings. This is a host build only. It does not validate the classic ESP32 toolchain or firmware integration.

From the repository root, after initializing the Visual Studio Build Tools environment, build with:

```powershell
cl.exe /nologo /std:c++17 /O2 /W4 /EHsc /fp:precise /I include `
  /Fo:experiments\voxel-worlds-003\prototype-stormglass-v2x\build\ `
  experiments\voxel-worlds-003\prototype-stormglass-v2x\tools\render_preview.cpp `
  experiments\voxel-worlds-003\prototype-stormglass-v2x\src\stormglass_v2e.cpp `
  src\population\sine.cpp src\app\palette.cpp `
  /Fe:experiments\voxel-worlds-003\prototype-stormglass-v2x\build\render_preview.exe
```

The host harness renders at native 320×240 with the application Tidal palette after 90 updates for each preset. Pass an optional final argument to select a live horizon row (32–144); omit it or pass `-1` for the scene default. It writes PPM output. For example:

```powershell
build\render_preview.exe 0 90 build\low-horizon.ppm 32
ffmpeg.exe -hide_banner -loglevel error -y -i build\low-horizon.ppm evidence\previews\low-horizon.png
```

Host-rendered default-horizon PNGs are previews, not LCD screenshots:

| Preset | Preview | State hash after 90 updates |
|---|---|---:|
| Ink Lead | [`evidence/previews/ink-lead.png`](evidence/previews/ink-lead.png) | `9792378994869701723` |
| Blue Ribbon | [`evidence/previews/blue-ribbon.png`](evidence/previews/blue-ribbon.png) | `9329768592028683965` |
| Alpenglow Channel | [`evidence/previews/alpenglow-channel.png`](evidence/previews/alpenglow-channel.png) | `6534418621556387376` |

The harness also reports arena use for each preview: `101376/101376` bytes. The hashes document deterministic host runs for this source and harness; they are not firmware identity hashes.

Both supported horizon endpoints were also rendered for Ink Lead on the host. The previews show no wrapped aurora band or malformed background at rows 32 and 144; these endpoint renders are temporary build artifacts and do not qualify target behavior.

## Remaining qualification

- Build the scene with the mission's classic ESP32 toolchain after integration, then confirm flash and linker headroom.
- Register only in a temporary candidate build and render all presets at native resolution. Check floe spacing, route continuity, horizon extremes and all eye-height values on the display.
- Compare serial and dual-core output/state behavior under the actual compute executor.
- Measure isolated projection time, full frame time and LCD presentation time on the mission CYD. Repeat under sustained load and record the exact binary/source fingerprint.
- Review whether the layered aurora reads as flowing curtains on the LCD at normal viewing distance; the host preview shows its current discrete palette steps clearly.

No board, COM port, OTA slot, shared registry or firmware source was changed as part of this prototype.
