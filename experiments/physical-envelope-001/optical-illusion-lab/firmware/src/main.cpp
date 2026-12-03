#include <Arduino.h>
#include <esp_chip_info.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <lgfx/v1/panel/Panel_ILI9341.hpp>
#include <lgfx/v1/platforms/esp32/Bus_SPI.hpp>
#include <LovyanGFX.hpp>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <strings.h>

#include "scene_clock.h"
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

namespace {
constexpr int kWidth = 320;
constexpr int kHeight = 240;
constexpr int kRows = 16;
constexpr size_t kTilePixels = static_cast<size_t>(kWidth) * kRows;
constexpr size_t kTileBytes = kTilePixels * sizeof(uint16_t);
constexpr uint32_t kWriteHz = 40000000;
constexpr uint32_t kReadHz = 4000000;
constexpr size_t kBenchMax = 120;

class CydDisplay final : public lgfx::LGFX_Device {
    lgfx::Bus_SPI bus_;
    lgfx::Panel_ILI9341_2 panel_;
public:
    CydDisplay() {
        auto bus = bus_.config();
        bus.spi_host = SPI2_HOST;
        bus.freq_write = kWriteHz;
        bus.freq_read = kReadHz;
        bus.spi_3wire = false;
        bus.pin_sclk = 14;
        bus.pin_mosi = 13;
        bus.pin_miso = 12;
        bus.pin_dc = 2;
        bus_.config(bus);
        panel_.setBus(&bus_);

        auto panel = panel_.config();
        panel.pin_cs = 15;
        panel.pin_rst = -1;
        panel.invert = true;
        panel.bus_shared = false;
        panel_.config(panel);
        setPanel(&panel_);
    }
};

enum class Family : uint8_t {
    Geometric, Motion, Contrast, ShaderFlow, ShaderCaustics, ShaderOptics
};
enum class Mode : uint8_t { Static, Augment, Cancel };
enum class Quality : uint8_t { Reference, Smooth, Fast };

struct Scene {
    Family family;
    uint8_t local_id;
    const char *name;
};

const Scene kScenes[] = {
    {Family::Geometric, 0, "cafe_wall"},
    {Family::Geometric, 1, "zollner"},
    {Family::Geometric, 2, "poggendorff"},
    {Family::Geometric, 3, "moire_bitplanes"},
    {Family::Motion, 0, "luminance_drift"},
    {Family::Motion, 1, "radial_sequence"},
    {Family::Motion, 2, "counterphase_moire"},
    {Family::Motion, 3, "cafe_wall_shear"},
    {Family::Contrast, 0, "invert_mix"},
    {Family::Contrast, 1, "scintillating_grid"},
    {Family::Contrast, 2, "simultaneous_contrast"},
    {Family::Contrast, 3, "cornsweet_edge"},
    {Family::ShaderFlow, 0, "silk_flow"},
    {Family::ShaderFlow, 1, "braided_currents"},
    {Family::ShaderCaustics, 0, "pool_caustics"},
    {Family::ShaderCaustics, 1, "turbulent_marble"},
    {Family::ShaderOptics, 0, "liquid_crystal"},
    {Family::ShaderOptics, 1, "thin_film_moire"},
};
constexpr uint8_t kSceneCount = sizeof(kScenes) / sizeof(kScenes[0]);

CydDisplay lcd;
uint16_t *g_tiles[2] = {nullptr, nullptr};
char g_command[96];
size_t g_command_len = 0;
uint8_t g_scene_id = 0;
uint8_t g_strength = 220;
uint8_t g_hue = 0;
bool g_strength_override = false;
uint8_t g_cancel = 255;
uint8_t g_speed = 1;
uint16_t g_phase = 0;
Mode g_mode = Mode::Augment;
Quality g_quality = Quality::Smooth;
bool g_auto = true;
TaskHandle_t g_render_worker = nullptr;
TaskHandle_t g_render_main = nullptr;
bool g_dual_core_enabled = false;
uint32_t g_cycle_started_ms = 0;
uint32_t g_next_scene_ms = 0;
uint32_t g_frame = 0;
uint32_t g_last_frame_us = 0;
uint32_t g_last_kernel_us = 0;
uint32_t g_last_dma_wait_us = 0;
uint32_t g_bench_frame_us[kBenchMax];
uint32_t g_bench_kernel_us[kBenchMax];
uint8_t *g_radial_phase_map = nullptr;
bool g_radial_table_enabled = false;
size_t g_bench_requested = 0;
size_t g_bench_completed = 0;
uint32_t g_bench_tick = 0;

struct RenderJob {
    const Scene *scene;
    int y;
    int rows;
    uint16_t *destination;
    uint16_t phase;
};
RenderJob g_render_job = {};

static const char *modeName(Mode mode) {
    switch (mode) {
        case Mode::Static: return "static";
        case Mode::Augment: return "augment";
        case Mode::Cancel: return "cancel";
    }
    return "unknown";
}

static bool parseMode(const char *value, Mode *out) {
    if (!value || !out) return false;
    if (!strcasecmp(value, "static")) *out = Mode::Static;
    else if (!strcasecmp(value, "augment")) *out = Mode::Augment;
    else if (!strcasecmp(value, "cancel")) *out = Mode::Cancel;
    else return false;
    return true;
}

static const char *qualityName(Quality quality) {
    switch (quality) {
        case Quality::Reference: return "reference";
        case Quality::Smooth: return "smooth";
        case Quality::Fast: return "fast";
    }
    return "unknown";
}

static bool parseQuality(const char *value, Quality *out) {
    if (!value || !out) return false;
    if (!strcasecmp(value, "reference")) *out = Quality::Reference;
    else if (!strcasecmp(value, "smooth")) *out = Quality::Smooth;
    else if (!strcasecmp(value, "fast")) *out = Quality::Fast;
    else return false;
    return true;
}

static bool allocateTiles() {
    for (int i = 0; i < 2; ++i) {
        g_tiles[i] = static_cast<uint16_t *>(heap_caps_malloc(
            kTileBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT));
        if (!g_tiles[i]) {
            for (int j = 0; j < i; ++j) heap_caps_free(g_tiles[j]);
            g_tiles[0] = g_tiles[1] = nullptr;
            return false;
        }
    }
    return true;
}

static void printIdentity() {
    esp_chip_info_t chip;
    esp_chip_info(&chip);
    Serial.printf("IDENTITY,model=ESP32,revision=%u,cores=%u,cpu_mhz=%u,flash_bytes=%u,flash_hz=%u,display=ILI9341,rotation=5,write_hz=%u,read_hz=%u,profile=optical-illusion,audio=0,network=0,scaled=0,overlay=0\n",
        static_cast<unsigned>(chip.revision), static_cast<unsigned>(chip.cores),
        static_cast<unsigned>(ESP.getCpuFreqMHz()),
        static_cast<unsigned>(ESP.getFlashChipSize()),
        static_cast<unsigned>(ESP.getFlashChipSpeed()), kWriteHz, kReadHz);
#ifdef ILLUSION_SOURCE_DIGEST
    Serial.printf("PROVENANCE,source_digest=%s,build=%s %s\n",
        ILLUSION_SOURCE_DIGEST, __DATE__, __TIME__);
#endif
}

static uint32_t phasePeriod(const Scene &scene) {
    return scene.family == Family::Contrast ? 512U : 256U;
}

static uint32_t sceneDurationMs(uint8_t id) {
    return kScenes[id].family == Family::Contrast ? 16000U : 8000U;
}

static uint16_t currentPhase(uint32_t now_ms) {
    if (!g_auto) return g_phase;
    return cyd_illusion_clock::phaseAt(
        now_ms - g_cycle_started_ms, phasePeriod(kScenes[g_scene_id]));
}

static void selectScene(uint8_t id, bool automatic) {
    if (id >= kSceneCount) return;
    g_scene_id = id;
    const uint32_t now = millis();
    g_cycle_started_ms = now;
    g_phase = 0;
    if (automatic) {
        g_next_scene_ms = now + sceneDurationMs(id);
        Serial.printf("SCENE,id=%u,name=%s\n", id, kScenes[id].name);
    }
}

static void updateAutoScene(uint32_t now_ms) {
    if (!g_auto || static_cast<int32_t>(now_ms - g_next_scene_ms) < 0) return;
    const uint8_t next = static_cast<uint8_t>((g_scene_id + 1U) % kSceneCount);
    selectScene(next, true);
}

static void renderKernelRows(const Scene &scene, int y, int rows, uint16_t *dst,
                             uint16_t phase) {
    if (scene.family == Family::Geometric) {
        illusion_geometry::Params params;
        params.strength = g_strength;
        params.phase = static_cast<uint8_t>(phase);
        params.motion = g_mode == Mode::Static ? illusion_geometry::Motion::Static :
            (g_mode == Mode::Augment ? illusion_geometry::Motion::Augment :
                                       illusion_geometry::Motion::Cancel);
        illusion_geometry::renderRows(
            static_cast<illusion_geometry::Effect>(scene.local_id), dst, y, rows, params);
        return;
    }

    if (scene.family == Family::Contrast) {
        const uint8_t strength = (scene.local_id == 0 && !g_strength_override)
            ? 255U : g_strength;
        contrast_inversion::Controls controls = {
            strength,
            g_mode == Mode::Static ? contrast_inversion::MotionMode::Static :
            (g_mode == Mode::Augment ? contrast_inversion::MotionMode::Augment :
                                       contrast_inversion::MotionMode::Cancel),
            phase,
        };
        for (int row = 0; row < rows; ++row) {
            contrast_inversion::renderRow(
                static_cast<contrast_inversion::Effect>(scene.local_id),
                controls, y + row, dst + row * kWidth);
        }
        return;
    }

    if (scene.family == Family::ShaderFlow ||
        scene.family == Family::ShaderCaustics ||
        scene.family == Family::ShaderOptics) {
        const uint8_t effect_strength = g_mode == Mode::Cancel
            ? static_cast<uint8_t>((static_cast<uint16_t>(g_strength) *
                                    (255U - g_cancel) + 127U) / 255U)
            : g_strength;
        const uint8_t effect_speed = g_mode == Mode::Static ? 0U : g_speed;
        const uint32_t effect_phase = g_mode == Mode::Static ? 0U : phase;
        if (scene.family == Family::ShaderFlow) {
            const cyd_shader_flow::Controls shader_controls = {
                effect_strength, static_cast<uint8_t>(g_hue >> 2), effect_speed};
            if (g_quality == Quality::Reference) {
                cyd_shader_flow::renderRect(
                    static_cast<cyd_shader_flow::Effect>(scene.local_id), shader_controls,
                    effect_phase, 0, y, kWidth, rows, dst);
            } else if (g_quality == Quality::Smooth) {
                cyd_shader_flow_full_sine::renderRect(
                    static_cast<cyd_shader_flow_full_sine::Effect>(scene.local_id),
                    {effect_strength, static_cast<uint8_t>(g_hue >> 2), effect_speed},
                    effect_phase, 0, y, kWidth, rows, dst);
            } else {
                const cyd_shader_flow_quality::Effect fast_effect = scene.local_id == 0
                    ? cyd_shader_flow_quality::kSilkFast
                    : cyd_shader_flow_quality::kBraidFast;
                cyd_shader_flow_quality::renderRect(
                    fast_effect,
                    {effect_strength, static_cast<uint8_t>(g_hue >> 2), effect_speed},
                    effect_phase, 0, y, kWidth, rows, dst);
            }
        } else if (scene.family == Family::ShaderCaustics) {
            const shader_caustics::Controls shader_controls = {
                effect_strength, effect_speed, g_hue, 0};
            if (g_quality == Quality::Fast) {
                shader_caustics_approx::renderRect(
                    static_cast<shader_caustics::Effect>(scene.local_id), shader_controls,
                    effect_phase, 0, y, kWidth, rows, dst);
            } else {
                shader_caustics::renderRect(
                    static_cast<shader_caustics::Effect>(scene.local_id), shader_controls,
                    effect_phase, 0, y, kWidth, rows, dst);
            }
        } else {
            const shader_textures::Controls shader_controls = {
                effect_strength, g_hue, effect_speed};
            // This pack's public kernel divides its frame×speed product by 4;
            // scale the shared phase clock so one firmware phase unit means
            // the same animation step in all three shader packs.
            const shader_textures::Effect optics_effect =
                static_cast<shader_textures::Effect>(scene.local_id);
            if (g_quality == Quality::Reference) {
                shader_textures::renderRows(
                    optics_effect, dst, y, rows, shader_controls, effect_phase * 4U);
            } else if (g_quality == Quality::Fast && scene.local_id == 1) {
                optics_thinfilm_turbulence_reuse::renderRows(
                    optics_effect, dst, y, rows, shader_controls, effect_phase * 4U);
            } else {
                optics_full_sine::renderRows(
                    optics_effect, dst, y, rows, shader_controls, effect_phase * 4U);
            }
        }
        return;
    }

    cyd_motion::Controls controls = {g_strength, 0, g_speed};
    // Motion effects derive their entire animation state from `frame`. Use
    // the externally controllable phase instead of the render counter so
    // SET,PHASE can select/freeze a repeatable image and BENCH measures fixed
    // controls. During the automatic tour, currentPhase() advances at the
    // selected scene's documented phase cadence.
    uint32_t motion_frame = phase;
    if (g_mode == Mode::Static) {
        controls.speed = 0;
        motion_frame = 0;
    } else if (g_mode == Mode::Cancel) {
        controls.cancel = g_cancel;
    }
    if (scene.local_id == cyd_motion::kRadialSequence && g_radial_table_enabled &&
        g_radial_phase_map) {
        cyd_motion::renderRadialMapRect(
            controls, motion_frame, 0, y, kWidth, rows,
            g_radial_phase_map, dst);
    } else {
        cyd_motion::renderRect(
            static_cast<cyd_motion::Effect>(scene.local_id), controls, motion_frame,
            0, y, kWidth, rows, dst);
    }
}

static void renderWorker(void *argument) {
    (void)argument;
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        const RenderJob job = g_render_job;
        renderKernelRows(*job.scene, job.y, job.rows, job.destination, job.phase);
        xTaskNotifyGive(g_render_main);
    }
}

