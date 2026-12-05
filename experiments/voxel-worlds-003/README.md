# Voxel Worlds — iteration 003

This folder gathers independent visual, algorithm and target-feasibility studies
that extend the registered voxel worlds. The current mission image contains
Stormglass Reach, corrected Verdant Sink, Citadel Pass, and Stormglass v2a/v2b.
Host renders, source-level operation counts, target builds and physical evidence
are identified separately. A host preview is not a CYD performance result.

## Active studies

| Study | Technique | Current evidence | Target status |
|---|---|---|---|
| [Polar Aurora](prototype-polar-aurora/README.md) | Three 2x2-cell translucent voxel curtains over stepped ridges; 16-color palette and indexed blend LUT | Native 320x240, 96-frame loop; exact byte comparison against the original compositor shows a 75% reduction in blend LUT reads | Host-only; no ESP32 port or physical timing |
| [Solar Flux](prototype-solar-flux/README.md) | Centered radial convex voxel photosphere with warm world-anchored filaments | Native 144-frame orbit; starless black field; irregular independent filament spans, lifts and bends | Host-only; no ESP32 port or physical timing |
| [Solar Flux Hybrid](prototype-solar-flux-hybrid/README.md) | Cropped globe with voxels both behind and in front of the limb | Native 24-frame orbit and contact sheet; a distinct limb-occlusion composition test | Host-only; no ESP32 port or physical timing |
| [Squallglass rough ocean](prototype-rough-ocean/README.md) | Five-wave heightfield, column projection, broken foam and moving cloud bands | Exact split-Q15 projection preserves pixels; approximate Q12 path changes under 0.25% of gallery pixels | Exact and approximate paths build for CYD; no physical performance qualification yet |
| [Dense Canopy](prototype-dense-jungle/README.md) | Dense foliage corridor; optional sprite atlas and voxel-column branch | Host animation and work-count studies | The eight-band voxel map exceeds the current 101,376-byte scene arena by 16,478 bytes |
| [Echo Caldera](prototype-echo-caldera/README.md) | Heightfield crater, caverns and reflective channels | Host animation and source-level resource estimate | Not ported; the direct array estimate fills the current arena with no headroom |
| [Rift Causeway](prototype-rift-causeway-23fps/README.md) | Three native 320×240 fault-canyon routes with bounded voxel ray marching | Accepted framing remains horizon row 72 and ray distance 96; paused row control reprojects without advancing; default pixels match the prior baseline | Registered and included in the O2 OTA target build; physical timing pending |
| [Canopy Voxel](prototype-canopy-voxel-23fps/README.md) | Low forest flythrough with pre-baked native-size sprite tiers over a stepped voxel creek | Accepted framing remains horizon row 54, terrain depth 32, tree cutoff 31; exact-output projection removes up to 9,920 variable divides per frame | O2 target build installed; preset 0 physically timed in three matched horizon cohorts; other presets pending |
| [Solar Flux voxel](prototype-solar-flux-voxel-23fps/README.md) | Centered convex starless solar globe with four animated filaments | Three presets, bounded path work, centered default; paused row control changes aim without advancing orbit | Included in O2 OTA build; three presets across auto/42/32 measured in the 12 FPS camera sweep |
| [Live horizon control](evidence/horizon-live-control-001/README.md) | Optional global view-row control, scene-local cached reprojection, `horizon auto` defaults | Native 22/22 CTest; earlier Canopy timing A/B plus 99 later framing cohorts | Auto/42/32 produced distinct software frame hashes in every group across six voxel families; no LCD GRAM readback |
| [Skyreef / Cloudreef Run](prototype-skyreef-performance-001/README.md) | Low flyover among floating mesas and cloud decks | 101,376 B arena; 14,080 max projection samples; 3×180-frame native parity cohorts | v002 broadens the mesas and adds a bounded cloud gap; native and Xtensa syntax checks pass; target integration and >28 FPS physical qualification remain open |
| [Saltglass Dunes](prototype-saltglass-dunes-001/README.md) | Low flight through terraced salt valleys with three palettes | 101,376 B arena; 11,520 maximum visits at depth72; native serial/four-thread parity and route-wrap checks pass | Historical installed image and physical campaigns remain exact to their recorded hashes; depth48/56/72 showed no meaningful complete-frame FPS gain. The current board runs the Stormglass v2 image |
| [Abyssal Archive](prototype-abyssal-archive/README.md) | Low-camera flooded voxel nave with an aisle, piers and broken vault ribs | 101,376 B arena; 15,764 max projection samples; division-free Xtensa check | Strong host scene and three palettes; wrap-adjacent silhouette checks remain open; >28 FPS remains unverified |
| [Stormglass v2 derivatives](scene-candidates-12fps-001/README.md#stormglass-derivatives) | v2a breached basalt sea wall and v2b crossed-swell open-ocean trough | Three palettes each; bounded 101,376 B scene arenas; serial/parallel native parity | Both integrated; window and stream: 36 cohorts / 3,456 samples; all meet 12 FPS; maxima 50,220 / 49,306 µs |
| [Original 12 FPS scene candidates](scene-candidates-12fps-001/README.md) | Stormglass Reach archipelago, corrected Verdant Sink jungle creek and refined Citadel Pass | Native 320×240 previews and bounded work; integrated O2 image; 27 physical cohorts / 2,592 samples on the earlier exact app | All three passed 12 FPS on their qualified image; repeat qualification on current Stormglass v2 image remains open |

## Research notes

- [Cross-review round 003](research/cross-review-round-003.md) records visual,
  memory and implementation reviews, with the Polar Aurora compositing study.
- The new stretch-target prototypes have a [comparative review](prototype-abyssal-archive/cross-review/skyreef-saltglass-review-001.md),
  plus [Skyreef review notes](prototype-saltglass-dunes-001/cross-review/skyreef-round-1.md)
  and [Saltglass review notes](prototype-skyreef-performance-001/cross-review/saltglass-dunes-review-001.md).
  Round-1 refinements are underway; both reviews found valuable geometry/route
  improvements before target integration.
- [Ocean exact split-Q15 projection](research/ocean-ray-split32-001.md) records
  the exact 32-bit arithmetic candidate, parity campaign, raw evidence and
  CYD target build.
- [Ocean Q12 ray projection](research/ocean-ray-q12-001.md) records the
  separate approximate projection path and why it remains opt-in.
- [Solar and ocean review notes](research/review-ocean-from-solar.md),
  [hybrid solar review](research/review-solar-hybrid-from-ocean.md), and
  [projection optimizer review](research/projection-optimizer-review.md)
  preserve earlier findings and dispositions.
- [World projection and raster optimization](research/worlds-optimization-001.md)
  records signed reciprocal, precomputed material and strided-store
  experiments. Exact-output native checks and the classic ESP32 compile pass;
  no physical speedup has been measured.
- [Serial OTA loader qualification](serial-ota-prototype/QUALIFICATION.md) and
  [voxel physical results](research/ocean-ray-physical-ab-001.md) cover the
  installed resident updater, COM28 identity gate, 27-case scene baseline,
  exact ocean-kernel A/B and 30-case Voxelworld pipeline sweep.

## Camera and physical-performance updates

The mission CYD is the only physical target. The active owner-approved scene
floor is 12 FPS on every measured frame: maximum inter-present interval
83,333 µs, with repeated 96-frame cohorts per preset. Earlier 20/28 FPS
figures remain stretch goals or historical results. The baseline found best-case median intervals
near 47 ms for Voxelworld preset 2, 50 ms for Tidelock preset 1, and 74 ms for
Squallglass preset 0. Voxelworld preset 1 remained near 54 ms even after its
raster work fell below 5 ms, so simulation/presentation overlap remains an
important limit.

The owner accepted the forest camera look. Canopy shortens terrain depth from
36 to 32 cells, tree cutoff from 35 to 31, and moves its horizon from row 60 to
54. It keeps native 320×240 rendering, shows more foreground terrain and
reduces bounded far-field work; its preview is retained as `evidence-native-011`.
Canopy preset 0 now has three matched physical auto/row-54 pairs: the worst
interval was 43.205 ms (about 23.15 FPS), with no sample over the accepted
50 ms floor. The other Canopy presets remain unqualified. Rift's shorter
row-66/depth-80 audition made the orange, blue and magenta presets read worse,
so its source was restored to row 72/depth 96. The rejected comparison remains
under `generated-iso-v1/`; it is not the selected camera. Solar Flux keeps the
user's centered, forward-facing orbital framing. Rift and Solar Flux physical
timing remain pending.

The shared serial command `horizon ROW` sets a live row override from 32 to
144; `horizon auto` returns each scene to its own default. It applies to the
camera/projection scenes `voxel`, `voxelworld`, `tidelock`, `squallglass`,
`canopy`, and `riftvoxel`. `solarflux` has no literal horizon, so it uses row 88
as neutral aim and translates its centered globe by `ROW - 88` native pixels.
Screen-space 2D scenes accept the global setting but ignore it.

The implementation adds one optional row value to the shared frame/render
contexts and one no-op-by-default view-change hook. A changed row triggers one
cached reprojection; it does not advance the camera, orbit or simulation, so it
also works while paused. Selecting another scene preserves an explicit row.
There are no new image buffers or per-pixel control lookups in 2D scenes.
Native checks exercise rows 32..144, default restoration, paused updates and
2D invariance; all 22 CTest cases passed. The O2 resident-updater image is
physically installed and VALID. Three paired 96-frame Canopy preset-0 cohorts
found equal software frame/state hashes for `auto` and row 54 and maximum
intervals of 43.205, 43.142 and 43.143 ms for the default, and 43.135 ms in
each explicit-row cohort. Median differences were only 13–21 µs. The physical
panel has no GRAM readback, so visual pixel equivalence is not claimed. See
[the detailed physical report](evidence/horizon-live-control-001/README.md).

## Historical Saltglass integration and physical campaign — 2026-12-04

Saltglass Dunes is now registered as `saltglass` in the experimental OTA
firmware. Native qualification passed **22/22** CTest cases and the O2
`cyd-serial-ota-experimental` image was installed on mission CYD COM28
(MAC `b8:bb:11:82:b2:24`). The installed app SHA-256 is
`ffb3af56f7e594b4643d53b69488b45b03b1e3b43104cd4d36dca3abca7e9110`; its
full source-tree SHA-256 is
`463d618337ee76dae45b0cf6e92d451705076c8563bbebf2bc2d3e7d6e73eb1d`. The
running/selected slot is `0x190000`, and post-install status reports VALID
(`image_state=2`), matching MAC and source fingerprint. The one-shot startup
`ota_self_test` event was not captured; this gap is retained in the
[integration milestone](evidence/voxel-scene-29fps-001/integration-progress-001.md).

The corrected physical smoke cohort measured Saltglass preset 0 at
`(0.5, 0.5)`, window transport, 16-row strips and parallel compute. All 96
intervals exceeded the 35,714 µs strict >28 FPS limit: median 38,032.5 µs,
p95 38,099 µs and maximum 38,132 µs. The completed **180-cohort** campaign
measured three presets, five parameter points, both transports and six repeats
per configuration (17,280 frames): every sample missed >28 FPS and none
exceeded the 20 FPS floor. Overall median/p95/max were 37,014/38,081/38,192 µs;
stream median was 37,000 µs versus 38,022 µs for window transport. This is a
timing result, not a physical pixel readback. Raw UART, full samples and
reproducible analysis are linked above.

The first capture attempt's invalid `model default` command is preserved as a
failed run, not counted as timing evidence. The corrected capture adapter
omits that unsupported command and rejects an untagged firmware error
promptly. The directory named `voxel-scene-29fps-001` is the historical
commissioning ID. The former >28 FPS and 20 FPS goals are historical; the
active owner-set acceptance floor is 12 FPS (every interval ≤83,333 µs).

The leading quality-neutral optimization hypothesis is to byte-swap the next
free RGB565 DMA strip while the previous strip is in flight, hiding the
measured serial conversion behind transfer ownership. The first implementation
review estimates about 2.8 ms of currently serialized conversion against a
~2.25 ms overlap window; SRAM contention and real timing must be measured. See
the [Saltglass optimization review](prototype-skyreef-performance-001/cross-review/saltglass-integrated-optimization-review-001.md).
This is a hypothesis, not a demonstrated speedup.
The [whole-day voxel work ledger](evidence/voxel-day-20261204-001.md) also
indexes the earlier horizon, ocean, pipeline and loader campaigns, scene
development and the newly identified native-only worlds optimization work.

## Evidence boundary

Skyreef and Abyssal Archive remain isolated native experiment prototypes;
they have not been registered in firmware or physically tested on COM28.
Saltglass is integrated and physically exercised as described in its historical
reports. The earlier stretch target was **strictly over 28 FPS** per sample;
the acceptance limit was 35,714 µs on every sample of repeated 96-frame cohorts.
The corrected trio's physical qualification applies the 12 FPS floor to its
exact earlier image. The physical capture tool also sweeps `window` and `stream` transport and
parameter endpoints. As an interface estimate, one native RGB565 frame is
153,600 bytes; at an ideal 40 MHz serial pixel clock, that is 30.72 ms of wire
time before controller gaps. This leaves roughly 4.99 ms of non-overlapped
work budget for 28 FPS. In the physically exercised Canopy presenter, 576
samples measured a 34.688 ms median presentation time (34.550 ms fastest),
already near the 35.714 ms target interval before scene work is counted. These
figures are from another scene and cannot predict these prototypes; they show
why full-frame transfer and pipeline scheduling need direct A/B testing.

The current mission image and physical measurements are in the [Stormglass v2
qualification report](evidence/voxel-scene-29fps-001/stormglass-v2-install-001/physical-qualification-001/PHYSICAL-RESULTS-001.md)
and its [window/stream A/B report](evidence/voxel-scene-29fps-001/stormglass-v2-install-001/transport-stream-ab-001/PHYSICAL-TRANSPORT-AB-001.md).
The O2 app SHA-256 is `0d65a6a28662344d7052d944742bc15d22e73be358cf75c6ae69a24bf91ea132`,
source tree `0ce3c10c0b5e04fa670dfd4504b71fa00b45d4f6a7b8e73fd951768e31bd7a51`,
running/selected at `0x190000` and VALID. V2a/v2b have 18 cohorts / 1,728
full-frame samples per transport; window/stream maximum intervals are
50.220/49.306 ms (19.91/20.28 FPS). Every sample met the 12 FPS floor. Stream
mode retained matching seeds and final frame/state hashes
and improved median/p95/max in all six scene/preset groups. Mean rates rose
from 21.562 to 21.890 FPS for v2a, and 20.443 to 20.682 FPS for v2b. The CYD
is left animating v2a with stream selected; the owner praised the Stormglass
appearance. The original trio's results remain bound to its earlier exact app
hash and have not been repeated on this image.

The one-shot startup `ota_self_test` event was not captured during installation.
Read-only status and repeated tests show the image is ready and VALID but do
not substitute for that startup telemetry. The panel has no LCD GRAM readback,
and these repeated runs are not long-term endurance evidence.

The earlier Saltglass depth48/56/72 and 99-cohort framing evidence remain
valid for their recorded images and settings; those builds are not currently
installed. The capture folder's earlier 28 FPS stretch metric is historical
metadata. The later trio analyzer computes the requested 12 FPS limit directly
from the raw interval samples.

## Qualified resident serial updater

The [current updater guide](serial-ota-prototype/QUALIFICATION.md) and
[review/physical report](research/serial-loader-review-001.md) document the
finished COM28 migration, corrected receiver, first-frame confirmation,
physical rejection/rollback, measured host transport fix and raw evidence.
Candidate 006 is the qualified normal image; older checkpoints are historical.
