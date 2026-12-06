# Projection convention correction

This additive note corrects the unit interpretation in the original frozen
README. **Source, accepted appearance, previews and all qualification artifacts
remain unchanged.** The original126-file checkpoint remains byte preserved.

The horizontal ray expression uses `(2*x - 319) / 256`, so its effective
horizontal focal distance is **128 pixels**, not256 pixels. The named source
constant256 is the denominator of a doubled coordinate. The vertical formula
is `horizon + (eye_height - terrain_height) * 64 / depth`.

Under the README's quarter-horizontal-cell-per-height-unit convention, that
vertical scale corresponds to a physical vertical focal distance256 pixels,
twice the effective horizontal focal distance. The accepted view is therefore
a **wide, vertically emphasized anamorphic convention**, rather than an
isotropic camera lens with those units. Its route, terrain lookup, clipping,
wrap and projection remain coherent within the same fixed convention.

An equivalent isotropic unit interpretation would assign one height unit to
**half** a horizontal cell and use common focal128 pixels. This changes no
rendered pixels; it changes the interpretation of physical world-height units.
Do not mix these two interpretations when reimplementing the renderer or
reporting camera altitude. Copy the literal projection equations and document
the chosen world-unit convention.

The independent [Marsh peer review](../research/lumen-marsh-peer-review001/README.md)
identified this documentation issue and reported no implementation blocker:
98,304 additional Q8 route-clearance checks,18 horizon-cache rewrites and18
concurrent renders pass; three newly compiled classic ESP32 objects match the
retained002 bytes. This note supplies the precision correction while preserving
the already accepted visual design and original evidence inventory.
