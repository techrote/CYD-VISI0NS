# CyberSand oil — swirling marbled film

**Retrieval tags:** oil shader, CyberSand, swirl_field, value noise, FBM,
domain warp, thin-film interference, iridescence, curved contours, slow eddies,
RGB565, fixed-point port.

## Source and scope

The source model is CyberSand's
[`godot/shaders/material_palette.gdshader`](https://github.com/techrote/cybersand/blob/main/godot/shaders/material_palette.gdshader):
the oil `flair == 13` branch and its `cheap_hash`, `value_noise`, `fbm3`,
`swirl_field`, and `field_contours` helpers. Reviewed Git blob:
`e6e44669ac248b103623d934497ab2a4756cb113`. The URL follows mutable `main`;
the blob identifier records the content reviewed for this port.

The local read-only build snapshot `C:/cybersand/EXPLORE-001-5ae183cf` identifies
source commit `5ae183cf2bce98fe667801a7b609a586bfc274be`; its shader file
SHA-256 is `f686ca416b5b011751ddd5d38a24824742d01cb8d489b46710ee1f1fbb2a09c1`.
The relevant helper/oil equations agree with the reviewed blob. The oil branch
is near line 1169 and swirl helper near line 132 in that local snapshot.

The donor's `LICENSE_STATUS.md` says no public license has been selected for
original CyberSand work. This is an owner-directed local adaptation, with the
donor unchanged. Preserve that source/provenance boundary in another port.

This model is decorative presentation. It does not advect liquid state or
solve thin-film optics. Its motion comes from deforming domains, correlated
colour, and curved narrow contours.

## Visual fingerprint

Look for a dark charcoal grey-purple body with smooth, continuously bending
marbled regions. Narrow cyan/green, magenta and amber film edges follow the
same geometry. Colour pools curl and divide as two scales of eddies evolve.
Large regions remain subdued; contours carry most of the colour. Straight
diagonal bands, uniformly scrolling stripes, framewise noise reshuffles, or
palette motion disconnected from shape indicate that the model has changed.

At donor spatial scale, a 320x240 fullscreen specimen contains many fine curls.
Enlarging logical pixels 2–4x makes individual pools clearer on CYD. The owner
responded “WOW” to the host reference at 3x scale during this session. That is
a reference preference; physical acceptance belongs to the target run record.

## Coordinates, time, and scalar helpers

`p` is a 2D logical material-pixel coordinate. `t` is elapsed presentation time
in seconds. Use explicit time for deterministic captures and derive it from
elapsed time in live ports so animation speed survives frame-rate changes.
The oil rate is `r = 0.057` in the phase units below.

Definitions: `fract(x)=x-floor(x)`, `mix(a,b,f)=a+(b-a)*f`, and
`smoothstep(a,b,x)=q*q*(3-2*q)` with `q=clamp((x-a)/(b-a),0,1)`.
Apply these independently per component for vector arguments.

The original appearance hash replicates `(x,y)` to `(x,y,x)`, takes fractional
parts after multiplying by `0.1031`, adds a dot product with the cyclically
shifted vector plus `33.33`, and returns the fractional part of
`(first+second)*third`. This arithmetic hash is for appearance; floating-point
evaluation can change the exact noise realization across renderers.

**Value noise:** floor `p` to its lattice cell, hash four lattice corners,
smooth each fractional coordinate with `f*f*(3-2*f)`, then bilinearly mix.
Smoothing value and cell-edge slope is essential; an unsmoothed hash grid
changes the material into blocks.

**Three-octave field:**

```text
FBM(p) = .55*N(p)
       + .30*N(2.03*p + (17.1,3.7))
       + .15*N(4.11*p + (5.3,29.9))
```

`N` is the smooth value noise. Retain unequal scales and offsets to avoid
obvious alignment between octaves.

## Deforming domain

For a coordinate `p`, time `t`, and speed `v`, use two slowly moving noise
components to deform the FBM domain:

```text
u = N(.55*p + (t*v,-.60*t*v)) - .5
w = N(.55*p + (5.2-.70*t*v,1.3+.45*t*v)) - .5
S(p,t,v) = FBM(p + 3.2*(u,w) + (.30*t*v,-.18*t*v))
```

Both components vary in space and time. A constant phase increment on an
otherwise affine coordinate makes sliding bands; retaining spatial warp is
essential to curling motion. The oil branch evaluates two scales:

```text
swirl = S(p/9,t,.057*2.2)
eddy  = S(p/4 + (7.7,2.9),t,.057*3.6)
```

The second field changes at a different speed and scale. It changes film
colour and brightness locally. Both fields share the same explicit `t`.

## Contours, substrate, and colour

For field `f`, count `k`, and half-width `b`, take `q=fract(f*k)` and
`d=min(q,1-q)`. Contour intensity is `1-smoothstep(0,b,d)`. Oil uses count
`3` and width `.16` on `swirl`. These equal-field curves bend with the domain.

The representative material palette oil colour is `#4B4348` (RGB75,67,72).
The oil branch mixes its incoming colour 55% toward `(0.20,0.18,0.21)` and
shades by `.72 + .42*swirl + .10*eddy`. The surrounding renderer determines
the precise incoming colour and colour-space conversion. The isolated host
reference uses the representative palette value.

The film phase and its strength depend on the same fields:

```text
phase = 1.9*swirl + .6*eddy
rainbow.rgb = .5 + .5*cos(2*pi*(phase + (0,.33,.67)))
strength = .03 + .26*contours + .10*smoothstep(.58,.80,eddy)
colour += rainbow*strength
```

The RGB phase offsets are cycles. Preserve their order and cosine phase in a
LUT. A 256-entry cosine LUT with offsets around 85 and 171 is a bounded RGB565
approximation. Film colour is added to a subdued body; raising the whole base
or replacing it with an arbitrary saturated rainbow changes the impression.

The donor also adds rare stable-pixel sparkles where a hash exceeds `.975`
and the eddy field is high, plus condition-dependent burning. The current
portable specimen omits these and the surrounding simulation/lighting/material
pipeline. Its status must state those omissions.

## CYD approximation and audition contract

`src/oil_flow.{h,cpp}` reconstructs the model using integer hashed noise and
fixed-point arithmetic. It computes two scalar fields on a 4-pixel grid,
interpolates those scalars, then applies nonlinear contours and colour. It
does not interpolate final RGB colours. The integer hash gives a different
exact noise realization from the floating-point donor hash.

The first portable source checkpoint is
`1849515e88b6590e0f4641f05ca924766c6d9864` in CYD-VISI0NS. Its field/table
combined storage reported by `oilFlowStateBytes()` is 20,542 bytes, including
the 256-byte const cosine table in flash. Mutable arrays/state total 20,286
bytes before linker alignment; target static RAM is recorded by the build.
No RGB framebuffer or dynamic allocation is required by this kernel. Tile
buffers and task/driver memory belong to the caller. State is single-owner:
preparation/rendering must not overlap between threads. Tick values wrap after
2^20 counts, about 9.7 hours at 30 ticks/s; account for that in long auditions.

The API uses explicit nominal-30Hz ticks and a preset. Firmware derives ticks
from elapsed time. Initial audition presets:

| Preset | Command | Logical zoom | Rate | Purpose |
|---|---|---:|---:|---|
| 0 `marbled-film` | `DEMO oil2` | 2x | donor rate | Medium film pools |
| 1 `broad-slick` | `DEMO oil3` | 4x | 3/4 donor rate | Larger slower lobes |
| 2 `fine-eddies` | `DEMO oil4` | 1x | donor rate | Fine control; 4px grid can underresolve detail |

Check current headers before reusing commands; this is the initial audition
contract, not a mandatory application API. Retain the original `DEMO oil`
effect separately as IRIDESCENT-BANDS-001.

Native previews of the initial fixed-point candidate show broad-slick and
marbled-film closer to the donor's liquid read than fine-eddies. The 4px grid
can make contour bends angular. A smaller grid spacing changes memory and
compute costs; measure its quality tradeoff rather than treating all presets
as equal workloads.

The first COM28 physical live audition exercised all three presets for about
35 seconds each. The owner said they all looked amazing and did not require
one to be ranked closest to CyberSand. Preserve the three looks as distinct
presets. This is positive live-panel appearance feedback; consult
[qualification](../../OIL-FLOW-QUALIFICATION.md) for exact frame and timing
evidence and its limits.

For another port, compare deterministic full frames with crop/tile output.
Use exact RGB565 hashes within that implementation, then compare geometry,
palette and temporal coherence to the source reference separately. Measure
field preparation, scalar expansion/colour, DMA submission/wait, complete
frame intervals, scratch memory and sustained transitions. No performance
numbers in this card substitute for a target receipt.

## Reproduce host references

From `experiments/physical-envelope-001`, with NumPy and Pillow:

```powershell
python tools/oil_flow_preview.py reference --output evidence/oil-flow-reference-scale3 `
  --count 24 --seconds-step 0.4 --spatial-scale 3
python tools/oil_flow_preview.py native --input-dir evidence/oil-flow-native `
  --output evidence/oil-flow-audition --frame-step 16 --fps 30
```

The reference command emits GIF, contact sheet, PNG samples and metadata. It
evaluates isolated bulk equations in NumPy float32 and quantizes RGB565. It is
a host appearance model, not a Godot or CYD capture. Native conversion reads
the exact C++ RGB565 sequence and retains input hashes, ticks and intended
playback timing. GIF palette quantization is for audition; raw RGB565/PNG
artifacts retain each native frame's colour values.
