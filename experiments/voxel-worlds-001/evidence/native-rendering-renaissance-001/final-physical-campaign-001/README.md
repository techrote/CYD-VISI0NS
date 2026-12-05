# Interrupted final-image campaign attempt

This attempt is retained as provenance but is not a final qualification result.
It began on the pre-refinement O3 image from source commit 49538dc12703:
source-tree fingerprint 6fb59568cf896dede32d3b614183ab622110d15b0d06e80a1dfeac58f6754537,
app SHA-256 aa1f6bff9a2788b8883438b453eae25f3e64d901383e16605c893d8c8a96f405.

The operator discovered that remote PR #27 had a later commit (605c3bc) containing
scene-shape and projection changes that were not in this image. The campaign was
stopped before switching images. The JSON and raw UART log preserve the completed
cohorts and exact timings; no sample from this run is merged into the final
image's qualification claim. The app was then rebuilt, installed from commit
35301f7, and qualified separately in final-physical-campaign-002.

No board fault was observed. This was a scope correction to ensure the measured
image included the complete PR head.
