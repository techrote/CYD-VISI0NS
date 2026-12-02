# Genesis Sonic Special Stages — research note

## Scope

Identify the gameplay ideas in the Mega Drive / Genesis Special Stages that can
inform a clean-room CYD scene. This is a mechanics reference, not a request to
copy Sonic sprites, layouts, sound, or stage art.

## Three distinct stage models

| Game | Stage model | Main interaction | Visual / technical hook |
|---|---|---|---|
| *Sonic the Hedgehog* (1991) | A rotating maze | Roll through rings, bounce from bumpers, and avoid goal blocks; special blocks reverse or change rotation speed | The world itself rotates, so orientation and momentum become gameplay |
| *Sonic the Hedgehog 2* (1992) | A forward-running 3D course | Collect rings, dodge bombs, and clear three checkpoints with enough rings | Approaching geometry and lane steering make it the closest fit for a native-resolution 3D CYD world |
| *Sonic 3 & Knuckles* (1994) | A sphere-field collection puzzle | Collect blue spheres, avoid red ones, use bumpers and jump spheres; clearing a blue perimeter converts its formation to rings | Compact discrete state and a route-planning rule can create depth without expensive simulation |

One nearby reference is easy to conflate with the Genesis games: *Sonic CD*
(1993) is a Sega CD / Mega-CD title, not a Genesis cartridge game. Its Special
Stage is also a forward 3D course, but the objective is to spin-jump into UFOs
before time runs out; it is not the ring-and-bomb chute from *Sonic 2*.

SEGA's official [Sonic Origins manual](https://manuals.sega.com/origins/en/index.html?pid=11)
describes the rotating maze and its Bumper, Jump Stand, Reverse, Up, Down and
Goal blocks; the Sonic 2 course and its ring checkpoints and bombs; and the
Sonic 3 & Knuckles blue/red, jump and bumper sphere rules. The original
[Sonic 2 Genesis manual](https://manuals.sega.com/genesismini/pdf/SONIC_THE_HEDGEHOG2.pdf#page=13)
also frames its stage as a chute run with ring targets at checkpoints and bombs
to evade. The [Sonic 3 Genesis manual](https://www.digitpress.com/library/manuals/genesis/sonic%20the%20hedgehog%203.pdf#page=9)
describes blue spheres, red fail spheres, white-star bumpers, jumps, and the
blue-square perimeter conversion rule.

## Application to CYD-VISI0NS

Keep the Delta-V-inspired trench flight as the primary game-world specimen.
Treat a Sonic-inspired stage as a separate future scene/mode, not a cockpit
overlay or a replacement for the trench world.

The best first experiment is a **clean-room forward-run challenge** based on
the Sonic 2 structure: a sculpted curved course, distinct near/mid/far gate
pieces, scattered energy pickups, a few moving hazards, and three visible
checkpoint arches. Steering should change the player's lane and reveal
parallax; contact should be legible through the world animation itself. A
touch tap can provide a jump/dodge action. Keep the screen free of score,
reticles, text, and test overlays.

For a second ruleset, borrow the Sonic 3 idea of changing a small packed state
as the player traverses a route. Represent pickups and hazards as native
1-bit/2-bit scene data; allow a completed perimeter or loop to transform a
cluster into reward objects. Draw those states as 3D world objects and
formations rather than a flat grid overlay. This offers a potential gameplay
layer with very small state storage, but its visual quality and actual CYD cost
still need measurement.

The rotating-maze idea is a lower-priority mapping experiment: apply slow
rotation and momentum to a discrete world field, and test whether it creates
useful apparent structure without becoming a static patterned overlay.

## CYD implementation implications

These are hypotheses for a clean-room experiment, not measured CYD results:

- A *Sonic 2*-inspired chute is the best bridge to the current flight work.
  Reuse the idea of depth-sorted approaching gates, pickups, and hazards, but
  keep its lane/jump challenge in a separate mode. The trench renderer should
  continue to receive the main iteration budget.
- A *Sonic 3 & Knuckles*-inspired sphere route is likely the cheapest complete
  game loop: store each cell in two bits, update only cells crossed by the
  player, and render the low-resolution state as projected shaded spheres.
  The perimeter-to-reward rule supplies a satisfying transformation without
  requiring a large framebuffer or costly fluid simulation.
- A *Sonic 1*-inspired rotating maze makes the strongest transformation of the
  scene itself. A fixed-point transform of sparse geometry should be tested
  before attempting per-pixel texture rotation.
- *Sonic CD*'s UFO chase is a useful visual sub-reference for glowing targets,
  but is outside the requested Genesis set and should not be mistaken for the
  *Sonic 2* mechanics.

All three could render natively at 320x240 with a small indexed world/state
representation and direct RGB565 output. The resulting frame rate and input
response need to be measured on the board before choosing a preferred model.

## Reusable constraints

- Native 320×240 rendering only; no reduced framebuffer or scaling.
- Low-depth geometry/state with direct final RGB565 output.
- No borrowed game assets or code.
- Keep this work separate from the primary Delta-V trench world and the
  standalone cockpit scene.
- Do not claim the rendered rate, input latency, or gameplay quality until the
  specific image is built and exercised on the mission CYD.
