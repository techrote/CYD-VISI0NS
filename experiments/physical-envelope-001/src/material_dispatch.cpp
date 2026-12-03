#include "material_dispatch.h"

#include <ctype.h>
#include <stdlib.h>

#include "material_thermal.h"
#include "material_vapour.h"
#include "material_fluids.h"
#include "material_wires.h"
#include "material_signal.h"
#include "material_nature.h"
#include "material_caustics.h"
#include "material_prismatic.h"

namespace vl {
namespace {
constexpr size_t kExtendedFieldBytes = 2u * 81u * 61u;
#if defined(ARDUINO_ARCH_ESP32)
uint8_t* g_extendedFieldStorage = nullptr;
#else
uint8_t g_hostExtendedFieldStorage[kExtendedFieldBytes];
uint8_t* g_extendedFieldStorage = g_hostExtendedFieldStorage;
#endif
enum ExtendedOwner { kNoExtendedOwner, kSignalOwner, kNatureOwner, kCausticsOwner };
ExtendedOwner g_extendedOwner = kNoExtendedOwner;

bool sameNameIgnoreCase(const char* left, const char* right) {
    while (*left && *right) {
        if (tolower(static_cast<unsigned char>(*left)) !=
            tolower(static_cast<unsigned char>(*right))) return false;
        ++left;
        ++right;
    }
    return *left == *right;
}

uint8_t* extendedStorage() {
#if defined(ARDUINO_ARCH_ESP32)
    if (!g_extendedFieldStorage) {
        g_extendedFieldStorage = static_cast<uint8_t*>(malloc(kExtendedFieldBytes));
    }
#endif
    return g_extendedFieldStorage;
}
}  // namespace

const char* materialFxName(unsigned effect) {
    static const char* const names[kMaterialFxCount] = {
        "fire", "smoke", "steam", "acid", "water", "mercury", "lava", "wires",
        "neon", "led", "spark", "charged-metal", "circuitry", "rocket", "pipe", "chainlink",
        "foam", "powder", "ice", "wet-stone", "rust", "plant", "fungus", "mite",
        "caustics", "prismatic"};
    return effect < kMaterialFxCount ? names[effect] : "unknown";
}

int parseMaterialFx(const char* name) {
    if (!name) return -1;
    for (unsigned effect = 0; effect < kMaterialFxCount; ++effect) {
        if (sameNameIgnoreCase(name, materialFxName(effect))) return static_cast<int>(effect);
    }
    return -1;
}

size_t materialFxStateBytes(unsigned effect) {
    switch (effect) {
        case kMaterialFire:
        case kMaterialLava: return thermalFxStateBytes();
        case kMaterialSmoke:
        case kMaterialSteam: return vapourFxStateBytes();
        case kMaterialAcid:
        case kMaterialWater:
        case kMaterialMercury: return fluidFxStateBytes();
        case kMaterialWires: return wireFxStateBytes();
        case kMaterialNeon:
        case kMaterialLed:
        case kMaterialSpark:
        case kMaterialChargedMetal:
        case kMaterialCircuitry:
        case kMaterialRocket:
        case kMaterialPipe:
        case kMaterialChainlink: return signalFxStateBytes();
        case kMaterialFoam:
        case kMaterialPowder:
        case kMaterialIce:
        case kMaterialWetStone:
        case kMaterialRust:
        case kMaterialPlant:
        case kMaterialFungus:
        case kMaterialMite: return natureFxStateBytes();
        case kMaterialCaustics: return causticsFxStateBytes();
        case kMaterialPrismatic: return 0U;
        default: return 0;
    }
}

size_t materialFxTotalStateBytes() {
    const size_t activeExtended = signalFxStateBytes() > natureFxStateBytes()
                                      ? signalFxStateBytes() : natureFxStateBytes();
    const size_t activeExtendedState = activeExtended > causticsFxStateBytes()
                                           ? activeExtended : causticsFxStateBytes();
    return thermalFxStateBytes() + vapourFxStateBytes() + fluidFxStateBytes() +
           wireFxStateBytes() + activeExtendedState;
}

size_t materialFxWorkspaceBytes() {
    return kExtendedFieldBytes;
}

bool materialFxSupportsPortrait(unsigned effect) {
    return effect == kMaterialFire || effect == kMaterialSmoke ||
           effect == kMaterialSteam;
}

MaterialViewport materialLandscapeViewport() {
    return MaterialViewport{kMaterialLandscapeWidth, kMaterialLandscapeHeight};
}

MaterialViewport materialPortraitViewport() {
    return MaterialViewport{kMaterialPortraitWidth, kMaterialPortraitHeight};
}

void prepareMaterialFx(uint32_t tick, unsigned effect) {
    if (effect >= kMaterialNeon && effect <= kMaterialChainlink) {
        uint8_t* storage = extendedStorage();
        if (g_extendedOwner != kSignalOwner) setSignalFxStorage(storage, storage ? kExtendedFieldBytes : 0);
        g_extendedOwner = kSignalOwner;
    } else if (effect >= kMaterialFoam && effect <= kMaterialMite) {
        uint8_t* storage = extendedStorage();
        if (g_extendedOwner != kNatureOwner) setNatureFxStorage(storage, storage ? kExtendedFieldBytes : 0);
        g_extendedOwner = kNatureOwner;
    } else if (effect == kMaterialCaustics) {
        uint8_t* storage = extendedStorage();
        if (g_extendedOwner != kCausticsOwner) setCausticsFxStorage(storage, storage ? kExtendedFieldBytes : 0);
        g_extendedOwner = kCausticsOwner;
    }
    switch (effect) {
        case kMaterialFire: prepareThermalFx(tick, 0); break;
        case kMaterialLava: prepareThermalFx(tick, 1); break;
        case kMaterialSmoke: prepareVapourFx(tick, 0); break;
        case kMaterialSteam: prepareVapourFx(tick, 1); break;
        case kMaterialAcid: prepareFluidFx(tick, 0); break;
        case kMaterialWater: prepareFluidFx(tick, 1); break;
        case kMaterialMercury: prepareFluidFx(tick, 2); break;
        case kMaterialWires: prepareWireFx(tick); break;
        case kMaterialNeon: prepareSignalFx(tick, 0); break;
        case kMaterialLed: prepareSignalFx(tick, 1); break;
        case kMaterialSpark: prepareSignalFx(tick, 2); break;
        case kMaterialChargedMetal: prepareSignalFx(tick, 3); break;
        case kMaterialCircuitry: prepareSignalFx(tick, 4); break;
        case kMaterialRocket: prepareSignalFx(tick, 5); break;
        case kMaterialPipe: prepareSignalFx(tick, 6); break;
        case kMaterialChainlink: prepareSignalFx(tick, 7); break;
        case kMaterialFoam: prepareNatureFx(tick, 0); break;
        case kMaterialPowder: prepareNatureFx(tick, 1); break;
        case kMaterialIce: prepareNatureFx(tick, 2); break;
        case kMaterialWetStone: prepareNatureFx(tick, 3); break;
        case kMaterialRust: prepareNatureFx(tick, 4); break;
        case kMaterialPlant: prepareNatureFx(tick, 5); break;
        case kMaterialFungus: prepareNatureFx(tick, 6); break;
        case kMaterialMite: prepareNatureFx(tick, 7); break;
        case kMaterialCaustics: prepareCausticsFx(tick); break;
        case kMaterialPrismatic: break;
        default: break;
    }
}

void renderMaterialFx(uint16_t* dst, int x0, int y0, int width, int rows,
                      uint32_t tick, unsigned effect) {
    switch (effect) {
        case kMaterialFire: renderThermalFx(dst, x0, y0, width, rows, tick, 0); break;
        case kMaterialLava: renderThermalFx(dst, x0, y0, width, rows, tick, 1); break;
        case kMaterialSmoke: renderVapourFx(dst, x0, y0, width, rows, tick, 0); break;
        case kMaterialSteam: renderVapourFx(dst, x0, y0, width, rows, tick, 1); break;
        case kMaterialAcid: renderFluidFx(dst, x0, y0, width, rows, tick, 0); break;
        case kMaterialWater: renderFluidFx(dst, x0, y0, width, rows, tick, 1); break;
        case kMaterialMercury: renderFluidFx(dst, x0, y0, width, rows, tick, 2); break;
        case kMaterialWires: renderWireFx(dst, x0, y0, width, rows, tick); break;
        case kMaterialNeon: renderSignalFx(dst, x0, y0, width, rows, tick, 0); break;
        case kMaterialLed: renderSignalFx(dst, x0, y0, width, rows, tick, 1); break;
        case kMaterialSpark: renderSignalFx(dst, x0, y0, width, rows, tick, 2); break;
        case kMaterialChargedMetal: renderSignalFx(dst, x0, y0, width, rows, tick, 3); break;
        case kMaterialCircuitry: renderSignalFx(dst, x0, y0, width, rows, tick, 4); break;
        case kMaterialRocket: renderSignalFx(dst, x0, y0, width, rows, tick, 5); break;
        case kMaterialPipe: renderSignalFx(dst, x0, y0, width, rows, tick, 6); break;
        case kMaterialChainlink: renderSignalFx(dst, x0, y0, width, rows, tick, 7); break;
        case kMaterialFoam: renderNatureFx(dst, x0, y0, width, rows, tick, 0); break;
        case kMaterialPowder: renderNatureFx(dst, x0, y0, width, rows, tick, 1); break;
        case kMaterialIce: renderNatureFx(dst, x0, y0, width, rows, tick, 2); break;
        case kMaterialWetStone: renderNatureFx(dst, x0, y0, width, rows, tick, 3); break;
        case kMaterialRust: renderNatureFx(dst, x0, y0, width, rows, tick, 4); break;
        case kMaterialPlant: renderNatureFx(dst, x0, y0, width, rows, tick, 5); break;
        case kMaterialFungus: renderNatureFx(dst, x0, y0, width, rows, tick, 6); break;
        case kMaterialMite: renderNatureFx(dst, x0, y0, width, rows, tick, 7); break;
        case kMaterialCaustics: renderCausticsFx(dst, x0, y0, width, rows, tick); break;
        case kMaterialPrismatic: renderPrismaticTexture(dst, x0, y0, width, rows, tick); break;
        default: break;
    }
}

void renderMaterialFxViewport(uint16_t* dst, int x0, int y0, int width,
                              int rows, uint32_t tick, unsigned effect,
                              MaterialViewport viewport) {
    if (viewport.width == kMaterialLandscapeWidth &&
        viewport.height == kMaterialLandscapeHeight) {
        renderMaterialFx(dst, x0, y0, width, rows, tick, effect);
        return;
    }
    if (viewport.width != kMaterialPortraitWidth ||
        viewport.height != kMaterialPortraitHeight ||
        !materialFxSupportsPortrait(effect)) return;

    switch (effect) {
        case kMaterialFire:
            renderThermalFirePortrait(dst, x0, y0, width, rows, tick);
            break;
        case kMaterialSmoke:
            renderVapourFxPortrait(dst, x0, y0, width, rows, tick, 0U);
            break;
        case kMaterialSteam:
            renderVapourFxPortrait(dst, x0, y0, width, rows, tick, 1U);
            break;
        default:
            break;
    }
}

}  // namespace vl