static void swapTileBytes(uint16_t *tile) {
    for (size_t i = 0; i < kTilePixels; ++i) {
        const uint16_t value = tile[i];
        tile[i] = static_cast<uint16_t>((value >> 8) | (value << 8));
    }
}

static void renderFrame() {
    const Scene &scene = kScenes[g_scene_id];
    const uint32_t now_ms = millis();
    const uint16_t phase = currentPhase(now_ms);
    if (!g_auto) g_phase = phase;
    uint32_t kernel_us = 0;
    uint32_t dma_wait_us = 0;
    const int64_t frame_start = esp_timer_get_time();
    lcd.startWrite();
    bool pending = false;
    for (int y = 0; y < kHeight; y += kRows) {
        const uint8_t index = static_cast<uint8_t>((y / kRows) & 1);
        const int64_t kernel_start = esp_timer_get_time();
        if (g_dual_core_enabled && g_render_worker) {
            constexpr int kHalfRows = kRows / 2;
            g_render_job = {&scene, y + kHalfRows, kHalfRows,
                            g_tiles[index] + kWidth * kHalfRows, phase};
            xTaskNotifyGive(g_render_worker);
            renderKernelRows(scene, y, kHalfRows, g_tiles[index], phase);
            ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        } else {
            renderKernelRows(scene, y, kRows, g_tiles[index], phase);
        }
        kernel_us += static_cast<uint32_t>(esp_timer_get_time() - kernel_start);

        // The active DMA transfer owns the other tile. Convert this newly
        // rendered tile while that transfer is still in flight.
        swapTileBytes(g_tiles[index]);

        if (pending) {
            const int64_t wait_start = esp_timer_get_time();
            lcd.waitDMA();
            dma_wait_us += static_cast<uint32_t>(esp_timer_get_time() - wait_start);
        }
        lcd.pushImageDMA(0, y, kWidth, kRows,
            reinterpret_cast<const lgfx::swap565_t *>(g_tiles[index]));
        pending = true;
    }
    if (pending) {
        const int64_t wait_start = esp_timer_get_time();
        lcd.waitDMA();
        dma_wait_us += static_cast<uint32_t>(esp_timer_get_time() - wait_start);
    }
    lcd.endWrite();

    g_last_frame_us = static_cast<uint32_t>(esp_timer_get_time() - frame_start);
    g_last_kernel_us = kernel_us;
    g_last_dma_wait_us = dma_wait_us;
    ++g_frame;

    if (g_bench_requested && g_bench_completed < g_bench_requested) {
        g_bench_frame_us[g_bench_completed] = g_last_frame_us;
        g_bench_kernel_us[g_bench_completed] = g_last_kernel_us;
        ++g_bench_completed;
        if (g_bench_completed == g_bench_requested) g_bench_tick = millis();
    }
}

