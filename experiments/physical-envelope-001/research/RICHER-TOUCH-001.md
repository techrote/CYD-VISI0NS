# RICHER-TOUCH-001

The richer-effects gallery uses the CYD's built-in XPT2046 resistive touch
controller to navigate effects without drawing controls over the image. The
display remains native 320×240 RGB565, and all control response is invisible.

| Screen region | Gesture | Action |
|---|---|---|
| Left third (`x < 106`) | Tap | Previous effect, wrapping from the first scene to the last |
| Middle third (`106 <= x < 213`) | Hold for 650 ms | Toggle automatic gallery playback |
| Right third (`x >= 213`) | Tap | Next effect, wrapping from the last scene to the first |

The gesture recognizer polls at up to 50 Hz on the CYD's independent VSPI
touch bus, limited by one poll per rendered frame. Movement beyond 16 pixels cancels a gesture. A short middle tap and
a long hold in either outer third are ignored. Press location selects the
region, so small release jitter does not change the action.

The automatic gallery starts at boot and advances every 12 seconds by default.
A middle hold pauses it on the current effect; another middle hold resumes the
full lineup from that effect. A previous/next tap enters manual browsing. The controls have no
on-screen feedback, preserving the shader image and its measured pixel path.

Serial `DEMO`, `RICH GROUP`, and `RICH GALLERY` commands remain available for
reproducible selection and capture. `RICH GROUP derivatives` selects the six
new derivative scenes. Candidate 004 is installed on the mission CYD and its
frame campaign ran with touch polling enabled. That does not establish gesture
reliability or isolate polling overhead: the firmware does not log touch
events, and no touch-disabled A/B was captured. Owner-operated checks of the
left/right tap and middle-hold actions remain pending. Slow scenes may add up
to one frame of response delay.
