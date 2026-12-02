#include "material_holocraft.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

namespace {

uint32_t fnvRgb565(const std::vector<uint16_t>& pixels) {
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < pixels.size(); ++i) {
        hash = (hash ^ static_cast<uint8_t>(pixels[i])) * 16777619u;
        hash = (hash ^ static_cast<uint8_t>(pixels[i] >> 8)) * 16777619u;
    }
    return hash;
}

bool equalPixels(const std::vector<uint16_t>& a,
                 const std::vector<uint16_t>& b) {
    return a.size() == b.size() &&
           memcmp(a.data(), b.data(), a.size() * sizeof(uint16_t)) == 0;
}

bool writePpm(const char* path, const std::vector<uint16_t>& pixels) {
    FILE* file = fopen(path, "wb");
    if (!file) return false;
    fprintf(file, "P6\n320 240\n255\n");
    bool okay = true;
    for (size_t i = 0; i < pixels.size() && okay; ++i) {
        const uint16_t p = pixels[i];
        const uint8_t rgb[3] = {
            static_cast<uint8_t>(((p >> 11) & 31u) * 255u / 31u),
            static_cast<uint8_t>(((p >> 5) & 63u) * 255u / 63u),
            static_cast<uint8_t>((p & 31u) * 255u / 31u)};
        okay = fwrite(rgb, 1, sizeof(rgb), file) == sizeof(rgb);
    }
    if (fclose(file) != 0) okay = false;
    return okay;
}

bool check(bool condition, const char* name) {
    if (condition) return true;
    fprintf(stderr, "FAIL holo-craft check=%s\n", name);
    return false;
}

unsigned countColor(const std::vector<uint16_t>& pixels, uint16_t color) {
    unsigned count = 0;
    for (size_t i = 0; i < pixels.size(); ++i)
        if (pixels[i] == color) ++count;
    return count;
}

unsigned countChanged(const std::vector<uint16_t>& pixels, uint16_t sentinel) {
    unsigned count = 0;
    for (size_t i = 0; i < pixels.size(); ++i)
        if (pixels[i] != sentinel) ++count;
    return count;
}

bool makeScene(std::vector<uint16_t>& pixels, uint32_t tick) {
    const size_t count = static_cast<size_t>(vl::kHoloCraftWidth) * vl::kHoloCraftHeight;
    if (pixels.size() != count) return false;
    vl::renderHoloCraft(pixels.data(), 0, 0, vl::kHoloCraftWidth,
                        vl::kHoloCraftHeight, tick);
    int farX = 0, farY = 0, nearX = 0, nearY = 0;
    uint16_t farScale = 0, nearScale = 0;
    if (!vl::projectHoloCraftPoint(-176, -40, 320, &farX, &farY, &farScale) ||
        !vl::projectHoloCraftPoint(105, -5, 180, &nearX, &nearY, &nearScale))
        return false;
    vl::compositeHoloCraftComponent(pixels.data(), 0, 0, vl::kHoloCraftWidth,
                                   vl::kHoloCraftHeight, farX, farY, farScale, tick,
                                   vl::HoloCraftComponent::Obstacle);
    vl::compositeHoloCraftComponent(pixels.data(), 0, 0, vl::kHoloCraftWidth,
                                   vl::kHoloCraftHeight, nearX, nearY, nearScale, tick + 11u,
                                   vl::HoloCraftComponent::Obstacle);
    return true;
}

