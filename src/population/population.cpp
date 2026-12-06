#include "visions/population/common.h"
#include "visions/population/fluid.h"
#include "visions/population/ocean.h"
#include "visions/population/tidelock.h"
#include "canopy_voxel.h"
#include "rift_voxel.h"
#include "solar_flux_voxel.h"
#include "saltglass_dunes_voxel.h"
#include "stormglass_voxel.h"
#include "verdant_sink_voxel.h"
#include "citadel_voxel.h"
#include "stormglass_v2a.h"
#include "stormglass_v2b.h"

namespace visions { namespace population {
const SceneInfo kInfo[SceneCount] = {
  {"gate", "GATE", "Polar tunnel", "Perspective tunnel with cached quadrant geometry and three procedural materials", "Travel", "Twist", {"Ember vault", "Circuit throat", "Liquid aperture"}, 76800, 0x47415445u},
  {"ashfire", "ASHFIRE", "Cellular heat", "Wind-driven stochastic heat diffusion with smooth reconstruction", "Fuel", "Crosswind", {"Furnace", "Spirit flames", "Solar corona"}, 19360, 0x41534846u},
  {"kaleido", "KALEIDO", "Geometry", "Concentric rotating star polygons rendered directly from line commands", "Rotation", "Complexity", {"Heptagram", "Orbital loom", "Crystal engine"}, 2304, 0x4b414c45u},
  {"glyphfall", "GLYPHFALL", "Glyph particles", "Deterministic procedural glyph streams with independent lanes and depth", "Velocity", "Persistence", {"Rain script", "Ascending cipher", "Counterflow"}, 640, 0x474c5950u},
  {"attractor", "ATTRACTOR", "Chaotic map", "De Jong attractors accumulated into a 16-bit exposure field with tone mapping", "Exposure", "Shape drift", {"Silk butterfly", "Cinder knot", "Magnetic veil"}, 57600, 0x41545452u},
  {"flowfield", "FLOWFIELD", "Particle advection", "768 particles trace slowly evolving vector fields into an indexed history", "Advection", "Trail length", {"Vortex lattice", "Twin eddies", "Braided current"}, 25440, 0x464c4f57u},
  {"morphogen", "MORPHOGEN", "Reaction-diffusion", "Rounded Q15 Gray-Scott chemistry on a 112 by 84 periodic grid", "Feed", "Kill", {"Coral labyrinth", "Mitosis", "Fingerprint"}, 84672, 0x4d4f5250u},
  {"excitable", "EXCITABLE", "Packed cellular waves", "Four-state excitable automaton stored natively at two bits per cell", "Excitation", "Pacemakers", {"Spiral tissue", "Neural sparks", "Wave collisions"}, 28800, 0x45584349u},
  {"organism", "ORGANISM", "Stochastic growth", "Diffusion-limited branching with bit-packed occupancy and bounded walkers", "Adhesion", "Growth rate", {"Coral colony", "Root network", "Electrode garden"}, 23400, 0x4f524741u},
  {"feedback", "FEEDBACK", "RGB565 image recursion", "Colour-preserving affine feedback with bounded bilinear reconstruction", "Recursion", "Rotation", {"Prism bloom", "Orbit echoes", "Pixel turbine"}, 76800, 0x46454544u},
  {"voxel", "VOXEL", "Heightfield projection", "Front-to-back voxel-space terrain with a compact height map", "Steering", "Altitude", {"Basalt sea", "Dune planet", "Neon citadel"}, 35584, 0x564f5845u},
  {"reticulum", "RETICULUM", "Particle chemotaxis", "Sensing and depositing agents form evolving transport meshes in their own trail field", "Sensor reach", "Trail memory", {"Living mesh", "Foraging veins", "Nomad colonies"}, 53088, 0x52455449u},
  {"fluid", "FLUID", "Pressure-projected flow", "Staggered fluid velocities advect dye through a periodic pressure-projected domain", "Drive", "Dye life", {"Thermal plumes", "Counter-rotors", "Shear tapestry"}, 79872, 0x464c5549u},
  {"voxelworld", "VOXEL WORLDS", "Voxel landscapes", "Three traversable worlds projected to native 320 by 240 indexed pixels", "Flight", "Altitude", {"Cloudsea archipelago", "The Amber Rift", "Lumenopolis"}, 101376, 0x574f524cu},
  {"tidelock", "TIDELOCK", "Voxel landscapes", "Low-camera canyon worlds with a tangent-following river route", "Travel speed", "Eye height", {"Tidelock Chasm", "Obsidian Fault", "Amber Reach"}, 101376, 0x54494445u},
  {"squallglass", "SQUALLGLASS", "Heightfield ocean", "Low open-sea flyover with crossing swell, broken foam and a narrow sunset reflection", "Flyover speed", "Camera height", {"Squallglass", "Bluewater", "Stormbreak"}, 93184, 0x4f434541u},
  {"canopy", "CANOPY VOXEL", "Low-camera voxel jungle", "A native-resolution creek flyover framed by stepped banks and pre-baked canopy silhouettes", "Route pace", "Canopy density", {"Mosslight Creek", "Amberbreak Shallows", "Deep Canopy Basin"}, 101376, 0x51A7C0DEu},
  {"riftvoxel", "RIFT CAUSEWAY", "Voxel landscapes", "Low-camera fault canyon with terraced walls, advancing stone ribs and an animated central seam", "Cruise speed", "Eye height", {"Amber Rift", "Blue Glass Rift", "Cinder Crown"}, 101376, 0x52494654u},
  {"solarflux", "SOLAR FLUX", "Centered voxel solar orbit", "A starless convex photosphere with a close forward-facing orbit and moving flux filaments", "Orbit speed", "Flare lift", {"Crown Arc", "Active Meridian", "Flare Braid"}, 5248, 0x51A2F10Du},
  {"saltglass", "SALTGLASS DUNES", "Fast voxel landscapes", "A low flight over wind-folded dunes and a wandering luminous salt ribbon.", "FLIGHT PACE", "CAMERA HEIGHT", {"ROSEGLASS DAWN", "BLUE SALT MOON", "VERDIGRIS MIRAGE"}, 101376, 0x53414c54u},
  {"stormglass", "STORMGLASS REACH", "Voxel ocean archipelago", "Low forward flight through terraced islands above a rough, world-anchored sea.", "FLIGHT PACE", "EYE HEIGHT", {"EMBER TIDELANDS", "GLACIAL PASSAGE", "VERDANT REACH"}, 101376, 0x53544752u},
  {"verdantsink", "VERDANT SINK", "Low-camera voxel jungle", "Native-resolution creek flyover beneath layered voxel canopies.", "ROUTE PACE", "CAMERA HEIGHT", {"Mosslight Gorge", "Amberbreak Hollow", "Deep Cyan Basin"}, 101376, 0x4a554e47u},
  {"citadelpass", "CITADEL PASS", "Voxel megastructure", "Low-camera forward flight through a stepped citadel canyon with a clear transit lane.", "Route pace", "Camera height", {"Brass Sepulchre", "Cyan Ossuary", "Verdigris Garden"}, 93184, 0x43495459u},
  {"stormglass-v2a", "COBALT RUNNEL", "Voxel storm-ocean flight", "Low flight through a breached basalt sea wall above a rough cobalt channel.", "FLIGHT PACE", "EYE HEIGHT", {"COBALT BREAK", "EMBER BREACH", "GREEN TEMPEST"}, 101376, 0x53544732u},
  {"stormglass-v2b", "LOW SQUALL RUN", "Low-camera storm ocean", "A low flight follows a dark trough between close cross-swells and wind-torn foam.", "FLIGHT PACE", "WAVE CLEARANCE", {"BLACK SQUALL", "CROSS SWELL", "BLUE HOUR"}, 101376, 0x53515632u},
  {"renaissance", "RENAISSANCE", "Voxel landscapes", "Native procedural crystal, basalt and organic landscapes", "Travel speed", "Eye height", {"Crystal Floodlands", "Basalt Cathedral", "Mycelial Expanse"}, 101376, 0x52454e41u},
  {"expedition", "EXPEDITION", "Voxel landscapes", "Continuous native canyon, city and dune routes", "Travel speed", "Eye height", {"Cloudfall Gorge", "Obsidian Metropolis", "Spectral Dunes"}, 101376, 0x45585045u},
  {"atlas-celestial", "CELESTIAL ATLAS", "Voxel landscapes", "Native glacial fjords, volcanic calderas and planetary impact basins", "Travel speed", "Eye height", {"Aurora Fjords", "Cinder Caldera", "Pale Ring Basin"}, 101376, 0x41544c43u},
  {"atlas-biomes", "ALIEN BIOMES", "Voxel landscapes", "Native coral atolls, fungal hills and luminous faultlands", "Travel speed", "Eye height", {"Coral Labyrinth", "Titan Garden", "Electric Badlands"}, 101376, 0x41544c42u},
  {"atlas-voyager", "VOYAGER ATLAS", "Voxel landscapes", "Continuous travel through terraced watersheds, megaliths and glacial descents", "Travel speed", "Eye height", {"Terraced Eden", "Megalith Causeway", "Shardfall Pass"}, 101376, 0x41544c56u},
  {"strata-depths", "SUBTERRANEAN ATLAS", "Dual-surface voxel worlds", "Flooded crystal grottos, fiery chambers and luminous caverns", "Travel speed", "Eye height", {"Lapis Grotto", "Ember Vault", "Spore Cathedral"}, 101376, 0x53545244u},
  {"strata-skyworks", "SKYWORKS", "Dual-surface voxel worlds", "Vaulted aqueducts, layered canopy and covered megalithic passages", "Travel speed", "Eye height", {"Celestial Aqueduct", "Glasswood Sanctuary", "Hanging Monastery"}, 101376, 0x53545253u},
  {"strata-frontier", "FRONTIER ATLAS", "Voxel landscapes", "Open eclipse dunes, mineral shoals and a continuous sandstone descent", "Travel speed", "Eye height", {"Eclipse Expanse", "Prismatic Shoals", "Saffron Escarpment"}, 101376, 0x53545246u},
  {"volume-relics", "SKYBOUND RELICS", "Packed voxel volumes", "Finite arches, suspended islands and luminous gates with open voids", "Travel speed", "Eye height", {"Aether Arches", "Floating Citadel", "Halo Gate"}, 101376, 0x564f4c52u},
  {"volume-life", "LIVING VOLUMES", "Packed voxel volumes", "Lantern crowns, porous coral and floating mineral masses", "Travel speed", "Eye height", {"Lantern Forest", "Coral Vaults", "Bioluminescent Drift"}, 101376, 0x564f4c4cu},
  {"volume-horizons", "DEEP HORIZONS", "Packed voxel volumes", "Finite viaducts, hollow mountains and a volcanic descent", "Travel speed", "Eye height", {"Cobalt Viaduct", "Hollow Mountain", "Ember Descent"}, 101376, 0x564f4c48u},
  {"kinetic-cosmos", "KINETIC COSMOS", "Animated voxel structures", "Orbiting satellites, rotating lattice cages and turning monumental rings", "Travel speed", "Eye height", {"Astral Orrery", "Tesseract Garden", "Gyre Cathedral"}, 101376, 0x4b494e43u},
  {"kinetic-life", "KINETIC LIFE", "Animated voxel structures", "Pulsating medusae, twisting helices and flapping flying mantas", "Travel speed", "Eye height", {"Medusa Sea", "Helix Gardens", "Manta Drift"}, 101376, 0x4b494e4cu},
  {"kinetic-machina", "KINETIC MACHINA", "Animated voxel structures", "Turning rotors, floating lanterns and a continuous volcanic descent", "Travel speed", "Eye height", {"Clockwork Viaduct", "Monsoon Lanterns", "Furnace Run"}, 101376, 0x4b494e4du},
  {"aether-storm", "AETHER STORMS", "World-space particle landscapes", "Rain over islands, snowfall over ridges and windborne dust", "Travel speed", "Eye height", {"Rainlit Coast", "Blizzard Basin", "Sirocco Dunes"}, 98560, 0x41455453u},
  {"aether-ecology", "LUMINOUS ECOLOGIES", "World-space particle landscapes", "Drifting fireflies, spores and rising luminous bubbles", "Travel speed", "Eye height", {"Firefly Fen", "Spore Bloom", "Pelagic Drift"}, 98560, 0x41455445u},
  {"aether-cosmos", "CELESTIAL TEMPESTS", "World-space particle landscapes", "Meteor streaks, ion vortices and an ashfall descent", "Travel speed", "Eye height", {"Meteor Dusk", "Ion Vortex", "Ashfall Descent"}, 98560, 0x41455443u},
  {"hydro-mirror", "MIRROR SEAS", "Reflective wave landscapes", "Animated wave geometry and mirrored islands under distinct skies", "Travel speed", "Eye height", {"Mirror Fjords", "Sunfire Lagoon", "Moonlit Tides"}, 93184, 0x4859444du},
  {"hydro-shoals", "LIVING SHOALS", "Reflective wave landscapes", "Shallow reef and estuary bathymetry, shifting caustic-like light and ripples", "Travel speed", "Eye height", {"Glass Reef", "Kelp Estuary", "Bioluminescent Bay"}, 93184, 0x48594453u},
  {"hydro-rivers", "RIVER EXPEDITIONS", "Reflective wave landscapes", "Continuous descending river channels, moving rapids and reflective cliffs", "Travel speed", "Eye height", {"Torrent Gorge", "Obsidian Rapids", "Celestial Delta"}, 93184, 0x48594452u},
  {"nimbus-skies", "NIMBUS SKIES", "Layered cloud landscapes", "Animated cloud layers, alpine peaks and atmospheric depth", "Travel speed", "Eye height", {"Silver Cloudsea", "Sunset Anvil", "Boreal Cirrus"}, 100864, 0x4e494d53u},
  {"nimbus-climes", "FLOATING CLIMES", "Layered cloud landscapes", "Cloudbound archipelagos, storm basins and rolling green hills", "Travel speed", "Eye height", {"Skyglass Archipelago", "Thunderhead Basin", "Emerald Stratus"}, 100864, 0x4e494d43u},
  {"nimbus-expeditions", "CLOUD EXPEDITIONS", "Layered cloud landscapes", "Continuous descents through moving cloud decks and canyon terrain", "Travel speed", "Eye height", {"Veilfall Gorge", "Tempest Run", "Sunlit Cloudpass"}, 100864, 0x4e494d45u},
  {"radiance-polar", "POLAR RADIANCE", "Emissive voxel landscapes", "Folded auroral curtains above islands, dunes and alpine terrain", "Travel speed", "Eye height", {"Verdigris Aurora", "Magenta Veil", "Polar Crown"}, 99328, 0x52414450u},
  {"radiance-nebula", "NEBULAR REALMS", "Emissive voxel landscapes", "Luminous plumes, nebular bands and glowing estuary mist", "Travel speed", "Eye height", {"Helium Gardens", "Violet Nebula", "Stellar Estuary"}, 99328, 0x5241444eu},
  {"radiance-expeditions", "RADIANT EXPEDITIONS", "Emissive voxel landscapes", "Continuous descents through auroral, electrical and amber light fields", "Travel speed", "Eye height", {"Aurora Chasm", "Ionfall Run", "Amberlight Descent"}, 99328, 0x52414445u},
  {"prism-gates", "PRISM GATES", "Optical geometry", "Native glowing polygonal gateways and sweeping vaulted passages", "Travel speed", "Optical twist", {"Chromatic Gate", "Prism Basilica", "Kaleidoscope Drive"}, 98400, 0x50524947u},
  {"prism-life", "PHOTON ECOLOGIES", "Optical geometry", "Animated light helices, connected filaments and luminous bell structures", "Travel speed", "Optical twist", {"Helical Reef", "Luminous Web", "Photon Jellyfield"}, 98400, 0x5052494cu},
  {"prism-expeditions", "SPECTRAL VOYAGES", "Optical geometry", "Continuous flights through prisms, gyroscopic rings and a descending light sculpture", "Travel speed", "Optical twist", {"Quantum Causeway", "Eclipse Engine", "Spectral Abyss"}, 98400, 0x50524945u},
  {"prism-topology", "PRISM TOPOLOGIES", "Optical geometry", "Closed mathematical surfaces and rotating polyhedra", "Travel speed", "Optical twist", {"Torus Nexus", "Moebius Ribbon", "Icosahedral Constellation"}, 98400, 0x5052544fu},
  {"prism-architecture", "NEON ARCHITECTURE", "Optical geometry", "Luminous towers, petal vaults and projected four-dimensional cages", "Travel speed", "Optical twist", {"Neon Metropolis", "Lotus Vault", "Hypercube Procession"}, 98400, 0x50524152u},
  {"prism-harmonics", "HARMONIC SCULPTURES", "Optical geometry", "Oscillating wire surfaces, Fourier ribbons and harmonic curves", "Travel speed", "Optical twist", {"Wavefront Ocean", "Harmonic Organ", "Lissajous Bloom"}, 98400, 0x50524841u},
  {"prism-voyages", "OPTICAL VOYAGES", "Optical geometry", "Curved wire tunnels, helical stairways and a continuous falling route", "Travel speed", "Optical twist", {"Wormhole Weave", "Spiral Stairway", "Singularity Descent"}, 98400, 0x5052564fu},
  {"prism-manifolds", "PRISM MANIFOLDS", "Optical geometry", "Closed knots, immersed bottle meshes and stellated polyhedra", "Travel speed", "Optical twist", {"Knotted Infinity", "Klein Passage", "Geodesic Star"}, 98400, 0x50524d4eu},
  {"prism-monuments", "LIGHT MONUMENTS", "Optical geometry", "Connected aqueducts, Gothic vaults and animated toothed rotors", "Travel speed", "Optical twist", {"Neon Aqueduct", "Cathedral of Glass", "Orbital Foundry"}, 98400, 0x50524d4fu},
  {"prism-resonance", "RESONANT SCULPTURES", "Optical geometry", "Standing-wave lattices, resonant strings and golden-angle crowns", "Travel speed", "Optical twist", {"Chladni Garden", "Resonant Harp", "Phyllotaxis Crown"}, 98400, 0x50525245u},
  {"prism-gravity", "GRAVITATIONAL VOYAGES", "Optical geometry", "Modulated funnels, meandering roads and continuous optical descent", "Travel speed", "Optical twist", {"Gravity Well", "Serpentine Causeway", "Event Horizon Descent"}, 98400, 0x50524752u},
  {"prism-polyhedra", "PRISM POLYHEDRA", "Optical geometry", "Rotating polyhedral cages, linked rings and sampled polynomial surfaces", "Travel speed", "Optical twist", {"Dodecahedral Choir", "Hopf Cascade", "Enneper Bloom"}, 98400, 0x5052504fu},
  {"prism-arcades", "NEON ARCADES", "Optical geometry", "Stepped towers, suspended crossings and articulated gimbals", "Travel speed", "Optical twist", {"Neon Ziggurat", "Suspension Crossing", "Astral Articulator"}, 98400, 0x50524143u},
  {"prism-fields", "RESONANT FIELDS", "Optical geometry", "Interference grids, braided helices and lobed spherical lattices", "Travel speed", "Optical twist", {"Interference Lattice", "Braided Flux", "Harmonic Sphere"}, 98400, 0x50524649u},
  {"prism-infinity", "INFINITY VOYAGES", "Optical geometry", "Triangular tunnels, corkscrew rails and a continuous falling route", "Travel speed", "Optical twist", {"Tessellated Passage", "Chronospiral", "Zenith Fall"}, 98400, 0x5052494eu},
  {"prism-curvature", "CURVED MANIFOLDS", "Optical geometry", "Waisted meshes, twisted transverse ribbons and interwoven orbital cages", "Travel speed", "Optical twist", {"Catenoid Chamber", "Helicoid Sail", "Triadic Orbit"}, 98400, 0x50524355u},
  {"prism-megastructures", "LIGHT MEGASTRUCTURES", "Optical geometry", "Pointed truss vaults, faceted obelisks and axial turbine cages", "Travel speed", "Optical twist", {"Truss Cathedral", "Crystal Spires", "Dynamo Arcade"}, 98400, 0x50524d47u},
  {"prism-weaves", "HARMONIC WEAVES", "Optical geometry", "Crossed Fourier ribbons, rotating rose curves and dual wave sheets", "Travel speed", "Optical twist", {"Fourier Loom", "Spherical Rosette", "Phase Garden"}, 98400, 0x50525745u},
  {"prism-deepflight", "DEEPFLIGHT VOYAGES", "Optical geometry", "Decagonal panels, curved saddle vaults and a continuous 128-unit descent", "Travel speed", "Optical twist", {"Quasicrystal Corridor", "Hyperbolic Vault", "Horizon Cascade"}, 98400, 0x50524446u},
  {"prism-vector-assault", "VECTOR ASSAULT", "Optical geometry", "Angular space formations, tumbling rocks and radial fortress structures", "Travel speed", "Optical twist", {"Asteroid Drift", "Interceptor Swarm", "Command Citadel"}, 98400, 0x50525641u},
  {"prism-tunnel-wars", "TUNNEL WARS", "Optical geometry", "Descending web tunnels, trench walls and luminous reactor chambers", "Travel speed", "Optical twist", {"Tempest Well", "Prism Trench", "Lattice Reactor"}, 98400, 0x50525457u},
  {"prism-battlezone-horizons", "BATTLEZONE HORIZONS", "Optical geometry", "Sparse ridge horizons, angular outposts and desert silhouettes", "Travel speed", "Optical twist", {"Wire Ridge", "Vector Outpost", "Neon Badlands"}, 98400, 0x50524248u},
  {"prism-arcade-flux", "ARCADE FLUX", "Optical geometry", "Fast vector gates, orbital cages and descending landing-pad approaches", "Travel speed", "Optical twist", {"Star Lance", "Gravitar Orbit", "Lunar Vector"}, 98400, 0x50524146u},
  {"prism-space-battle", "SPACE BATTLE", "Optical geometry", "Original delta-wing craft, comets and asymmetric capital ships", "Travel speed", "Optical twist", {"Vector Dogfight", "Comet Pursuit", "Dreadnought Run"}, 98400, 0x50525342u},
  {"prism-vector-racing", "VECTOR RACING", "Optical geometry", "Curved roads, banked tracks and rolling hovercraft routes", "Travel speed", "Optical twist", {"Vector Grand Prix", "Neon Speedway", "Hover Rally"}, 98400, 0x50525652u},
  {"prism-vector-mazes", "VECTOR MAZES", "Optical geometry", "Branching maze alleys, fortified gateways and luminous brick walls", "Travel speed", "Optical twist", {"Vector Labyrinth", "Polygon Siege", "Brickfield"}, 98400, 0x5052564du},
  {"prism-planetary", "PLANETARY APPROACHES", "Optical geometry", "Planetary limbs, docking bays and descending canyon slalom", "Travel speed", "Optical twist", {"Planetfall", "Starbase Dock", "Canyon Slalom"}, 98400, 0x50525041u},
  {"vault-depths", "SUBTERRANEAN VAULTS", "Packed voxel volumes", "Solid basalt chambers, furnace stacks and porous organic crowns", "Travel speed", "Eye height", {"Basalt Catacombs", "Ember Foundry", "Viridian Rootvault"}, 101376, 0x564c5444u},
  {"vault-relics", "ANCIENT MEGASTRUCTURES", "Packed voxel volumes", "Flooded temple terraces, elevated channels and ornamented solid gates", "Travel speed", "Eye height", {"Sunken Ziggurats", "Sapphire Aqueduct", "Obsidian Arcade"}, 101376, 0x564c5452u},
  {"vault-expeditions", "DEEP VOXEL EXPEDITIONS", "Packed voxel volumes", "Continuous mineral, glacial and volcanic canyon descents through finite overpasses", "Travel speed", "Eye height", {"Faultline Descent", "Glacier Maw", "Furnace Deep"}, 101376, 0x564c5445u},
  {"vault-bastions", "SKY BASTIONS", "Packed voxel volumes", "High keeps, suspended decks and crystalline bridgework", "Travel speed", "Eye height", {"Sky Bastion", "Copper Citadel", "Crystal Keep"}, 101376, 0x564c5442u},
  {"vault-machina", "COLOSSAL MACHINA", "Packed voxel volumes", "Reactor spines, industrial pylon arrays and radial machine vaults", "Travel speed", "Eye height", {"Reactor Spine", "Foundry Array", "Gearvault"}, 101376, 0x564c544du},
  {"vault-living", "LIVING MEGASTRUCTURES", "Packed voxel volumes", "Mycelial palaces, coral monoliths and giant root cathedrals", "Travel speed", "Eye height", {"Mycelial Palace", "Coral Monoliths", "Root Cathedral"}, 101376, 0x564c544cu},
  {"vault-deepways", "DEEPWAYS", "Packed voxel volumes", "Descending sepulchres, ice ramparts and volcanic basilicas", "Travel speed", "Eye height", {"Sepulchre Steps", "Icefall Ramparts", "Magma Basilica"}, 101376, 0x564c5457u},
  {"vault-skylines", "SKYLINE COLOSSI", "Packed voxel volumes", "Tower seas, elevated rail citadels and luminous excavation terraces", "Travel speed", "Eye height", {"Tower Sea", "Skyrail Citadel", "Neon Quarry"}, 101376, 0x564c5453u},
  {"vault-geology", "GEOLOGIC CATHEDRALS", "Packed voxel volumes", "Crystalline basilicas, pale labyrinths and basalt needle forests", "Travel speed", "Eye height", {"Geode Basilica", "Salt Labyrinth", "Basalt Needles"}, 101376, 0x564c5447u},
  {"vault-infrastructure", "INDUSTRIAL HORIZONS", "Packed voxel volumes", "Pipeline networks, descending conveyors and monumental turbine halls", "Travel speed", "Eye height", {"Pipeline Expanse", "Conveyor Gorge", "Turbine Cathedral"}, 101376, 0x564c5449u},
  {"vault-xeno", "XENO MEGASTRUCTURES", "Packed voxel volumes", "Skeletal palaces, crystalline forests and descending meteor vaults", "Travel speed", "Eye height", {"Bone Palace", "Glass Forest", "Meteor Vault"}, 101376, 0x564c5458u},
  {"vault-kinetic-machina", "KINETIC MACHINA", "Procedural moving voxel solids", "Pistons, shutters and lift platforms generated during projection without persistent arena growth", "Travel speed", "Eye height", {"Piston Foundry", "Shutter Reactor", "Liftworks"}, 101376, 0x564c544bu},
  {"vault-transforming", "TRANSFORMING MONUMENTS", "Procedural moving voxel solids", "Iris structures, translating bastions and vertically phased bridge decks", "Travel speed", "Eye height", {"Iris Temple", "Sliding Bastion", "Phase Bridge"}, 101376, 0x564c5454u},
  {"vault-biomechanics", "BIOMECHANICAL VAULTS", "Procedural moving voxel solids", "Pulsing coral engines, breathing mycelial caps and moving root gates", "Travel speed", "Eye height", {"Coral Engine", "Mycelial Breather", "Rootheart Gate"}, 101376, 0x564c544du},
  {"vault-dynamic-expeditions", "DYNAMIC DESCENTS", "Procedural moving voxel solids", "Descending conveyor, counterweight and forge-elevator environments with moving solid machinery", "Travel speed", "Eye height", {"Conveyor Abyss", "Counterweight Chasm", "Forge Elevator"}, 101376, 0x564c5444u},
  {"vault-rapid-machina", "RAPID MACHINA", "Performance-built moving voxel solids", "Sparse crank, shutter and lift machinery using frame-global phases", "Travel speed", "Eye height", {"Crankshaft Hall", "Shutterworks", "Lift Array"}, 101376, 0x5650524du},
  {"vault-lean-monuments", "LEAN MONUMENTS", "Performance-built moving voxel solids", "Transforming citadels, phased viaducts and aperture furnaces with reduced far-field work", "Travel speed", "Eye height", {"Split Citadel", "Phase Viaduct", "Aperture Furnace"}, 101376, 0x56504c4du},
  {"vault-pulse-biomes", "PULSE BIOMES", "Performance-built moving voxel solids", "Sparse living reactors, animated crowns and breathing gates", "Travel speed", "Eye height", {"Cilia Reactor", "Anemone Vault", "Cellheart Gate"}, 101376, 0x56505042u},
  {"vault-velocity-descents", "VELOCITY DESCENTS", "Performance-built moving voxel solids", "Lower-cost moving machinery through continuous descending rail, ore and lava routes", "Travel speed", "Eye height", {"Railfall", "Ore Elevator", "Lava Lock"}, 101376, 0x56505644u}
};
const SceneInfo& kOceanInfo = kInfo[OceanIndex];
} // namespace population
const SceneInfo* populationSceneInfo(size_t& count) { count = population::SceneCount; return population::kInfo; }
Scene* createPopulationScene(size_t index) {
  using namespace population;
  switch (index) {
    case GateIndex: return makeGate(); case AshfireIndex: return makeAshfire();
    case KaleidoIndex: return makeKaleido(); case GlyphfallIndex: return makeGlyphfall();
    case AttractorIndex: return makeAttractor(); case FlowfieldIndex: return makeFlowfield();
    case MorphogenIndex: return makeMorphogen(); case ExcitableIndex: return makeExcitable();
    case OrganismIndex: return makeOrganism(); case FeedbackIndex: return makeFeedback();
    case VoxelIndex: return makeVoxel(); case ReticulumIndex: return makeReticulum();
    case FluidIndex: return makeFluid(); case WorldsIndex: return makeWorlds();
    case TidelockIndex: return makeTidelock(); case OceanIndex: return makeOcean();
    case CanopyVoxelIndex: return makeCanopyVoxel(); case RiftVoxelIndex: return makeRiftVoxel();
    case SolarFluxVoxelIndex: return makeSolarFluxVoxel();
    case SaltglassDunesVoxelIndex: return makeSaltglassDunesVoxel();
    case StormglassVoxelIndex: return makeStormglassVoxel();
    case VerdantSinkVoxelIndex: return makeVerdantSinkVoxel();
    case CitadelVoxelIndex: return makeCitadelVoxel();
    case StormglassV2AIndex: return makeStormglassV2A();
    case StormglassV2BIndex: return makeStormglassV2b();
    case RenaissanceIndex: return makeRenaissance(); case ExpeditionIndex: return makeExpedition();
    case AtlasCelestialIndex: return makeAtlasCelestial(); case AtlasBiomesIndex: return makeAtlasBiomes(); case AtlasVoyagerIndex: return makeAtlasVoyager();
    case StrataDepthsIndex: return makeStrataDepths(); case StrataSkyworksIndex: return makeStrataSkyworks(); case StrataFrontierIndex: return makeStrataFrontier();
    case VolumeRelicsIndex: return makeVolumeRelics(); case VolumeLifeIndex: return makeVolumeLife(); case VolumeHorizonsIndex: return makeVolumeHorizons();
    case KineticCosmosIndex: return makeKineticCosmos(); case KineticLifeIndex: return makeKineticLife(); case KineticMachinaIndex: return makeKineticMachina();
    case AetherStormIndex: return makeAetherStorm(); case AetherEcologyIndex: return makeAetherEcology(); case AetherCosmosIndex: return makeAetherCosmos();
    case HydroMirrorIndex: return makeHydroMirror(); case HydroShoalsIndex: return makeHydroShoals(); case HydroRiversIndex: return makeHydroRivers();
    case NimbusSkiesIndex: return makeNimbusSkies(); case NimbusClimesIndex: return makeNimbusClimes(); case NimbusExpeditionsIndex: return makeNimbusExpeditions();
    case RadiancePolarIndex: return makeRadiancePolar(); case RadianceNebulaIndex: return makeRadianceNebula(); case RadianceExpeditionsIndex: return makeRadianceExpeditions();
    case PrismGatesIndex: return makePrismGates(); case PrismLifeIndex: return makePrismLife(); case PrismExpeditionsIndex: return makePrismExpeditions();
    case PrismTopologyIndex: return makePrismTopology(); case PrismArchitectureIndex: return makePrismArchitecture(); case PrismHarmonicsIndex: return makePrismHarmonics(); case PrismVoyagesIndex: return makePrismVoyages();
    case PrismManifoldsIndex: return makePrismManifolds(); case PrismMonumentsIndex: return makePrismMonuments(); case PrismResonanceIndex: return makePrismResonance(); case PrismGravityIndex: return makePrismGravity();
    case PrismPolyhedraIndex: return makePrismPolyhedra(); case PrismArcadesIndex: return makePrismArcades(); case PrismFieldsIndex: return makePrismFields(); case PrismInfinityIndex: return makePrismInfinity();
    case PrismCurvatureIndex: return makePrismCurvature(); case PrismMegastructuresIndex: return makePrismMegastructures(); case PrismWeavesIndex: return makePrismWeaves(); case PrismDeepflightIndex: return makePrismDeepflight();
    case PrismVectorAssaultIndex: return makePrismVectorAssault(); case PrismTunnelWarsIndex: return makePrismTunnelWars(); case PrismBattlezoneHorizonsIndex: return makePrismBattlezoneHorizons(); case PrismArcadeFluxIndex: return makePrismArcadeFlux();
    case PrismSpaceBattleIndex: return makePrismSpaceBattle(); case PrismVectorRacingIndex: return makePrismVectorRacing(); case PrismVectorMazesIndex: return makePrismVectorMazes(); case PrismPlanetaryIndex: return makePrismPlanetary();
    case VaultDepthsIndex: return makeVaultDepths(); case VaultRelicsIndex: return makeVaultRelics(); case VaultExpeditionsIndex: return makeVaultExpeditions();
    case VaultBastionsIndex: return makeVaultBastions(); case VaultMachinaIndex: return makeVaultMachina(); case VaultLivingIndex: return makeVaultLiving(); case VaultDeepwaysIndex: return makeVaultDeepways();
    case VaultSkylinesIndex: return makeVaultSkylines(); case VaultGeologyIndex: return makeVaultGeology(); case VaultInfrastructureIndex: return makeVaultInfrastructure(); case VaultXenoIndex: return makeVaultXeno();
    case VaultKineticMachinaIndex: return makeVaultKineticMachina(); case VaultTransformingIndex: return makeVaultTransforming(); case VaultBiomechanicsIndex: return makeVaultBiomechanics(); case VaultDynamicExpeditionsIndex: return makeVaultDynamicExpeditions();
    case VaultRapidMachinaIndex: return makeVaultRapidMachina(); case VaultLeanMonumentsIndex: return makeVaultLeanMonuments(); case VaultPulseBiomesIndex: return makeVaultPulseBiomes(); case VaultVelocityDescentsIndex: return makeVaultVelocityDescents();
    default: return nullptr;
  }
}
} // namespace visions