static uint32_t percentile(const uint32_t *values, size_t count, uint8_t pct) {
    uint32_t sorted[kBenchMax];
    for (size_t i = 0; i < count; ++i) sorted[i] = values[i];
    std::sort(sorted, sorted + count);
    const size_t index = (count * pct + 99U) / 100U - 1U;
    return sorted[index];
}

static void finishBenchIfReady() {
    if (!g_bench_requested || g_bench_completed != g_bench_requested) return;
    const size_t n = g_bench_requested;
    const uint32_t frame_p95 = percentile(g_bench_frame_us, n, 95);
    const uint32_t kernel_p95 = percentile(g_bench_kernel_us, n, 95);
    const uint32_t fps_x100 = frame_p95 ? static_cast<uint32_t>(100000000ULL / frame_p95) : 0;
    const bool heap_ok = heap_caps_check_integrity_all(false);
    Serial.printf("BENCH,scene=%u,name=%s,samples=%u,kernel_p50_us=%lu,kernel_p95_us=%lu,frame_p50_us=%lu,frame_p95_us=%lu,fps_at_frame_p95_x100=%lu,heap_free=%lu,heap_largest=%lu,heap_largest_dma=%lu,mode=%s,quality=%s,strength=%u,cancel=%u,hue=%u,speed=%u,phase=%u,render_cores=%u,radial_mode=%s,radial_map_bytes=%lu,heap_integrity=%u\n",
        g_scene_id, kScenes[g_scene_id].name, static_cast<unsigned>(n),
        static_cast<unsigned long>(percentile(g_bench_kernel_us, n, 50)),
        static_cast<unsigned long>(kernel_p95),
        static_cast<unsigned long>(percentile(g_bench_frame_us, n, 50)),
        static_cast<unsigned long>(frame_p95), static_cast<unsigned long>(fps_x100),
        static_cast<unsigned long>(ESP.getFreeHeap()),
        static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
        static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT)),
        modeName(g_mode), qualityName(g_quality), g_strength, g_cancel, g_hue, g_speed, g_phase,
        g_dual_core_enabled ? 2U : 1U,
        g_radial_table_enabled ? "table" : "reference",
        static_cast<unsigned long>(g_radial_phase_map ? cyd_motion::kRadialPhaseMapBytes : 0),
        heap_ok ? 1U : 0U);
    Serial.printf("BENCH_DONE,tick=%lu,source_digest=%s\n",
        static_cast<unsigned long>(g_bench_tick), ILLUSION_SOURCE_DIGEST);
    g_bench_requested = g_bench_completed = 0;
}