bool makeRunScene(std::vector<uint16_t>& pixels, uint32_t tick,
                  uint32_t progress, int pilotOffset) {
    const size_t count = static_cast<size_t>(vl::kHoloCraftWidth) * vl::kHoloCraftHeight;
    if (pixels.size() != count || pilotOffset < -96 || pilotOffset > 96) return false;
    vl::renderHoloCraftRunFrame(pixels.data(), 0, 0, vl::kHoloCraftWidth,
                                vl::kHoloCraftHeight, tick, progress, pilotOffset);
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    using namespace vl;
    const char* previewPath = 0;
    uint32_t previewTick = 17;
    uint32_t previewProgress = 0;
    int previewPilotOffset = 0;
    bool scenePreview = false;
    bool runPreview = false;
    if (argc >= 3 && argc <= 6 &&
        (strcmp(argv[1], "--preview") == 0 ||
         strcmp(argv[1], "--scene-preview") == 0 ||
         strcmp(argv[1], "--run-preview") == 0)) {
        runPreview = strcmp(argv[1], "--run-preview") == 0;
        scenePreview = strcmp(argv[1], "--scene-preview") == 0;
        if (!runPreview && argc > 4) {
            fprintf(stderr, "usage: material_holocraft_check [--preview|--scene-preview <path.ppm> [tick]]\n");
            return 2;
        }
        previewPath = argv[2];
        if (argc >= 4) previewTick = static_cast<uint32_t>(strtoul(argv[3], 0, 10));
        if (runPreview && argc >= 5)
            previewProgress = static_cast<uint32_t>(strtoul(argv[4], 0, 10));
        if (runPreview && argc >= 6)
            previewPilotOffset = static_cast<int>(strtol(argv[5], 0, 10));
    } else if (argc != 1) {
        fprintf(stderr, "usage: material_holocraft_check [--preview|--scene-preview <path.ppm> [tick] | --run-preview <path.ppm> [tick [progress [pilot_offset]]]]\n");
        return 2;
    }

    const size_t pixelCount = static_cast<size_t>(kHoloCraftWidth) * kHoloCraftHeight;
    const uint16_t sentinel = 0x5a5au;
    std::vector<uint16_t> full(pixelCount, 0);
    std::vector<uint16_t> replay(pixelCount, 0);
    std::vector<uint16_t> tiled(pixelCount, 0xa55au);
    bool okay = true;

    renderHoloCraft(full.data(), 0, 0, kHoloCraftWidth, kHoloCraftHeight, 17);
    const uint32_t hash17 = fnvRgb565(full);
    printf("HOLOCRAFT tick=17 fnv1a=%08x state_bytes=%lu\n", hash17,
           static_cast<unsigned long>(holoCraftStateBytes()));
    okay &= check(hash17 == 0x304b7eeeu, "frozen-tick17-hash");
    okay &= check(holoCraftStateBytes() == 0u, "no-persistent-full-frame-state");

    int projectedX = 0, projectedY = 0, farProjectedX = 0, farProjectedY = 0;
    uint16_t nearScale = 0, farScale = 0;
    okay &= check(projectHoloCraftPoint(100, 30, 128, &projectedX, &projectedY, &nearScale),
                  "perspective-near-projection");
    okay &= check(projectHoloCraftPoint(100, 30, 256, &farProjectedX, &farProjectedY,
                                        &farScale), "perspective-far-projection");
    okay &= check(projectedX == 260 && projectedY == 90 && nearScale == 256u &&
                  farProjectedX == 210 && farProjectedY == 75 && farScale == 128u,
                  "perspective-projection-values");
    okay &= check(!projectHoloCraftPoint(0, 0, 0, &projectedX, &projectedY, &nearScale) &&
                  !projectHoloCraftPoint(0, 0, 128, 0, &projectedY, &nearScale),
                  "perspective-invalid-input-guards");

    const unsigned hullPixels = static_cast<unsigned>(pixelCount - countColor(full, 0x0000u));
    const unsigned brightEnginePixels = countColor(full, 0x35f8u) + countColor(full, 0xdfffu);
    unsigned coolHuePixels = 0;
    unsigned violetPixels = 0;
    for (size_t i = 0; i < full.size(); ++i) {
        const uint16_t p = full[i];
        const unsigned r = (p >> 11) & 31u, g = (p >> 5) & 63u, b = p & 31u;
        if (b > r && b > g / 2u && p != 0x0000u) ++coolHuePixels;
        if (r > 7u && b > 12u && b > r && g < 48u) ++violetPixels;
    }
    printf("HOLOCRAFT_COVERAGE hull_or_light=%u engine_cyan=%u cool_hue=%u violet_accent=%u\n",
           hullPixels, brightEnginePixels, coolHuePixels, violetPixels);
    okay &= check(hullPixels > 6500u, "broad-native-ship-silhouette");
    okay &= check(brightEnginePixels > 80u, "three-bright-engine-glows");
    okay &= check(coolHuePixels > 200u, "coherent-cool-hue-variation");
    okay &= check(violetPixels > 20u, "restrained-violet-accent");

    renderHoloCraft(replay.data(), 0, 0, kHoloCraftWidth, kHoloCraftHeight, 17);
    okay &= check(equalPixels(full, replay), "deterministic-replay");
    renderHoloCraft(replay.data(), 0, 0, kHoloCraftWidth, kHoloCraftHeight, 18);
    okay &= check(fnvRgb565(full) != fnvRgb565(replay), "tick-animates-lighting");
    renderHoloCraft(replay.data(), 0, 0, kHoloCraftWidth, kHoloCraftHeight, 17);
    okay &= check(equalPixels(full, replay), "replay-after-phase-change");

    memset(tiled.data(), 0xa5, tiled.size() * sizeof(uint16_t));
    for (int y = 0; y < kHoloCraftHeight; y += 13) {
        const int rows = (y + 13 <= kHoloCraftHeight) ? 13 : kHoloCraftHeight - y;
        renderHoloCraft(tiled.data() + y * kHoloCraftWidth, 0, y,
                        kHoloCraftWidth, rows, 17);
    }
    okay &= check(equalPixels(full, tiled), "13-row-strip-equivalence");

    const int cropX = 47, cropY = 39, cropW = 163, cropH = 127;
    std::vector<uint16_t> crop(static_cast<size_t>(cropW) * cropH, 0);
    renderHoloCraft(crop.data(), cropX, cropY, cropW, cropH, 17);
    bool cropMatches = true;
    for (int y = 0; y < cropH && cropMatches; ++y)
        cropMatches = memcmp(crop.data() + y * cropW,
                             full.data() + (cropY + y) * kHoloCraftWidth + cropX,
                             cropW * sizeof(uint16_t)) == 0;
    okay &= check(cropMatches, "crop-equivalence");

    renderHoloCraft(full.data(), 0, 0, kHoloCraftWidth, kHoloCraftHeight, 90);
    const uint32_t hash90 = fnvRgb565(full);
    printf("HOLOCRAFT tick=90 fnv1a=%08x\n", hash90);
    okay &= check(hash90 == 0x97ec5f7bu, "frozen-tick90-hash");
    okay &= check(hash90 != hash17, "pulse-phase-changes-frame");
    renderHoloCraft(replay.data(), 0, 0, kHoloCraftWidth, kHoloCraftHeight, 90);
    okay &= check(equalPixels(full, replay), "replay-tick90");

    // Transparent ship composition: preserves untouched pixels and translates
    // byte-identically when its anchor moves without crossing a screen edge.
    std::vector<uint16_t> ship(pixelCount, sentinel);
    std::vector<uint16_t> shipReplay(pixelCount, sentinel);
    std::vector<uint16_t> shipShifted(pixelCount, sentinel);
    compositeHoloCraftComponent(ship.data(), 0, 0, kHoloCraftWidth,
                               kHoloCraftHeight, 160, 127, 256u, 17,
                               HoloCraftComponent::Ship);
    compositeHoloCraftComponent(shipReplay.data(), 0, 0, kHoloCraftWidth,
                               kHoloCraftHeight, 160, 127, 256u, 17,
                               HoloCraftComponent::Ship);
    okay &= check(equalPixels(ship, shipReplay), "ship-component-replay");
    okay &= check(countChanged(ship, sentinel) > 5000u, "ship-component-visible");
    okay &= check(ship[0] == sentinel && ship[pixelCount - 1] == sentinel,
                  "ship-component-transparent-outside");
    compositeHoloCraftComponent(shipShifted.data(), 0, 0, kHoloCraftWidth,
                               kHoloCraftHeight, 150, 137, 256u, 17,
                               HoloCraftComponent::Ship);
    bool translated = true;
    for (int y = 0; y < kHoloCraftHeight && translated; ++y) {
        for (int x = 0; x < kHoloCraftWidth; ++x) {
            const uint16_t p = ship[y * kHoloCraftWidth + x];
            if (p == sentinel) continue;
            if (shipShifted[(y + 10) * kHoloCraftWidth + (x - 10)] != p) {
                translated = false;
                break;
            }
        }
    }
    okay &= check(translated, "ship-component-translation");

    // Obstacles are independent compositing objects with phase-controlled light.
    std::vector<uint16_t> obstacle(pixelCount, sentinel);
    std::vector<uint16_t> obstacleReplay(pixelCount, sentinel);
    std::vector<uint16_t> obstacleNext(pixelCount, sentinel);
    compositeHoloCraftComponent(obstacle.data(), 0, 0, kHoloCraftWidth,
                               kHoloCraftHeight, 78, 84, 256u, 31,
                               HoloCraftComponent::Obstacle);
    compositeHoloCraftComponent(obstacleReplay.data(), 0, 0, kHoloCraftWidth,
                               kHoloCraftHeight, 78, 84, 256u, 31,
                               HoloCraftComponent::Obstacle);
    okay &= check(equalPixels(obstacle, obstacleReplay), "obstacle-component-replay");
    okay &= check(countChanged(obstacle, sentinel) > 700u, "obstacle-visible");
    okay &= check(obstacle[84 * kHoloCraftWidth + 78] != sentinel,
                  "obstacle-core-present");
    compositeHoloCraftComponent(obstacleNext.data(), 0, 0, kHoloCraftWidth,
                               kHoloCraftHeight, 78, 84, 256u, 32,
                               HoloCraftComponent::Obstacle);
    okay &= check(fnvRgb565(obstacle) != fnvRgb565(obstacleNext),
                  "obstacle-phase-animates");

    std::vector<uint16_t> obstacleFar(pixelCount, sentinel);
    std::vector<uint16_t> obstacleNear(pixelCount, sentinel);
    compositeHoloCraftComponent(obstacleFar.data(), 0, 0, kHoloCraftWidth,
                               kHoloCraftHeight, 160, 120, 128u, 31,
                               HoloCraftComponent::Obstacle);
    compositeHoloCraftComponent(obstacleNear.data(), 0, 0, kHoloCraftWidth,
                               kHoloCraftHeight, 160, 120, 512u, 31,
                               HoloCraftComponent::Obstacle);
    okay &= check(countChanged(obstacleNear, sentinel) >
                  countChanged(obstacleFar, sentinel) * 2u,
                  "depth-scale-rasterizes-at-native-resolution");

    // Full tile, strips and crop must agree for transparent obstacle rendering.
    std::vector<uint16_t> obstacleTiled(pixelCount, sentinel);
    for (int y = 0; y < kHoloCraftHeight; y += 17) {
        const int rows = (y + 17 <= kHoloCraftHeight) ? 17 : kHoloCraftHeight - y;
        compositeHoloCraftComponent(obstacleTiled.data() + y * kHoloCraftWidth,
                                    0, y, kHoloCraftWidth, rows, 78, 84, 256u, 31,
                                    HoloCraftComponent::Obstacle);
    }
    okay &= check(equalPixels(obstacle, obstacleTiled), "obstacle-strip-equivalence");
    std::vector<uint16_t> obstacleCrop(static_cast<size_t>(cropW) * cropH, sentinel);
    compositeHoloCraftComponent(obstacleCrop.data(), cropX, cropY, cropW, cropH,
                                78, 84, 256u, 31, HoloCraftComponent::Obstacle);
    bool obstacleCropMatches = true;
    for (int y = 0; y < cropH && obstacleCropMatches; ++y)
        obstacleCropMatches = memcmp(obstacleCrop.data() + y * cropW,
                                     obstacle.data() + (cropY + y) * kHoloCraftWidth + cropX,
                                     cropW * sizeof(uint16_t)) == 0;
    okay &= check(obstacleCropMatches, "obstacle-crop-equivalence");

    // The standalone run-frame facade exposes deterministic progress and pilot
    // position inputs while reusing the same projected low-bit components.
    std::vector<uint16_t> runFrame(pixelCount, 0);
    std::vector<uint16_t> runReplay(pixelCount, 0);
    std::vector<uint16_t> runNext(pixelCount, 0);
    std::vector<uint16_t> runSteered(pixelCount, 0);
    std::vector<uint16_t> runExtreme(pixelCount, 0);
    std::vector<uint16_t> runTiled(pixelCount, 0xa55au);
    renderHoloCraftRunFrame(runFrame.data(), 0, 0, kHoloCraftWidth,
                            kHoloCraftHeight, 17, 0, 0);
    renderHoloCraftRunFrame(runReplay.data(), 0, 0, kHoloCraftWidth,
                            kHoloCraftHeight, 17, 0, 0);
    const uint32_t runHash = fnvRgb565(runFrame);
    printf("HOLOCRAFT_RUN tick=17 progress=0 pilot=0 fnv1a=%08x\n", runHash);
    printf("HOLOCRAFT_ROUTE outer_rails=%u floor_fill=%u beams=%u\n",
           countColor(runFrame, 0x00c9u), countColor(runFrame, 0x0022u),
           countColor(runFrame, 0x01efu));
    okay &= check(runHash == 0x25626ed4u, "frozen-run-frame-reference");
    okay &= check(countColor(runFrame, 0x00c9u) > 100u, "perspective-trench-rails");
    okay &= check(countColor(runFrame, 0x0022u) > 100u, "filled-perspective-floor");
    okay &= check(countColor(runFrame, 0x01efu) > 30u, "progress-depth-crossbeams");
    okay &= check(equalPixels(runFrame, runReplay), "run-frame-deterministic-replay");
    renderHoloCraftRunFrame(runNext.data(), 0, 0, kHoloCraftWidth,
                            kHoloCraftHeight, 17, 47, 0);
    okay &= check(fnvRgb565(runFrame) != fnvRgb565(runNext), "run-progress-moves-obstacles");
    renderHoloCraftRunFrame(runSteered.data(), 0, 0, kHoloCraftWidth,
                            kHoloCraftHeight, 17, 0, 28);
    okay &= check(fnvRgb565(runFrame) != fnvRgb565(runSteered), "run-pilot-anchor-moves-ship");
    renderHoloCraftRunFrame(runExtreme.data(), 0, 0, kHoloCraftWidth,
                            kHoloCraftHeight, UINT32_MAX, UINT32_MAX, 0);
    okay &= check(fnvRgb565(runFrame) != fnvRgb565(runExtreme),
                  "run-large-progress-remains-deterministic");
    for (int y = 0; y < kHoloCraftHeight; y += 19) {
        const int rows = (y + 19 <= kHoloCraftHeight) ? 19 : kHoloCraftHeight - y;
        renderHoloCraftRunFrame(runTiled.data() + y * kHoloCraftWidth, 0, y,
                                kHoloCraftWidth, rows, 17, 0, 0);
    }
    okay &= check(equalPixels(runFrame, runTiled), "run-frame-strip-equivalence");
    std::vector<uint16_t> runCrop(static_cast<size_t>(cropW) * cropH, 0);
    renderHoloCraftRunFrame(runCrop.data(), cropX, cropY, cropW, cropH,
                            17, 0, 0);
    bool runCropMatches = true;
    for (int y = 0; y < cropH && runCropMatches; ++y)
        runCropMatches = memcmp(runCrop.data() + y * cropW,
                                runFrame.data() + (cropY + y) * kHoloCraftWidth + cropX,
                                cropW * sizeof(uint16_t)) == 0;
    okay &= check(runCropMatches, "run-frame-crop-equivalence");

    // Layering must leave the earlier ship and remote background intact.
    std::vector<uint16_t> layered(pixelCount, sentinel);
    compositeHoloCraftComponent(layered.data(), 0, 0, kHoloCraftWidth,
                               kHoloCraftHeight, 160, 127, 256u, 17,
                               HoloCraftComponent::Ship);
    compositeHoloCraftComponent(layered.data(), 0, 0, kHoloCraftWidth,
                               kHoloCraftHeight, 58, 55, 256u, 19,
                               HoloCraftComponent::Obstacle);
    okay &= check(layered[0] == sentinel &&
                  layered[194 * kHoloCraftWidth + 160] == ship[194 * kHoloCraftWidth + 160],
                  "component-layering-preserves-prior-pixels");

    uint16_t guarded[8] = {0x1111u, 0x2222u, 0x3333u, 0x4444u,
                           0x5555u, 0x6666u, 0x7777u, 0x8888u};
    compositeHoloCraftComponent(guarded + 1, 10, 10, 3, 2, 160, 127, 256u, 27,
                                HoloCraftComponent::Ship);
    okay &= check(guarded[0] == 0x1111u && guarded[7] == 0x8888u,
                  "component-write-guards");
    compositeHoloCraftComponent(guarded + 1, -1, 0, 3, 2, 160, 127, 256u, 27,
                                HoloCraftComponent::Ship);
    compositeHoloCraftComponent(guarded + 1, 319, 0, 3, 2, 160, 127, 256u, 27,
                                HoloCraftComponent::Ship);
    compositeHoloCraftComponent(guarded + 1, 0, 239, 3, 2, 160, 127, 256u, 27,
                                HoloCraftComponent::Obstacle);
    compositeHoloCraftComponent(guarded + 1, 0, 0, 3, 2, 4096, 127, 256u, 27,
                                HoloCraftComponent::Ship);
    compositeHoloCraftComponent(guarded + 1, 0, 0, 3, 2, 160, 127, 0u, 27,
                                HoloCraftComponent::Ship);
    renderHoloCraft(guarded + 1, 0, 0, 3, 2, 27);
    renderHoloCraft(0, 0, 0, 3, 2, 27);
    renderHoloCraftRunFrame(guarded + 1, 0, 0, 3, 2, 27, 0, 97);
    okay &= check(guarded[0] == 0x1111u && guarded[7] == 0x8888u,
                  "invalid-input-no-write");

    if (previewPath) {
        std::vector<uint16_t> preview(pixelCount, 0);
        const bool made = runPreview ? makeRunScene(preview, previewTick,
                                                    previewProgress, previewPilotOffset) :
            (scenePreview ? makeScene(preview, previewTick) :
            (renderHoloCraft(preview.data(), 0, 0, kHoloCraftWidth,
                             kHoloCraftHeight, previewTick), true));
        if (!made || !writePpm(previewPath, preview)) {
            fprintf(stderr, "FAIL holo-craft preview-write\n");
            okay = false;
        } else {
            printf("HOLOCRAFT_PREVIEW mode=%s path=%s tick=%lu\n",
                   runPreview ? "run" : (scenePreview ? "scene" : "ship"), previewPath,
                   static_cast<unsigned long>(previewTick));
        }
    }

    printf("HOLOCRAFT_CHECK %s\n", okay ? "PASS" : "FAIL");
    return okay ? 0 : 1;
}
