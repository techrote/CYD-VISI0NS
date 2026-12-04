# Rift above-water camera mapping 004

## Change

Candidate 003 used a Rift eye range of 56–112 world units. The map's river
surface varies from 46 to 58, so the lowest setting could put the eye below
part of the water surface and make the initial image read as a broad flat
foreground. The range is now `64 + round(48 * Y)`: Y=0 gives 64 (six units
above the maximum river surface), Y=0.5 gives 88, and Y=1 remains 112. This
keeps the standard camera low while reserving Y=0 as an intentional
water-skimming extreme. The boot default remains Y=0.5.

The other camera behavior in candidate 003 is unchanged: the Rift follows the
same periodic centerline used to build the river and turns toward its tangent;
Cloudsea altitude easing/recovery and the accepted Lumenopolis route are
unchanged. Arena use remains 101,376 bytes.

## Build provenance

| Item | Value |
|---|---|
| Source commit | `fc94a4bf5f509d559140cfeb0292db1b50d0bd2b` |
| Native target | Windows Release x64 MSBuild, pass |
| ESP32 target | PlatformIO `cyd`, O2, pass |
| CPU / LCD SPI | 240 MHz / 40 MHz |
| Static RAM | 40,732 / 327,680 bytes |
| Program flash | 543,077 / 3,145,728 bytes |
| App image | 543,440 bytes |
| App SHA-256 | `af1cab167a2faf3abeb3e1fbe6d6e0829e07a89233f3d65346ec5f70df5836c3` |
| Independent rebuild | Pass; all five firmware artifacts byte-identical |

The native Release build has one existing unrelated warning at
`src/display/damage.cpp(8,6)` (`C4127`, constant conditional); it has no build
errors. The full resource receipt, independent rebuild and installation
package manifest are retained alongside candidate 004.

## Native Rift route cohorts

The committed clean native executable rendered 180 frames at each altitude
with seed `1464816204`, X=0.5, no warm-up and stride 1. All three runs stayed
within the 101,376-byte Arena:

| Y | Eye height | Distinct PPMs | First-frame SHA-256 | Last-frame SHA-256 |
|---:|---:|---:|---|---|
| 0 | 64 | 146 / 180 | `8869ad61c0ca2f06f720c3d239ed44e79ba191b2e63627d1242d5ffe80c9e370` | `4f32f5ddd40e1fae79001d5d5a7ca42724610297dbf916055c64c8d13eb9d769` |
| 0.5 | 88 | 154 / 180 | `b97c202427d82a0b725015e0a678fbf16eadb568f6da850fde8af17a0d67006a` | `f522e928e6e254f801be34df175ecbdc6b3ed4dc39f2e80879c2a71beb7c0321` |
| 1 | 112 | 151 / 180 | `4281e2cbc895a04ea36c8645162024dd8fae4bc00e9f817c2942b692df4f452e` | `1328297831c3fd1e6ac188d45a682f930a1fd75590e11c2567e15025bfe3e038` |

At Y=0, the first frame is intentionally water-skimming and shows a wide river
surface; by frame 180 the converging canyon banks and channel are clear. The
default Y=0.5 and Y=1 views show the canyon from their initial frames. These
are software renders, not CYD screenshots or proof of screen output.

At X=1, 960 updates cross the 128-cell map seam at both Y endpoints and retain
the full Arena:

| Y | Steps | Arena bytes | Frame hash | State hash |
|---:|---:|---:|---|---|
| 0 | 960 | 101,376 | `64cf0c8e333bec4d` | `6e6a6e1c98c482bf` |
| 1 | 960 | 101,376 | `c102d1a57f9f2d5c` | `f6996b1edfa8985b` |

## Visual reference and physical limit

[`camera-route-004`](../evidence/camera-route-004/README.md) contains four
native 320×240 host frames at Y=0 start, Y=0 frame 180, Y=0.5 frame 180 and Y=1
frame 180. The independent performance reviewer found the default and high
views coherent and the low endpoint suitable as a deliberate water-skimming
setting; the low-altitude preview is not physical owner acceptance.

Candidate 004 was installed through the guarded app-only procedure and the
Tidelock plus existing voxelworld physical cohorts both passed. Their measured
rates, memory minima, raw captures, and remaining visual-acceptance limits are
recorded in
[`physical-qualification-004.md`](physical-qualification-004.md). Those
measurements qualify firmware execution and submitted pixels; owner review of
the new Tidelock routes on the LCD remains pending.
