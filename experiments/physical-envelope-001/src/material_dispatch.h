#ifndef CYD_VISI0NS_MATERIAL_DISPATCH_H
#define CYD_VISI0NS_MATERIAL_DISPATCH_H

#include <stddef.h>
#include <stdint.h>

namespace vl {

enum MaterialFx {
    kMaterialFire = 0,
    kMaterialSmoke = 1,
    kMaterialSteam = 2,
    kMaterialAcid = 3,
    kMaterialWater = 4,
    kMaterialMercury = 5,
    kMaterialLava = 6,
    kMaterialWires = 7,
    kMaterialNeon = 8,
    kMaterialLed = 9,
    kMaterialSpark = 10,
    kMaterialChargedMetal = 11,
    kMaterialCircuitry = 12,
    kMaterialRocket = 13,
    kMaterialPipe = 14,
    kMaterialChainlink = 15,
    kMaterialFoam = 16,
    kMaterialPowder = 17,
    kMaterialIce = 18,
    kMaterialWetStone = 19,
    kMaterialRust = 20,
    kMaterialPlant = 21,
    kMaterialFungus = 22,
    kMaterialMite = 23,
    kMaterialCaustics = 24,
    kMaterialPrismatic = 25,
    kMaterialFxCount = 26
};

struct MaterialViewport {
    int width;
    int height;
};

constexpr int kMaterialLandscapeWidth = 320;
constexpr int kMaterialLandscapeHeight = 240;
constexpr int kMaterialPortraitWidth = 240;
constexpr int kMaterialPortraitHeight = 320;

const char* materialFxName(unsigned effect);
int parseMaterialFx(const char* name);
size_t materialFxStateBytes(unsigned effect);
size_t materialFxTotalStateBytes();
size_t materialFxWorkspaceBytes();
bool materialFxSupportsPortrait(unsigned effect);
MaterialViewport materialLandscapeViewport();
MaterialViewport materialPortraitViewport();
void prepareMaterialFx(uint32_t tick, unsigned effect);
void renderMaterialFx(uint16_t* dst, int x0, int y0, int width, int rows,
                      uint32_t tick, unsigned effect);
void renderMaterialFxViewport(uint16_t* dst, int x0, int y0, int width,
                              int rows, uint32_t tick, unsigned effect,
                              MaterialViewport viewport);

}  // namespace vl

#endif