static void printStatus() {
    Serial.printf("STATUS,scene=%u,name=%s,mode=%s,quality=%s,auto=%u,strength=%u,cancel=%u,hue=%u,speed=%u,phase=%u,render_cores=%u,frame=%lu,frame_us=%lu,kernel_us=%lu,dma_wait_us=%lu,free_heap=%lu,largest_block=%lu,largest_dma_block=%lu,radial_mode=%s,radial_map_bytes=%lu,source_digest=%s\n",
        g_scene_id, kScenes[g_scene_id].name, modeName(g_mode), qualityName(g_quality),
        g_auto ? 1U : 0U,
        g_strength, g_cancel, g_hue, g_speed, g_phase,
        g_dual_core_enabled ? 2U : 1U, static_cast<unsigned long>(g_frame),
        static_cast<unsigned long>(g_last_frame_us), static_cast<unsigned long>(g_last_kernel_us),
        static_cast<unsigned long>(g_last_dma_wait_us), static_cast<unsigned long>(ESP.getFreeHeap()),
        static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
        static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT)),
        g_radial_table_enabled ? "table" : "reference",
        static_cast<unsigned long>(g_radial_phase_map ? cyd_motion::kRadialPhaseMapBytes : 0),
        ILLUSION_SOURCE_DIGEST);
}

