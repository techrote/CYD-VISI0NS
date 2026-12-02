#pragma once

#include <stddef.h>
#include <stdint.h>

namespace vl {

// 320x240 procedural presentations inspired by CyberSand's Smoke and Steam
// material finishes. Time is a nominal 30 Hz tick for deterministic captures.
// The cached field is single-owner: prepare/render for this module must not
// overlap between tasks. A render call may cover any in-bounds crop or tile.
void prepareVapourFx(uint32_t tick, unsigned effect);
void renderVapourFx(uint16_t* dst, int x0, int y0, int width, int rows,
                    uint32_t tick, unsigned effect);
// Portrait presentations of Smoke and Steam. Coordinates are in a 240x320
// logical viewport mapped into the stable 320x240 design-space field.
void renderVapourFxPortrait(uint16_t* dst, int x0, int y0, int width,
                            int rows, uint32_t tick, unsigned effect);
// Full-viewport texture auditions: retain the smoke/steam field and palette
// work while bypassing the semantic plume/edge envelope.
void renderVapourFxPortraitFullscreen(uint16_t* dst, int x0, int y0, int width,
                                     int rows, uint32_t tick, unsigned effect);
// Full-screen portrait field with fixed spatial coordinates. Colour glints
// continue to animate, but the procedural field and fleck positions do not pan.
void renderVapourFxPortraitFullscreenNoPan(uint16_t* dst, int x0, int y0,
                                          int width, int rows, uint32_t tick,
                                          unsigned effect);
// Explicitly lower-detail steam experiment: renders one plume in the same
// native portrait viewport while retaining the shared field, colour, glints,
// and LCD transfer path. The normal portrait steam renderer remains two-plume.
void prepareVapourFxPortrait(uint32_t tick, unsigned effect);
void renderSteamPortraitSingleStream(uint16_t* dst, int x0, int y0, int width,
                                    int rows, uint32_t tick);
const char* vapourFxName(unsigned effect);
size_t vapourFxStateBytes();

} // namespace vl
