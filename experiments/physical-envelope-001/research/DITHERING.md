# Dithering candidates for classic ESP32 CYD

Research/design checkpoint, 2026-11-30. **All proposed dithering kernels and target timings below are NOT RUN.** This review changes no firmware. The current seven compositor scenes, 1/2/4/8 modifier planes, LCD readbacks and existing performance evidence remain separate controls.

## Sources and scope

Read the user-supplied [Tanner Helland article](https://tannerhelland.com/2012/12/28/dithering-eleven-algorithms-source-code.html), including its algorithms and implementation cautions. The web fetch returned403; a normal read-only HTTPS request with a browser User-Agent retrieved the complete article. Retrieved HTML SHA256: `7b41b0f8df9711a446ee5e915a1b085a05d443a8fab24b2655cfde3cca019bfa`. HTML includes dynamic material, so this hash identifies this retrieval rather than a permanent edition. Its text/images are CC BY-SA4.0; this note supplies an original engineering design and links rather than copying its code or images.

The article covers nine diffusion variants plus Bayer4x4/8x8. Floyd–Steinberg sends error to the right and next row with weights7/16,3/16,5/16,1/16. Sierra Lite uses three recipients with denominator4. Atkinson propagates only6/8 of error; JJN/Stucki reach two future rows. Rounding, color space, traversal and preprocessing affect the result. Its desktop image-quality preference does not establish a CYD speed or visual winner. [Helland](https://tannerhelland.com/2012/12/28/dithering-eleven-algorithms-source-code.html)

For a second family, [Christoph Peters](https://momentsingraphics.de/BlueNoise.html) supplies tiled precomputed blue-noise ranks and discusses their distribution, isotropy and tiling. His generator is [pinned at03147ffd](https://github.com/MomentsInGraphics/BlueNoise/blob/03147ffd50f97c500913cf84031b4cfa6648db78/BlueNoise.py), with [CC0 license](https://github.com/MomentsInGraphics/BlueNoise/blob/03147ffd50f97c500913cf84031b4cfa6648db78/LICENSE). Generate assets offline; record seed, generator revision, dimensions, rank histogram and emitted-byte SHA256. Blue noise is a spectral property; a hash or PRNG stream alone does not establish it.

[NVIDIA's authors](https://developer.nvidia.com/blog/rendering-in-real-time-with-spatiotemporal-blue-noise-textures-part-1/) distinguish spatial/temporal blue noise from independent frames and generic3D noise. Their demonstrated temporal convergence uses filtering/TAA; this lab has no such accumulation. Relevant source is [STBN SDK48b2839e](https://github.com/NVIDIAGameWorks/SpatiotemporalBlueNoiseSDK/tree/48b2839e4d8b7f0202ac72c6b0ae720d235a5b8b). An animated threshold on this LCD needs its own flicker/motion assessment; those demonstrations do not prove a benefit here.

## Where dithering belongs

The LCD still receives RGB565. RGB222, ARGB1555 and packed1bpp are source/state representations; dithering can improve their quantization or coverage appearance, but does not reduce the existing full-frame SPI payload. At40MHz,153600 bytes alone occupy30.72ms, before protocol/setup. Dither during source quantization or mask construction, before expansion/modifier application and final wire-byte swap.

Do not add noise after expanding already quantized RGB222 and describe it as recovering lost detail. Preserve higher-precision procedural channels until quantization, or retain a higher-precision source control. Likewise an existing binary alpha or modifier plane contains no fractional coverage to recover.

| Representation | Proposed insertion | Contract requiring a separate named workload |
| --- | --- | --- |
| RGB222 color | Choose adjacent representable channel levels from a higher-precision field | Preserve actual expansion levels, endpoints and monotonicity |
| ARGB1555 | Quantize source RGB to5bits; independently threshold a fractional coverage field into alpha1 | Spatial coverage approximates transparency over an area; each pixel still skips or replaces |
| Full RGBA2222 | Choose neighboring alpha levels0,1/3,2/3,1, or dither RGB independently | Keep channel-floor compositing reference and fixed rounding contract |
| RGB222 half/black controls | Dither color or explicitly designated fractional coverage only | A3 means forced black, not an extra opacity level |
| RGB222 invert controls | Dither color or a new fractional modifier-enable field | A3 means base XORffff; do not quantize it as opacity |
| Actual1bpp modifier layers | Generate each packed plane from coverage(x,y,layer) versus threshold | Ordered invert/shade/tint/XOR remain ordered; averaging modifiers is not ordinary alpha blending |

For channel value `v` between actual decoded adjacent levels `L,H`, select `H` when `2*K*(v-L) >= (2*rank+1)*(H-L)`, otherwise `L`, with rank0..K-1. Clamp endpoints and define this tie rule in both oracle and target. All terms fit bounded32-bit integers for8bit channels and K<=4096. RGB565 red/blue RGB222 levels are0,10,21,31; green levels0,21,42,63. Use these actual levels rather than assuming equal red/blue gaps. A small channel-to-lower-level/residual LUT is another competing implementation, not an assumed optimization.

For a1bpp coverage numerator `a` in0..255, force0->off and255->on; use the same midpoint-rank comparison against255 for the interior. Give different layers/channels reproducible threshold offsets or separately generated ranks, then measure correlation/striping. Do not claim translated copies are independent blue noise.

## Bounded candidates and derived storage

These are proposed payloads, not allocator measurements. Existing two RGB565 DMA tiles reserve20480B; current active full-screen mask planes cost9600B each independently of threshold tables.

| Candidate | Constant threshold payload | Extra working state | Scheduling implications |
| --- | ---: | ---: | --- |
| No dither, nearest level | 0B | 0B | Control |
| Bayer4x4 /8x8 | 16B /64B uint8 ranks | 0B | Absolute x,y lookup; disjoint tiles/cores and partial updates agree |
| Tiled blue-noise16x16 /64x64 | 256B /4096B uint8 thresholds | 0B if read from flash | A8 ranks repeat across larger table; verify histogram and thresholded spectra |
| Full16bit rank64x64 | 8192B | 0B if read from flash | Higher rank precision; compare byte table before paying bandwidth/storage |
| Sierra Lite /Floyd–Steinberg RGB, simple two-row ring | 0B | 3864B:2*322*3*sizeof(int16_t) | Sequential carry; includes one-pixel halo; proof of numeric bounds still required |
| Two-future-row RGB diffusion, simple three-row ring | 0B | 5832B:3*324*3*sizeof(int16_t) | Two-pixel halos, more stores/dependencies |
| Optional64x64x8 temporal threshold slices | 32768B uint8 | frame index only | Explicit offline sequence; test cache pressure and actual cadence |

Flash tables and optional internal-SRAM copies are competing strategies. Report rodata, actual allocation capabilities/free/largest and transfer/compute times; do not silently count flash constants as internal heap or assume they are always cache-resident. A Bayer row expanded into32bit masks is a useful special case for constant coverage: it can feed the existing packed modifier path with full-plane storage or tile-local generation, but those memory designs must be benchmarked separately.

Use absolute logical coordinates, including y within the full frame, for stateless thresholds. Anchoring at tile-local y makes rows4/8/16 and split-core schedules draw different pictures. For a moving sprite, name whether thresholds are screen-anchored or sprite-anchored: the two produce different motion textures.

Diffusion must carry accumulated error across every tile boundary and process rows in a defined direction. Two independent half-tile workers cannot reproduce the same full-width/row-dependent reference simply by resetting their error buffers. A first implementation should serialize diffusion while allowing DMA overlap; a later two-core experiment could parallelize source generation before a single diffusion consumer. Serpentine traversal mirrors weights and halos on alternate absolute rows. Frame start resets state; partial rectangular updates need a defined incoming boundary state or a full dependent recomputation.

Use explicit signed fixed-point arithmetic and a documented rounding function. Negative error shifted right is implementation-sensitive in portable C++; avoid assuming it equals truncating division. Clamp only at the specified quantization stage, prove accumulator bounds, and run sanitizers with extremes/long ramps. int16 state above is a budget candidate; widen to int32 if the chosen error scale or conservation scheme needs it, doubling those row-state payloads.

## Proposed next-session qualification, NOT RUN

1. Implement independent scalar oracle plus Bayer4/8,64x64 byte blue-noise, Sierra Lite and Floyd–Steinberg competitors. Begin with static thresholds; leave temporal as a separate optional experiment. Pin threshold assets and all rounding, traversal and endpoint rules.
2. Quantize identical ramps, radial gradients, plasma/interference fields, moving translucent disk edges and fractional modifier masks. Compare high-precision RGB565 reference, undithered low-bit source and each dithered variant. Keep the seven current scenes as regression controls; do not change their semantics in place.
3. Isolated kernels: precomputed channels/coverage,320x8 and320x16,256samples*3reps; separately time source+quantize+pack, threshold-table generation/loading, plane generation and packed apply. Use identical inputs/phases for scalar/fast exact comparisons. Distinct algorithms are quality alternatives and must not be required to share output hashes.
4. Displayed frames: rows4/8/16, wait-each/pipeline, MODE2 single-core and MODE3 only for independently reproducible stateless candidates;40samples*3reps and at least two fresh boots. Include quantization and plane fill in complete-frame timing. Record frame, compute, fill, submit+wait, completion interval, worker high-water and actual memory. Freeze one image before comparison.
5. Correctness: all quantizer endpoints, tie cases, channel levels, coverage0/255, odd lengths and offsets, in-place contracts/guards, frame phases0/1/17/255/65535, whole-frame versus all tile/worker partitions. Diffusion whole-frame and tiled streaming must match including state crossings. Verify LCD GRAM against native references using SNAP, extending the existing whitelist only in a later separately reviewed firmware change.
6. Quality: record per-channel mean bias, RMSE, local-window average error, edge behavior and thresholded noise spectrum on host. Compare static and moving LCD footage/owner review at actual completion cadence. A frame17 GRAM readback proves stored pixels, not temporal stability, scanout or perceived flicker. Temporal tests additionally log presented timestamps/dropped cycles and frame sequences.
7. Repeat selected workload under bounded endurance, STOP and post-run integrity/oracle checks. Adopt only after both computational cost and visual result justify it. No extra networking, audio, overclocking or full RGB framebuffer is required by this proposal.

The first engineering candidate is Bayer8 because its64-byte table and stateless absolute coordinates fit the current tile/dual-core contract directly. Blue noise is the next quality alternative. Diffusion is a useful quality control with explicit sequential-state cost. This is a proposed test order, not a target performance ranking.