static int parseInt(const char *value, int min_value, int max_value, int *out) {
    if (!value || !out || !*value) return 0;
    char *end = nullptr;
    const long number = strtol(value, &end, 10);
    if (!end || *end || number < min_value || number > max_value) return 0;
    *out = static_cast<int>(number);
    return 1;
}

static void printHelp() {
    Serial.println("COMMANDS,STATUS|SELECT,id(0..17)|PLAY,ON/OFF|SET,STRENGTH,n|SET,MODE,static/augment/cancel|SET,QUALITY,reference/smooth/fast|SET,PHASE,n|SET,SPEED,0..8|SET,HUE,0..255|SET,CORES,1/2|SET,CANCEL,0..255|SET,RADIAL,reference/table|BENCH,3..120");
}

static void handleCommand(char *line) {
    char *command = strtok(line, ",");
    if (!command) return;
    if (!strcasecmp(command, "STATUS")) { printStatus(); return; }
    if (!strcasecmp(command, "HELP")) { printHelp(); return; }

    char *arg1 = strtok(nullptr, ",");
    char *arg2 = strtok(nullptr, ",");
    if (!strcasecmp(command, "SELECT") || !strcasecmp(command, "SCENE")) {
        int id = 0;
        if (!parseInt(arg1, 0, kSceneCount - 1, &id)) {
            Serial.println("ERROR,SELECT,id_range_0_17"); return;
        }
        g_auto = false;
        selectScene(static_cast<uint8_t>(id), false);
        Serial.printf("OK,SCENE,id=%d,name=%s\n", id, kScenes[id].name);
        return;
    }
    if (!strcasecmp(command, "PLAY")) {
        if (!arg1) { Serial.println("ERROR,PLAY,missing_state"); return; }
        if (!strcasecmp(arg1, "ON")) {
            g_auto = true;
            g_cycle_started_ms = millis();
            g_next_scene_ms = g_cycle_started_ms + sceneDurationMs(g_scene_id);
            Serial.println("OK,PLAY,auto=1");
        } else if (!strcasecmp(arg1, "OFF")) {
            g_phase = currentPhase(millis());
            g_auto = false;
            Serial.println("OK,PLAY,auto=0");
        } else Serial.println("ERROR,PLAY,use_ON_or_OFF");
        return;
    }
    if (!strcasecmp(command, "SET")) {
        if (!arg1 || !arg2) { Serial.println("ERROR,SET,expected_key_value"); return; }
        if (!strcasecmp(arg1, "RADIAL")) {
            if (!strcasecmp(arg2, "REFERENCE")) {
                g_radial_table_enabled = false;
                if (g_radial_phase_map) {
                    heap_caps_free(g_radial_phase_map);
                    g_radial_phase_map = nullptr;
                }
            } else if (!strcasecmp(arg2, "TABLE")) {
                if (!g_radial_phase_map) {
                    g_radial_phase_map = static_cast<uint8_t *>(heap_caps_malloc(
                        cyd_motion::kRadialPhaseMapBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
                    if (!g_radial_phase_map || !cyd_motion::buildRadialPhaseMap(
                            g_radial_phase_map, cyd_motion::kRadialPhaseMapBytes)) {
                        if (g_radial_phase_map) heap_caps_free(g_radial_phase_map);
                        g_radial_phase_map = nullptr;
                        Serial.println("ERROR,SET,radial_map_allocation_or_build"); return;
                    }
                }
                g_radial_table_enabled = true;
            } else {
                Serial.println("ERROR,SET,radial_reference_or_table"); return;
            }
            Serial.printf("OK,SET,key=RADIAL,value=%s,map_bytes=%lu\n", arg2,
                static_cast<unsigned long>(g_radial_phase_map ? cyd_motion::kRadialPhaseMapBytes : 0));
            return;
        }
        if (!strcasecmp(arg1, "QUALITY")) {
            if (!parseQuality(arg2, &g_quality)) {
                Serial.println("ERROR,SET,quality_reference_smooth_fast"); return;
            }
            Serial.printf("OK,SET,key=QUALITY,value=%s\n", qualityName(g_quality));
            return;
        }
        int value = 0;
        if (!strcasecmp(arg1, "STRENGTH")) {
            if (!parseInt(arg2, 0, 255, &value)) { Serial.println("ERROR,SET,strength_range_0_255"); return; }
            g_strength = static_cast<uint8_t>(value);
            g_strength_override = true;
        } else if (!strcasecmp(arg1, "CANCEL")) {
            if (!parseInt(arg2, 0, 255, &value)) { Serial.println("ERROR,SET,cancel_range_0_255"); return; }
            g_cancel = static_cast<uint8_t>(value);
        } else if (!strcasecmp(arg1, "SPEED")) {
            if (!parseInt(arg2, 0, 8, &value)) { Serial.println("ERROR,SET,speed_range_0_8"); return; }
            g_speed = static_cast<uint8_t>(value);
        } else if (!strcasecmp(arg1, "HUE")) {
            if (!parseInt(arg2, 0, 255, &value)) { Serial.println("ERROR,SET,hue_range_0_255"); return; }
            g_hue = static_cast<uint8_t>(value);
        } else if (!strcasecmp(arg1, "CORES")) {
            if (!parseInt(arg2, 1, 2, &value)) { Serial.println("ERROR,SET,cores_range_1_2"); return; }
            if (value == 2 && !g_render_worker) { Serial.println("ERROR,SET,dual_core_worker_unavailable"); return; }
            g_dual_core_enabled = value == 2;
        } else if (!strcasecmp(arg1, "PHASE")) {
            if (!parseInt(arg2, 0, 511, &value)) { Serial.println("ERROR,SET,phase_range_0_511"); return; }
            g_auto = false;
            g_phase = static_cast<uint16_t>(value);
        } else if (!strcasecmp(arg1, "MODE")) {
            if (!parseMode(arg2, &g_mode)) { Serial.println("ERROR,SET,mode_static_augment_cancel"); return; }
        } else {
            Serial.println("ERROR,SET,unknown_key"); return;
        }
        Serial.printf("OK,SET,key=%s,value=%s\n", arg1, arg2);
        return;
    }
    if (!strcasecmp(command, "BENCH")) {
        int count = 0;
        if (!parseInt(arg1, 3, static_cast<int>(kBenchMax), &count)) {
            Serial.println("ERROR,BENCH,samples_range_3_120"); return;
        }
        if (g_auto) g_phase = currentPhase(millis());
        g_auto = false;
        g_bench_requested = static_cast<size_t>(count);
        g_bench_completed = 0;
        g_bench_tick = 0;
        Serial.printf("OK,BENCH,scene=%u,samples=%d,controls_fixed=1\n", g_scene_id, count);
        return;
    }
    Serial.println("ERROR,COMMAND,unknown");
}

static void readCommands() {
    while (Serial.available()) {
        const char c = static_cast<char>(Serial.read());
        if (c == '\r') continue;
        if (c == '\n') {
            g_command[g_command_len] = '\0';
            handleCommand(g_command);
            g_command_len = 0;
        } else if (g_command_len + 1U < sizeof(g_command)) {
            g_command[g_command_len++] = c;
        }
    }
}
}  // namespace

void setup() {
    pinMode(21, OUTPUT);
    digitalWrite(21, HIGH);
    Serial.begin(115200);
    delay(100);
    lcd.init();
    lcd.initDMA();
    lcd.setColorDepth(16);
    lcd.setRotation(5);
    lcd.setBrightness(255);
    lcd.fillScreen(0x0000);
    const bool buffers_ok = allocateTiles();
    if (buffers_ok) {
        g_render_main = xTaskGetCurrentTaskHandle();
        g_dual_core_enabled = xTaskCreatePinnedToCore(
            renderWorker, "cyd-render-core0", 4096, nullptr, 2,
            &g_render_worker, 0) == pdPASS;
        if (!g_dual_core_enabled) g_render_worker = nullptr;
    }
    Serial.println("OPTICAL_ILLUSION_LAB,version=2,scenes=18,profile=graphics-only,audio=0,network=0,overlay=0,scaled=0");
    printIdentity();
    Serial.printf("DISPLAY_READY,width=%d,height=%d,rows=%d,buffers=%u,tile_bytes=%lu,render_cores=%u,quality=%s,transfer=DMA40MHz\n",
        lcd.width(), lcd.height(), kRows, buffers_ok ? 2U : 0U,
        static_cast<unsigned long>(kTileBytes), g_dual_core_enabled ? 2U : 1U,
        qualityName(g_quality));
    if (!buffers_ok) {
        Serial.println("ERROR,DISPLAY,dma_tile_allocation");
        while (true) delay(1000);
    }
    const uint32_t now = millis();
    g_cycle_started_ms = now;
    g_next_scene_ms = now + sceneDurationMs(g_scene_id);
    Serial.printf("SCENE,id=%u,name=%s\n", g_scene_id, kScenes[g_scene_id].name);
    Serial.println("READY");
}

void loop() {
    readCommands();
    updateAutoScene(millis());
    renderFrame();
    finishBenchIfReady();
    yield();
}

