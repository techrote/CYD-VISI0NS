#include "contrast_inversion.h"

#ifdef _WIN32
#define _CRT_SECURE_NO_WARNINGS
#endif

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using namespace contrast_inversion;

static bool writePpm(const char* path, const uint16_t* frame) {
#if defined(_MSC_VER)
    FILE* file = 0;
    if (fopen_s(&file, path, "wb") != 0) return false;
#else
    FILE* file = fopen(path, "wb");
    if (!file) return false;
#endif
    fprintf(file, "P6\n%d %d\n255\n", kWidth, kHeight);
    for (int i = 0; i < kPixels; ++i) {
        uint8_t rgb[3];
        unpack565(frame[i], &rgb[0], &rgb[1], &rgb[2]);
        if (fwrite(rgb, 1, sizeof(rgb), file) != sizeof(rgb)) {
            fclose(file);
            return false;
        }
    }
    return fclose(file) == 0;
}

static uint16_t at(const uint16_t* frame, int x, int y) {
    return frame[y * kWidth + x];
}

static void checkRows(Effect effect, const Controls& controls, const uint16_t* frame) {
    uint16_t row[kWidth];
    for (int y = 0; y < kHeight; ++y) {
        renderRow(effect, controls, y, row);
        assert(memcmp(row, frame + y * kWidth, sizeof(row)) == 0);
    }
}

static void save(const char* output, const char* name, const uint16_t* frame) {
    char path[1024];
    const int n = snprintf(path, sizeof(path), "%s/%s.ppm", output, name);
    assert(n > 0 && static_cast<size_t>(n) < sizeof(path));
    if (!writePpm(path, frame)) {
        fprintf(stderr, "could not write %s\n", path);
        exit(2);
    }
}

int main(int argc, char** argv) {
    const char* output = argc > 1 ? argv[1] : "previews";
    uint16_t* frame = static_cast<uint16_t*>(malloc(sizeof(uint16_t) * kPixels));
    assert(frame != 0);

    // Exhaustive integer oracle for the 8-bit blend, including both endpoints.
    for (unsigned y = 0; y <= 255; ++y) {
        for (unsigned mix = 0; mix <= 255; ++mix) {
            const unsigned expected = (y * (255u - mix) + (255u - y) * mix + 127u) / 255u;
            assert(invertMix(static_cast<uint8_t>(y), static_cast<uint8_t>(mix)) == expected);
        }
        assert(invertMix(static_cast<uint8_t>(y), 0) == y);
        assert(invertMix(static_cast<uint8_t>(y), 255) == 255u - y);
    }
    assert(invertMix(0, 128) == 127 || invertMix(0, 128) == 128);
    assert(invertMix(255, 128) == 127 || invertMix(255, 128) == 128);

    Controls controls = {220, MotionMode::Static, 0};
    assert(effectiveStrength(controls) == 220);
    controls.strength = 255;
    controls.motion = MotionMode::Augment;
    controls.phase = 0;
    assert(effectiveStrength(controls) == 0);
    controls.phase = 255;
    assert(effectiveStrength(controls) == 255);
    controls.phase = 511;
    assert(effectiveStrength(controls) == 0);
    controls.motion = MotionMode::Cancel;
    controls.phase = 0;
    assert(effectiveStrength(controls) == 255);
    controls.phase = 255;
    assert(effectiveStrength(controls) == 0);
    controls.phase = 511;
    assert(effectiveStrength(controls) == 255);

    // Invert transition samples demonstrate preserve, neutral midpoint, inverse.
    controls.motion = MotionMode::Static;
    const uint8_t mixes[] = {0, 64, 128, 192, 255};
    const char* invert_names[] = {
        "invert_mix_000", "invert_mix_064", "invert_mix_128",
        "invert_mix_192", "invert_mix_255"
    };
    for (unsigned i = 0; i < sizeof(mixes) / sizeof(mixes[0]); ++i) {
        controls.strength = mixes[i];
        render(Effect::InvertMix, controls, frame);
        checkRows(Effect::InvertMix, controls, frame);
        save(output, invert_names[i], frame);
    }

    // Canonical scintillating grid: black field, gray rails, white disks.
    controls.strength = 255;
    render(Effect::ScintillatingGrid, controls, frame);
    checkRows(Effect::ScintillatingGrid, controls, frame);
    assert(at(frame, 12, 12) == gray565(0));
    assert(at(frame, 0, 12) == gray565(118));
    assert(at(frame, 0, 0) == gray565(255));
    save(output, "scintillating_grid", frame);

    // Simultaneous contrast: equal, unbordered targets directly on both surrounds.
    controls.strength = 255;
    render(Effect::SimultaneousContrast, controls, frame);
    checkRows(Effect::SimultaneousContrast, controls, frame);
    assert(at(frame, 80, 120) == gray565(128));
    assert(at(frame, 240, 120) == gray565(128));
    assert(at(frame, 20, 20) == gray565(46));
    assert(at(frame, 180, 20) == gray565(210));
    assert(at(frame, 111, 120) == gray565(128));
    assert(at(frame, 112, 120) == gray565(46));
    assert(at(frame, 208, 120) == gray565(210));
    assert(at(frame, 209, 120) == gray565(128));
    save(output, "simultaneous_contrast", frame);
    controls.strength = 255;
    controls.motion = MotionMode::Cancel;
    controls.phase = 255;
    render(Effect::SimultaneousContrast, controls, frame);
    assert(at(frame, 20, 20) == gray565(128));
    assert(at(frame, 180, 20) == gray565(128));

    // Cornsweet: far fields are equal; edge ramps have opposing signs.
    controls.motion = MotionMode::Static;
    render(Effect::CornsweetEdge, controls, frame);
    checkRows(Effect::CornsweetEdge, controls, frame);
    assert(at(frame, 20, 120) == gray565(128));
    assert(at(frame, 300, 120) == gray565(128));
    assert(at(frame, 159, 120) > gray565(128));
    assert(at(frame, 160, 120) < gray565(128));
    save(output, "cornsweet_edge", frame);

    // Check complete frame dimensions and grayscale channel agreement.
    for (int i = 0; i < kPixels; ++i) {
        uint8_t r, g, b;
        unpack565(frame[i], &r, &g, &b);
        assert(r == b);
        assert((r > g ? r - g : g - r) <= 6);
    }

    free(frame);
    printf("PASS: 4 native 320x240 grayscale effects; blend oracle 65,536 pairs; motion and scene invariants checked.\n");
    printf("PPM preview frames written under: %s\n", output);
    return 0;
}
