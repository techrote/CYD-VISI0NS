#include <array>
#include <cstdint>
#include <cstdio>

#include "../../geometric/illusion_geometry.h"
#include "../../contrast-inversion/contrast_inversion.h"
#include "../../motion/motion_illusions.h"
#include "../../shader-textures/flow/shader_flow.h"
#include "../../shader-textures/flow/smooth-quality-001/shader_flow_full_sine.h"
#include "../../shader-textures/flow/fast-quality-001/shader_flow_quality.h"
#include "../../shader-textures/caustics/src/shader_textures.h"
#include "../../shader-textures/caustics/fast-quality-001/approx_candidates.h"
#include "../../shader-textures/optics/shader_textures.h"
#include "../../shader-textures/optics/smooth-quality-001/optics_quality.h"
#include "../src/scene_clock.h"

namespace {
constexpr int kWidth = 320;
constexpr int kTileRows = 16;
constexpr int kHalfRows = 8;
constexpr int kTilePixels = kWidth * kTileRows;

enum class Family : uint8_t { Geometric, Motion, Contrast, Flow, Caustics, Optics };
enum class Mode : uint8_t { Static, Augment, Cancel };
enum class Quality : uint8_t { Reference, Smooth, Fast };
struct Scene { Family family; uint8_t effect; };
const Scene kScenes[] = {
    {Family::Geometric, 0}, {Family::Geometric, 1},
    {Family::Geometric, 2}, {Family::Geometric, 3},
    {Family::Motion, 0}, {Family::Motion, 1},
    {Family::Motion, 2}, {Family::Motion, 3},
    {Family::Contrast, 0}, {Family::Contrast, 1},
    {Family::Contrast, 2}, {Family::Contrast, 3},
    {Family::Flow, 0}, {Family::Flow, 1},
    {Family::Caustics, 0}, {Family::Caustics, 1},
    {Family::Optics, 0}, {Family::Optics, 1},
};

void renderRows(const Scene& scene, uint16_t* dst, int y, int rows,
                uint8_t strength, uint8_t cancel, uint8_t hue, uint8_t speed,
                uint16_t phase, Mode mode, Quality quality) {
    if (scene.family == Family::Geometric) {
        illusion_geometry::Params params;
        params.strength = strength;
        params.phase = static_cast<uint8_t>(phase);
        params.motion = mode == Mode::Static ? illusion_geometry::Motion::Static :
            (mode == Mode::Augment ? illusion_geometry::Motion::Augment :
                                     illusion_geometry::Motion::Cancel);
        illusion_geometry::renderRows(
            static_cast<illusion_geometry::Effect>(scene.effect), dst, y, rows, params);
        return;
    }
    if (scene.family == Family::Contrast) {
        contrast_inversion::Controls controls = {
            strength,
            mode == Mode::Static ? contrast_inversion::MotionMode::Static :
                (mode == Mode::Augment ? contrast_inversion::MotionMode::Augment :
                                         contrast_inversion::MotionMode::Cancel),
            phase,
        };
        for (int row = 0; row < rows; ++row) {
            contrast_inversion::renderRow(
                static_cast<contrast_inversion::Effect>(scene.effect),
                controls, y + row, dst + row * kWidth);
        }
        return;
    }

    const uint8_t amount = mode == Mode::Cancel
        ? static_cast<uint8_t>((static_cast<uint16_t>(strength) *
                                (255U - cancel) + 127U) / 255U)
        : strength;
    const uint8_t effect_speed = mode == Mode::Static ? 0U : speed;
    const uint32_t effect_phase = mode == Mode::Static ? 0U : phase;
    if (scene.family == Family::Flow) {
        const cyd_shader_flow::Controls controls = {
            amount, static_cast<uint8_t>(hue >> 2), effect_speed};
        if (quality == Quality::Reference) {
            cyd_shader_flow::renderRect(
                static_cast<cyd_shader_flow::Effect>(scene.effect), controls,
                effect_phase, 0, y, kWidth, rows, dst);
        } else if (quality == Quality::Smooth) {
            cyd_shader_flow_full_sine::renderRect(
                static_cast<cyd_shader_flow_full_sine::Effect>(scene.effect),
                {amount, static_cast<uint8_t>(hue >> 2), effect_speed},
                effect_phase, 0, y, kWidth, rows, dst);
        } else {
            const cyd_shader_flow_quality::Effect fast_effect = scene.effect == 0
                ? cyd_shader_flow_quality::kSilkFast
                : cyd_shader_flow_quality::kBraidFast;
            cyd_shader_flow_quality::renderRect(
                fast_effect, {amount, static_cast<uint8_t>(hue >> 2), effect_speed},
                effect_phase, 0, y, kWidth, rows, dst);
        }
    } else if (scene.family == Family::Caustics) {
        const shader_caustics::Controls controls = {amount, effect_speed, hue, 0};
        if (quality == Quality::Fast) {
            shader_caustics_approx::renderRect(
                static_cast<shader_caustics::Effect>(scene.effect), controls,
                effect_phase, 0, y, kWidth, rows, dst);
        } else {
            shader_caustics::renderRect(
                static_cast<shader_caustics::Effect>(scene.effect), controls,
                effect_phase, 0, y, kWidth, rows, dst);
        }
    } else if (scene.family == Family::Optics) {
        const shader_textures::Controls controls = {amount, hue, effect_speed};
        const shader_textures::Effect optics_effect =
            static_cast<shader_textures::Effect>(scene.effect);
        if (quality == Quality::Reference) {
            shader_textures::renderRows(
                optics_effect, dst, y, rows, controls, effect_phase * 4U);
        } else if (quality == Quality::Fast && scene.effect == 1) {
            optics_thinfilm_turbulence_reuse::renderRows(
                optics_effect, dst, y, rows, controls, effect_phase * 4U);
        } else {
            optics_full_sine::renderRows(
                optics_effect, dst, y, rows, controls, effect_phase * 4U);
        }
    } else {
        cyd_motion::Controls controls = {strength, 0, speed};
        uint32_t motion_frame = phase;
        if (mode == Mode::Static) {
            controls.speed = 0;
            motion_frame = 0;
        } else if (mode == Mode::Cancel) {
            controls.cancel = cancel;
        }
        cyd_motion::renderRect(
            static_cast<cyd_motion::Effect>(scene.effect), controls, motion_frame,
            0, y, kWidth, rows, dst);
    }
}
}  // namespace

