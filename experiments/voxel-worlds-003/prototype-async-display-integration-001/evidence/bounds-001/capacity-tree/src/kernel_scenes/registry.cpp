#include "internal.h"
namespace visions::kernel_scenes {
const SceneInfo infos[5] = {
  {"plasma", "PLASMA", "Spatial synthesis", "Four additive oscillators with separable axes and a mirrored radial map.",
   "Spatial frequency", "Contour depth", {"Silk chamber", "Solar cells", "Velvet interference"}, 39528, 0x504c4153u},
  {"interference", "INTERFERENCE", "Wave superposition", "Coherent radial emitters on an 81x61 grid reconstructed at 320x240.",
   "Wavelength", "Coherence", {"Three sources", "Prism choir", "Double slit"}, 54360, 0x57415645u},
  {"warp", "WARP", "Domain warping", "Nested phase modulation deforms coordinates into marble, caustics and woven fields.",
   "Warp amplitude", "Detail scale", {"Liquid marble", "Caustic lens", "Woven space"}, 1128, 0x57415250u},
  {"spectral", "SPECTRAL", "Standing waves", "Six coupled separable eigenmodes form moving Chladni-like nodal structures.",
   "Modal tension", "Nodal width", {"Copper plate", "Cathedral", "Crossed membrane"}, 6728, 0x4d4f4445u},
  {"fractal", "FRACTAL", "Complex dynamics", "Time-sliced Julia iteration with completed-frame interpolation and 160x120 reconstruction.",
   "Magnification", "Iteration depth", {"Ember archipelago", "Glass dendrites", "Spiral garden"}, 57608, 0x4a554c49u}
};
}
namespace visions {
const SceneInfo* kernelSceneInfo(size_t& count) { count = 5; return kernel_scenes::infos; }
Scene* createKernelScene(size_t index) {
  switch (index) {
    case 0: return kernel_scenes::makePlasma();
    case 1: return kernel_scenes::makeInterference();
    case 2: return kernel_scenes::makeWarp();
    case 3: return kernel_scenes::makeSpectral();
    case 4: return kernel_scenes::makeFractal();
    default: return nullptr;
  }
}
}
