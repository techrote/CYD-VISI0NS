#include "../src/lab_kernels.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {
constexpr int kPanelWidth = 320;
constexpr int kPanelHeight = 240;
constexpr int kCanvasWidth = kPanelWidth * 2;
constexpr int kCanvasHeight = kPanelHeight * 2;
constexpr int kFrameCount = 240;
constexpr uint32_t kCellSeed = 0x51a7e123U;
constexpr uint32_t kFeedbackSeed = 0x51a7e124U;

void setCell(vl::DemoState *state, int x, int y) {
    const size_t index = static_cast<size_t>(y) * (160U / 8U) + static_cast<size_t>(x / 8);
    state->cell_a[index] |= static_cast<uint8_t>(1U << (x & 7));
}

void seedLifePatterns(vl::DemoState *state) {
    // Four differently oriented gliders make motion easy to see at this scale.
    static constexpr int glider[5][2] = {{1, 0}, {2, 1}, {0, 2}, {1, 2}, {2, 2}};
    static constexpr int origins[4][2] = {{18, 18}, {112, 20}, {24, 78}, {116, 82}};
    for (int orientation = 0; orientation < 4; ++orientation) {
        for (const auto &cell : glider) {
            int x = cell[0], y = cell[1];
            for (int turn = 0; turn < orientation; ++turn) {
                const int next_x = 2 - y;
                y = x;
                x = next_x;
            }
            setCell(state, origins[orientation][0] + x, origins[orientation][1] + y);
        }
    }

    // A blinker and a toad oscillator add stationary periodic structure.
    setCell(state, 76, 50);
    setCell(state, 77, 50);
    setCell(state, 78, 50);
    static constexpr int toad[6][2] = {{1, 0}, {2, 0}, {3, 0}, {0, 1}, {1, 1}, {2, 1}};
    for (const auto &cell : toad) setCell(state, 67 + cell[0], 80 + cell[1]);
}

inline uint8_t expand5(uint16_t value) {
    return static_cast<uint8_t>((value << 3U) | (value >> 2U));
}

inline uint8_t expand6(uint16_t value) {
    return static_cast<uint8_t>((value << 2U) | (value >> 4U));
}

void writePixel(uint8_t *dst, uint16_t rgb565) {
    dst[0] = expand5(static_cast<uint16_t>((rgb565 >> 11U) & 31U));
    dst[1] = expand6(static_cast<uint16_t>((rgb565 >> 5U) & 63U));
    dst[2] = expand5(static_cast<uint16_t>(rgb565 & 31U));
}

void copyPanel(const uint16_t *src, uint8_t *canvas, int panel_x, int panel_y) {
    for (int y = 0; y < kPanelHeight; ++y) {
        const uint16_t *in = src + y * kPanelWidth;
        uint8_t *out = canvas + ((panel_y + y) * kCanvasWidth + panel_x) * 3;
        for (int x = 0; x < kPanelWidth; ++x) writePixel(out + x * 3, in[x]);
    }
}
} // namespace

int main() {
    vl::initTables();
    vl::setFastSimulation(true);

    vl::DemoState cellular{};
    vl::DemoState feedback{};
    if (!vl::allocateDemoState(&cellular, vl::Scene::Cellular)) {
        std::fprintf(stderr, "could not allocate cellular state\n");
        return 2;
    }
    if (!vl::allocateDemoState(&feedback, vl::Scene::Feedback)) {
        std::fprintf(stderr, "could not allocate feedback state\n");
        vl::releaseDemoState(&cellular);
        return 2;
    }
    vl::resetDemoState(&cellular, kCellSeed);
    seedLifePatterns(&cellular);
    vl::resetDemoState(&feedback, kFeedbackSeed);

    std::vector<uint16_t> plasma(kPanelWidth * kPanelHeight);
    std::vector<uint16_t> interference(kPanelWidth * kPanelHeight);
    std::vector<uint16_t> life(kPanelWidth * kPanelHeight);
    std::vector<uint16_t> feedback_image(kPanelWidth * kPanelHeight);
    std::vector<uint8_t> canvas(static_cast<size_t>(kCanvasWidth) * kCanvasHeight * 3U);

    for (uint32_t frame = 0; frame < kFrameCount; ++frame) {
        // Match the firmware's advance-before-display order for stateful scenes.
        vl::advanceDemoState(&cellular, vl::Scene::Cellular);
        vl::advanceDemoState(&feedback, vl::Scene::Feedback);

        vl::renderRgb565(plasma.data(), 0, 0, kPanelWidth, kPanelHeight,
                         vl::Scene::Plasma, nullptr, frame);
        vl::renderRgb565(interference.data(), 0, 0, kPanelWidth, kPanelHeight,
                         vl::Scene::Interference, nullptr, frame);
        vl::renderRgb565(life.data(), 0, 0, kPanelWidth, kPanelHeight,
                         vl::Scene::Cellular, &cellular, frame);
        vl::renderRgb565(feedback_image.data(), 0, 0, kPanelWidth, kPanelHeight,
                         vl::Scene::Feedback, &feedback, frame);

        copyPanel(plasma.data(), canvas.data(), 0, 0);
        copyPanel(interference.data(), canvas.data(), kPanelWidth, 0);
        copyPanel(life.data(), canvas.data(), 0, kPanelHeight);
        copyPanel(feedback_image.data(), canvas.data(), kPanelWidth, kPanelHeight);

        if (std::fwrite(canvas.data(), 1, canvas.size(), stdout) != canvas.size()) {
            std::fprintf(stderr, "short frame write at frame %u\n", frame);
            vl::releaseDemoState(&cellular);
            vl::releaseDemoState(&feedback);
            return 3;
        }
    }

    vl::releaseDemoState(&cellular);
    vl::releaseDemoState(&feedback);
    if (std::fflush(stdout) != 0) {
        std::fprintf(stderr, "could not flush RGB frame stream\n");
        return 4;
    }
    return 0;
}