int main() {
    const struct { uint32_t elapsed_ms; uint16_t period; uint16_t expected; } phase_cases[] = {
        {0, 256, 0}, {31, 256, 0}, {32, 256, 1}, {125, 256, 4},
        {1000, 256, 32}, {7999, 256, 255}, {8000, 256, 0},
        {15999, 512, 511}, {16000, 512, 0}, {32000, 512, 0},
    };
    for (const auto& test : phase_cases) {
        if (cyd_illusion_clock::phaseAt(test.elapsed_ms, test.period) != test.expected) {
            std::fprintf(stderr, "FAIL phase elapsed=%lu period=%u expected=%u\n",
                         static_cast<unsigned long>(test.elapsed_ms), test.period,
                         test.expected);
            return 2;
        }
    }

    for (uint32_t t = 0; t < 8000; t += 16) {
        const uint16_t before = cyd_illusion_clock::phaseAt(t, 256);
        const uint16_t after = cyd_illusion_clock::phaseAt(t + 16, 256);
        if (static_cast<uint16_t>((after - before) & 255U) > 1U) {
            std::fprintf(stderr, "FAIL phase cadence at elapsed=%lu\n",
                         static_cast<unsigned long>(t));
            return 3;
        }
    }

    const uint8_t strengths[] = {64, 220};
    const uint8_t cancels[] = {64, 255};
    const uint8_t hues[] = {0, 48, 255};
    const uint8_t speeds[] = {0, 1, 4, 8};
    const uint16_t phases[] = {0, 64, 255, 511};
    const int first_rows[] = {0, 112, 224};
    const Mode modes[] = {Mode::Static, Mode::Augment, Mode::Cancel};
    const Quality qualities[] = {Quality::Reference, Quality::Smooth, Quality::Fast};
    size_t cases = 0;
    for (const Scene& scene : kScenes) {
        const bool shader_scene = scene.family == Family::Flow ||
                                  scene.family == Family::Caustics ||
                                  scene.family == Family::Optics;
        for (uint8_t strength : strengths) for (uint8_t cancel : cancels)
        for (uint8_t hue : hues) for (uint8_t speed : speeds)
        for (uint16_t phase : phases) for (int y : first_rows)
        for (Mode mode : modes) for (Quality quality : qualities) {
            if (!shader_scene && quality != Quality::Reference) continue;
            std::array<uint16_t, kTilePixels> full{};
            std::array<uint16_t, kTilePixels> split{};
            renderRows(scene, full.data(), y, kTileRows,
                       strength, cancel, hue, speed, phase, mode, quality);
            renderRows(scene, split.data(), y, kHalfRows,
                       strength, cancel, hue, speed, phase, mode, quality);
            renderRows(scene, split.data() + kWidth * kHalfRows,
                       y + kHalfRows, kHalfRows,
                       strength, cancel, hue, speed, phase, mode, quality);
            if (full != split) {
                std::fprintf(stderr,
                    "FAIL scene=%u family=%u phase=%u speed=%u hue=%u y=%d mode=%u\n",
                    static_cast<unsigned>(&scene - kScenes),
                    static_cast<unsigned>(scene.family), phase, speed, hue, y,
                    static_cast<unsigned>(mode));
                return 1;
            }
            ++cases;
        }
    }
    std::printf("PASS,scene_count=%u,split_cases=%lu,rows=%d+%d,phases=4,modes=3,quality_modes=3_shader_scenes\n",
        static_cast<unsigned>(sizeof(kScenes) / sizeof(kScenes[0])),
        static_cast<unsigned long>(cases), kHalfRows, kHalfRows);
    return 0;
}
