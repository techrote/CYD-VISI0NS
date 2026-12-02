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
#include <atomic>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lab_kernels.h"
#include "life_bits.h"
#include "composite_kernels.h"
#include "mask_kernels.h"
#include "oil_kernels.h"
#ifdef VLAB_OILSLICK
#include "oil_flow.h"
#endif
#ifdef VLAB_MATERIALS
#include "material_dispatch.h"
#include "material_trench.h"
#include "material_cockpit.h"
#include "material_vapour.h"
#endif

namespace {
constexpr int kWidth = 320;
constexpr int kHeight = 240;
constexpr int kTileRows = 16;
constexpr int kKernelSamples = 256;
constexpr int kKernelReps = 3;
constexpr int kFrameSamples = 40;
constexpr int kCompositeSceneCount = vl::kCompositeSceneCount;
constexpr uint32_t kWriteHz = 40000000;
constexpr uint32_t kReadHz = 4000000; // Conservative readback; writes stay at 40 MHz.
constexpr uint32_t kKernelSeed = 0x56495331U;
constexpr size_t kTilePixels = static_cast<size_t>(kWidth) * kTileRows;

class CydDisplay final : public lgfx::LGFX_Device {
    lgfx::Bus_SPI bus_;
    lgfx::Panel_ILI9341_2 panel_;
    lgfx::Touch_XPT2046 touch_;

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

        // The CYD's XPT2046 is on the independent VSPI touch header. Keep the
        // 40 MHz LCD path on SPI2 and poll touch on its own 1 MHz bus.
        auto touch = touch_.config();
        touch.x_min = 200;
        touch.x_max = 3700;
        touch.y_min = 240;
        touch.y_max = 3800;
        touch.bus_shared = false;
        touch.pin_int = -1;
        touch.offset_rotation = 0;
        touch.spi_host = VSPI_HOST;
        touch.freq = 1000000;
        touch.pin_sclk = 25;
        touch.pin_mosi = 32;
        touch.pin_miso = 39;
        touch.pin_cs = 33;
        touch_.config(touch);
        panel_.setTouch(&touch_);
        setPanel(&panel_);
    }
};

CydDisplay lcd;
int g_lcd_rotation = -1;
uint16_t *g_tiles[2] = {nullptr, nullptr};
uint8_t g_tile_count = 0;
vl::Scene g_live_scene = vl::Scene::Plasma;
vl::DemoState g_live_state;
bool g_live_state_ready = false;
uint32_t g_live_frame = 0;
char g_command[96];
size_t g_command_len = 0;
bool g_live_enabled = false;
int g_mode = 0;
int g_rows = 16;
TaskHandle_t g_render_worker = nullptr, g_render_main = nullptr;
constexpr int kMaskLayerCounts[] = {1, 2, 4, 8};
uint8_t *g_mask_planes[vl::kMaskMaxLayers] = {};
const uint8_t *g_mask_read[vl::kMaskMaxLayers] = {};
int g_mask_layers = 0;
bool g_live_oil = false;
int g_live_oil_layers = 4;
uint32_t g_oil_mask_frame = UINT32_MAX;
bool g_live_flow = false;
unsigned g_flow_preset = 0;
int64_t g_flow_start = 0;
enum class MaterialOrientation { Landscape, Portrait, PortraitFlipped, Gallery };
#ifdef VLAB_MATERIALS
bool g_live_material = false;
bool g_material_gallery = false;
bool g_material_single_steam = false;
bool g_material_fullscreen_vapour = false;
bool g_material_vapour_no_pan = false;
unsigned g_material_effect = vl::kMaterialFire;
int64_t g_material_start = 0;
constexpr uint32_t kMaterialGalleryTicks = 150; // 5 seconds at 30 nominal ticks/s.
MaterialOrientation g_material_orientation = MaterialOrientation::Landscape;
enum class StandaloneVisualScene : uint8_t { None, DeltaVWorld, Cockpit };
StandaloneVisualScene g_live_standalone_scene = StandaloneVisualScene::None;
int64_t g_standalone_scene_start = 0;
struct DeltaVPlayState {
    uint32_t tick = 0;
    uint32_t progressQ8 = 0;
    int16_t steeringQ8 = 0;
    int64_t lastFrameUs = 0;
    int64_t lastCollisionUs = 0;
    int64_t shotStartedUs = 0;
    int64_t targetDisabledUntilUs = 0;
    int16_t touchPressX = 0;
    int16_t touchPressY = 0;
    bool touchWasDown = false;
    bool touchMoved = false;
    uint32_t collisions = 0;
    uint32_t targetsHit = 0;
} g_deltav_play;
bool g_live_deltav_play = false;
bool g_live_touch_check = false;
void beginDeltaVPlay();
#endif
void setDisplayRotation(int rotation) {
    if (g_lcd_rotation == rotation) return;
    lcd.waitDMA();
    lcd.setRotation(rotation);
    g_lcd_rotation = rotation;
}
void renderMaskTileDirect(uint16_t *dst, int y, int rows, uint32_t frame, int layers, bool fast, bool wire) {
    vl::renderFast(dst,0,y,kWidth,rows,vl::Scene::Plasma,nullptr,frame,false);
    const size_t pixels=static_cast<size_t>(kWidth)*rows;
    if(fast) vl::applyMaskPlanesFast(dst,dst,g_mask_read,static_cast<size_t>(y)*kWidth,pixels,layers);
    else vl::applyMaskPlanesReference(dst,dst,g_mask_read,static_cast<size_t>(y)*kWidth,pixels,layers);
    if(wire) for(size_t i=0;i<pixels;++i) dst[i]=static_cast<uint16_t>((dst[i]>>8)|(dst[i]<<8));
}
struct RenderJob {
    uint16_t *dst;
    int y, rows;
    vl::Scene scene;
    const vl::DemoState *state;
    uint32_t frame;
    bool wire;
    bool composite = false;
    vl::CompositeScene composite_scene = vl::CompositeScene::DualField;
    bool mask = false;
    int mask_layers = 0;
} g_render_job;
struct SimulationJob {
    const uint8_t *src;
    uint8_t *dst;
    vl::Scene scene;
    uint32_t phase;
} g_simulation_job;
uint32_t g_background_us = 0;
void renderWorker(void *) {
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        if(g_mode==5) {
            const int64_t begin=esp_timer_get_time();
            if(g_simulation_job.scene==vl::Scene::Cellular)
                vl::lifeBitsStep(g_simulation_job.src,g_simulation_job.dst,160,120);
            else vl::feedbackFastStep(g_simulation_job.src,g_simulation_job.dst,160,120,g_simulation_job.phase);
            g_background_us=static_cast<uint32_t>(esp_timer_get_time()-begin);
        } else if(g_render_job.mask) renderMaskTileDirect(g_render_job.dst,g_render_job.y,g_render_job.rows,
                       g_render_job.frame,g_render_job.mask_layers,true,g_render_job.wire);
        else if(g_render_job.composite) vl::renderCompositeFast(g_render_job.dst,0,g_render_job.y,kWidth,
                       g_render_job.rows,g_render_job.composite_scene,g_render_job.frame,g_render_job.wire);
        else vl::renderFast(g_render_job.dst, 0, g_render_job.y, kWidth, g_render_job.rows,
                       g_render_job.scene, g_render_job.state, g_render_job.frame, g_render_job.wire);
        xTaskNotifyGive(g_render_main);
    }
}
void printMode() {
    Serial.printf("MODE,id=%d,fast=%u,wire=%u,dual_gen=%u,background_sim=%u,rows=%d,worker_stack_bytes=%u\n",
                  g_mode, g_mode > 0, g_mode >= 2, g_mode == 3, g_mode==5, g_rows, g_render_worker ? 3072 : 0);
}
void configureMode(int mode) {
    if (g_render_worker) { vTaskDelete(g_render_worker); g_render_worker = nullptr; }
    g_mode = mode;
    g_rows = mode == 4 ? 8 : 16;
    vl::setFastSimulation(mode > 0);
    if (mode == 3 || mode == 5) {
        g_render_main = xTaskGetCurrentTaskHandle();
        if (xTaskCreatePinnedToCore(renderWorker, "vl-render0", 3072, nullptr, 2, &g_render_worker, 0) != pdPASS) {
            g_mode = 2;
            Serial.println("ERROR,MODE,worker_create_failed");
        }
    }
    printMode();
}

#if defined(VLAB_OPT_O3)
constexpr const char *kOptimization = "O3";
#else
constexpr const char *kOptimization = "O2";
#endif

struct Stats {
    uint32_t min_us = 0;
    uint32_t median_us = 0;
    uint32_t p95_us = 0;
    uint32_t p99_us = 0;
    uint32_t max_us = 0;
    uint64_t sum_us = 0;
};

struct FrameTimes {
    uint32_t total_us = 0;
    uint32_t present_us = 0;
    uint32_t background_us = 0;
    uint32_t compute_us = 0;
    uint32_t submit_wait_us = 0;
    uint32_t checksum = 0;
};

uint32_t nearestRank(const uint32_t *sorted, size_t n, uint32_t numerator, uint32_t denominator) {
    if (!n) return 0;
    size_t rank = (n * numerator + denominator - 1U) / denominator;
    if (!rank) rank = 1;
    if (rank > n) rank = n;
    return sorted[rank - 1U];
}

Stats summarize(const uint32_t *values, size_t n) {
    Stats out;
    if (!n) return out;
    uint32_t sorted[256];
    const size_t count = n > 256 ? 256 : n;
    memcpy(sorted, values, count * sizeof(uint32_t));
    std::sort(sorted, sorted + count);
    out.min_us = sorted[0];
    out.median_us = nearestRank(sorted, count, 50, 100);
    out.p95_us = nearestRank(sorted, count, 95, 100);
    out.p99_us = nearestRank(sorted, count, 99, 100);
    out.max_us = sorted[count - 1];
    for (size_t i = 0; i < count; ++i) out.sum_us += values[i];
    return out;
}

void printRaw(const char *prefix, const char *name, int a, int b,
              int rep, const uint32_t *values, size_t n) {
    Serial.printf("%s,%s,%d,%d,%d,%u", prefix, name, a, b, rep,
                  static_cast<unsigned>(n));
    for (size_t i = 0; i < n; ++i) Serial.printf(",%lu", static_cast<unsigned long>(values[i]));
    Serial.println();
}

void printIdentity() {
    esp_chip_info_t chip{};
    esp_chip_info(&chip);
    const uint64_t flash_bytes = ESP.getFlashChipSize();
    const uint64_t psram_bytes = ESP.getPsramSize();
    Serial.printf("IDENTITY,model=%s,revision=%u,cores=%u,cpu_mhz=%u,flash_bytes=%llu,flash_hz=%u,psram_api_bytes=%llu,psram_init=not_requested,display=ILI9341,rotation=landscape-5,spi_host=SPI2,sclk=14,mosi=13,miso=12,dc=2,cs=15,write_hz=%u,read_hz=%u,profile=graphics-only,opt=%s,idf=%s\n",
                  ESP.getChipModel(), static_cast<unsigned>(chip.revision),
                  static_cast<unsigned>(chip.cores), static_cast<unsigned>(ESP.getCpuFreqMHz()),
                  static_cast<unsigned long long>(flash_bytes),
                  static_cast<unsigned>(ESP.getFlashChipSpeed()),
                  static_cast<unsigned long long>(psram_bytes), kWriteHz, kReadHz,
                  kOptimization, esp_get_idf_version());
    Serial.printf("PROVENANCE,source_digest=%s,sketch_md5=%s,build=%s %s\n", VLAB_SOURCE_DIGEST, ESP.getSketchMD5().c_str(), __DATE__, __TIME__);
    printMode();
    Serial.flush();
}

void printCaps(const char *name, uint32_t caps, bool test_alloc) {
    const uint32_t free_now = heap_caps_get_free_size(caps);
    const uint32_t largest = heap_caps_get_largest_free_block(caps);
    const uint32_t low_water = heap_caps_get_minimum_free_size(caps);
    const uint32_t want = (largest > 65536U) ? 65536U : largest;
    void *probe = nullptr;
    if (test_alloc && want) probe = heap_caps_malloc(want, caps);
    const bool dma = probe && esp_ptr_dma_capable(probe);
    const bool external = probe && esp_ptr_external_ram(probe);
    Serial.printf("HEAP,%s,caps=0x%08lx,free=%lu,largest=%lu,min_free=%lu,probe_bytes=%lu,probe_ok=%u,probe_dma=%u,probe_external=%u\n",
                  name, static_cast<unsigned long>(caps), static_cast<unsigned long>(free_now),
                  static_cast<unsigned long>(largest), static_cast<unsigned long>(low_water),
                  static_cast<unsigned long>(probe ? want : 0U), probe ? 1U : 0U,
                  dma ? 1U : 0U, external ? 1U : 0U);
    if (probe) heap_caps_free(probe);
}

void runFragmentationProbe() {
    constexpr size_t kBlockBytes = 512;
    constexpr size_t kBlockCount = 64;
    void *blocks[kBlockCount] = {};
    const uint32_t before_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    const uint32_t before_largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    size_t allocated = 0;
    for (; allocated < kBlockCount; ++allocated) {
        blocks[allocated] = heap_caps_malloc(kBlockBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
        if (!blocks[allocated]) break;
        memset(blocks[allocated], static_cast<int>(allocated), kBlockBytes);
    }
    size_t freed = 0;
    for (size_t i = 0; i < allocated; i += 2) {
        heap_caps_free(blocks[i]);
        blocks[i] = nullptr;
        ++freed;
    }
    const uint32_t fragmented_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    const uint32_t fragmented_largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    const uint32_t probe_bytes = fragmented_largest > 8192U ? 8192U : fragmented_largest;
    void *probe = probe_bytes ? heap_caps_malloc(probe_bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) : nullptr;
    for (size_t i = 0; i < allocated; ++i) if (blocks[i]) heap_caps_free(blocks[i]);
    if (probe) heap_caps_free(probe);
    Serial.printf("FRAGMENT,cap=internal-8bit,block_bytes=%u,requested_blocks=%u,allocated_blocks=%u,freed_blocks=%u,before_free=%lu,before_largest=%lu,fragmented_free=%lu,fragmented_largest=%lu,probe_bytes=%lu,probe_ok=%u,restored_free=%lu,restored_largest=%lu\n",
                  static_cast<unsigned>(kBlockBytes), static_cast<unsigned>(kBlockCount),
                  static_cast<unsigned>(allocated), static_cast<unsigned>(freed),
                  static_cast<unsigned long>(before_free), static_cast<unsigned long>(before_largest),
                  static_cast<unsigned long>(fragmented_free), static_cast<unsigned long>(fragmented_largest),
                  static_cast<unsigned long>(probe ? probe_bytes : 0U), probe ? 1U : 0U,
                  static_cast<unsigned long>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
                  static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)));
}

void runMemory() {
    Serial.println("BEGIN,MEMORY");
    Serial.printf("MEM_CONTEXT,cpufreq_mhz=%u,display_tile_rows=%d,display_tiles=%u,display_tile_bytes=%lu,radio=disabled,audio=disabled,network=disabled\n",
                  static_cast<unsigned>(ESP.getCpuFreqMHz()), kTileRows,
                  static_cast<unsigned>(g_tile_count), static_cast<unsigned long>(kTilePixels * sizeof(uint16_t) * g_tile_count));
    printCaps("default", MALLOC_CAP_DEFAULT, true);
    printCaps("internal-8bit", MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT, true);
    printCaps("internal-dma", MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA, true);
    printCaps("8bit", MALLOC_CAP_8BIT, true);
    printCaps("dma", MALLOC_CAP_DMA, true);
    printCaps("32bit", MALLOC_CAP_32BIT, true);
    printCaps("spiram-8bit", MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT, true);
    runFragmentationProbe();
    const bool integrity = heap_caps_check_integrity_all(true);
    Serial.printf("HEAP_INTEGRITY,all=%u\n", integrity ? 1U : 0U);
    Serial.println("END,MEMORY");
}

bool allocateTiles() {
    const size_t bytes = kTilePixels * sizeof(uint16_t);
    g_tiles[0] = static_cast<uint16_t *>(heap_caps_malloc(bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT));
    if (g_tiles[0]) {
        g_tile_count = 1;
        g_tiles[1] = static_cast<uint16_t *>(heap_caps_malloc(bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT));
        if (g_tiles[1]) g_tile_count = 2;
    }
    if (!g_tile_count) return false;
    for (uint8_t tile = 0; tile < g_tile_count; ++tile) {
        for (size_t i = 0; i < kTilePixels; ++i) {
            const uint32_t x = static_cast<uint32_t>(i % kWidth);
            const uint32_t y = static_cast<uint32_t>(i / kWidth);
            const uint8_t r = static_cast<uint8_t>((x + tile * 47U) & 31U);
            const uint8_t g = static_cast<uint8_t>((y * 2U + tile * 13U) & 63U);
            const uint8_t b = static_cast<uint8_t>((x + y + tile * 71U) & 31U);
            g_tiles[tile][i] = static_cast<uint16_t>((r << 11) | (g << 5) | b);
        }
    }
    return true;
}

void releaseTiles() {
    for (auto &tile : g_tiles) {
        if (tile) heap_caps_free(tile);
        tile = nullptr;
    }
    g_tile_count = 0;
}

bool setLiveScene(vl::Scene scene, uint32_t seed = 0x51a7e123U) {
    if (scene == vl::Scene::Cellular || scene == vl::Scene::Feedback) {
        if (!vl::allocateDemoState(&g_live_state, scene)) return false;
        g_live_state_ready = true;
        vl::resetDemoState(&g_live_state, seed);
    } else {
        vl::releaseDemoState(&g_live_state);
        g_live_state_ready = false;
    }
    g_live_scene = scene;
    g_live_frame = 0;
    return true;
}

FrameTimes renderFrame(vl::Scene scene, bool pipeline, const vl::DemoState *state,
                       uint32_t frame, uint16_t **buffers) {
    setDisplayRotation(5);
    pipeline = pipeline && g_tile_count > 1;
    FrameTimes result;
    const int64_t frame_start = esp_timer_get_time();
    const int64_t compute_start = esp_timer_get_time();
    const bool background = g_mode==5 && g_render_worker && state && state->allocated &&
        (scene==vl::Scene::Cellular || scene==vl::Scene::Feedback);
    if(background) {
        vl::prepareStateForRender(const_cast<vl::DemoState *>(state),scene,true);
        g_simulation_job={scene==vl::Scene::Cellular ? state->cell_a : state->feedback_a,
                          scene==vl::Scene::Cellular ? state->cell_b : state->feedback_b,scene,state->frame};
        xTaskNotifyGive(g_render_worker);
    } else if (state && state->allocated && (scene == vl::Scene::Cellular || scene == vl::Scene::Feedback)) {
        vl::advanceDemoState(const_cast<vl::DemoState *>(state), scene);
    }
    result.compute_us += static_cast<uint32_t>(esp_timer_get_time() - compute_start);

    lcd.startWrite();
    bool pending = false;
    for (int y = 0; y < kHeight; y += g_rows) {
        const uint8_t index = g_tile_count > 1 ? static_cast<uint8_t>((y / g_rows) & 1) : 0;
        const int64_t gen_start = esp_timer_get_time();
        if (g_mode == 3 && g_render_worker) {
            g_render_job = {buffers[index] + kWidth * (g_rows / 2), y + g_rows / 2, g_rows / 2, scene, state, frame, true};
            xTaskNotifyGive(g_render_worker);
            vl::renderFast(buffers[index], 0, y, kWidth, g_rows / 2, scene, state, frame, true);
            ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        } else if (g_mode > 0) vl::renderFast(buffers[index], 0, y, kWidth, g_rows, scene, state, frame, g_mode >= 2);
        else vl::renderRgb565(buffers[index], 0, y, kWidth, g_rows, scene, state, frame);
        result.compute_us += static_cast<uint32_t>(esp_timer_get_time() - gen_start);

        if (pending) {
            const int64_t wait_start = esp_timer_get_time();
            lcd.waitDMA();
            result.submit_wait_us += static_cast<uint32_t>(esp_timer_get_time() - wait_start);
        }
        const int64_t submit_start = esp_timer_get_time();
        if (g_mode >= 2) lcd.pushImageDMA(0, y, kWidth, g_rows, reinterpret_cast<const lgfx::swap565_t *>(buffers[index]));
        else lcd.pushImageDMA(0, y, kWidth, g_rows, buffers[index]);
        result.submit_wait_us += static_cast<uint32_t>(esp_timer_get_time() - submit_start);
        pending = true;

        if (!pipeline) {
            const int64_t wait_start = esp_timer_get_time();
            lcd.waitDMA();
            result.submit_wait_us += static_cast<uint32_t>(esp_timer_get_time() - wait_start);
            pending = false;
        }
    }
    if (pending) {
        const int64_t wait_start = esp_timer_get_time();
        lcd.waitDMA();
        result.submit_wait_us += static_cast<uint32_t>(esp_timer_get_time() - wait_start);
    }
    lcd.endWrite();
    if(background) {
        ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        vl::commitPrefetchedState(const_cast<vl::DemoState *>(state),scene);
        result.background_us=g_background_us;
    }
    result.total_us = static_cast<uint32_t>(esp_timer_get_time() - frame_start);
    static int64_t previous_present = 0;
    const int64_t presented = esp_timer_get_time();
    result.present_us = previous_present ? static_cast<uint32_t>(presented - previous_present) : 0;
    previous_present = presented;
    // Inspect one final tile per measured window, outside all frame/cadence samples.
    return result;
}

void fillPattern(uint16_t *buffer, int width, int height, uint32_t seed) {
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const uint32_t n = static_cast<uint32_t>(x * 31 + y * 17) ^ seed;
            const uint16_t r = static_cast<uint16_t>((n >> 1) & 31U);
            const uint16_t g = static_cast<uint16_t>((n >> 3) & 63U);
            const uint16_t b = static_cast<uint16_t>((n >> 7) & 31U);
            buffer[y * width + x] = static_cast<uint16_t>((r << 11) | (g << 5) | b);
        }
    }
}

void pushFullFrame(uint16_t *buffer, int rows, bool dma, bool wire = false) {
    lcd.startWrite();
    for (int y = 0; y < kHeight; y += rows) {
        const int h = (y + rows > kHeight) ? kHeight - y : rows;
        if (wire) lcd.pushImageDMA(0,y,kWidth,h,reinterpret_cast<const lgfx::swap565_t *>(buffer));
        else if (dma) lcd.pushImageDMA(0, y, kWidth, h, buffer);
        else lcd.pushImage(0, y, kWidth, h, buffer);
    }
    lcd.waitDMA();
    lcd.endWrite();
}

void runLcdSweep() {
    static constexpr int rows_list[] = {1, 2, 4, 8, 12, 16, 24, 32, 48, 60, 80, 120, 240};
    constexpr size_t n = 12;
    uint32_t samples[n];
    Serial.println("BEGIN,LCD");
    for (const char *strategy : {"push-sync", "push-dma", "wire-dma"}) {
        const bool dma = strcmp(strategy, "push-sync") != 0;
        const bool wire = strcmp(strategy,"wire-dma")==0;
        for (int rows : rows_list) {
            const size_t bytes = static_cast<size_t>(kWidth) * rows * sizeof(uint16_t);
            const uint32_t caps = dma ? (MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT)
                                      : (MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
            uint16_t *buffer = static_cast<uint16_t *>(heap_caps_malloc(bytes, caps));
            if (!buffer) {
                Serial.printf("LCD_SKIP,%s,%d,bytes=%lu,largest=%lu,caps=0x%08lx\n", strategy, rows,
                              static_cast<unsigned long>(bytes),
                              static_cast<unsigned long>(heap_caps_get_largest_free_block(caps)),
                              static_cast<unsigned long>(caps));
                continue;
            }
            fillPattern(buffer, kWidth, rows, static_cast<uint32_t>(rows * 17));
            if(wire) for(size_t i=0;i<bytes/2;++i) buffer[i]=static_cast<uint16_t>((buffer[i]>>8)|(buffer[i]<<8));
            for (int warm = 0; warm < 2; ++warm) pushFullFrame(buffer, rows, dma, wire);
            for (int rep = 0; rep < 3; ++rep) {
                for (size_t s = 0; s < n; ++s) {
                    const int64_t start = esp_timer_get_time();
                    pushFullFrame(buffer, rows, dma, wire);
                    samples[s] = static_cast<uint32_t>(esp_timer_get_time() - start);
                    delay(1);
                }
                const Stats st = summarize(samples, n);
                const uint32_t mbps_x100 = st.median_us ? static_cast<uint32_t>((15360000ULL / st.median_us)) : 0;
                Serial.printf("LCD,%s,%d,%d,%u,%lu,%lu,%lu,%lu,%lu,%lu\n", strategy, rows, rep,
                              static_cast<unsigned>(n), static_cast<unsigned long>(st.median_us),
                              static_cast<unsigned long>(st.p95_us), static_cast<unsigned long>(st.p99_us),
                              static_cast<unsigned long>(st.max_us), static_cast<unsigned long>(mbps_x100),
                              static_cast<unsigned long>(153600U));
                printRaw("LCR", strategy, rows, static_cast<int>(bytes), rep, samples, n);
            }
            heap_caps_free(buffer);
        }
    }
    Serial.println("END,LCD");
}

void runPartialSweep() {
    struct Rect { int w; int h; };
    static constexpr Rect rects[] = {{320, 1}, {320, 8}, {320, 16}, {160, 120}, {80, 60}, {40, 30}};
    constexpr size_t n = 40;
    uint32_t samples[n];
    Serial.println("BEGIN,PARTIAL");
    for (size_t r = 0; r < sizeof(rects) / sizeof(rects[0]); ++r) {
        const int w = rects[r].w, h = rects[r].h;
        const size_t bytes = static_cast<size_t>(w) * h * sizeof(uint16_t);
        uint16_t *buffer = static_cast<uint16_t *>(heap_caps_malloc(bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT));
        if (!buffer) {
            Serial.printf("PARTIAL_SKIP,%d,%d,bytes=%lu,largest=%lu\n", w, h,
                          static_cast<unsigned long>(bytes),
                          static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT)));
            continue;
        }
        fillPattern(buffer, w, h, static_cast<uint32_t>(r * 73U));
        const int x = (kWidth - w) / 2;
        const int y = (kHeight - h) / 2;
        for (int warm = 0; warm < 2; ++warm) {
            lcd.startWrite();
            lcd.pushImageDMA(x, y, w, h, buffer);
            lcd.waitDMA();
            lcd.endWrite();
        }
        for (size_t i = 0; i < n; ++i) {
            const int64_t start = esp_timer_get_time();
            lcd.startWrite();
            lcd.pushImageDMA(x, y, w, h, buffer);
            lcd.waitDMA();
            lcd.endWrite();
            samples[i] = static_cast<uint32_t>(esp_timer_get_time() - start);
            delay(1);
        }
        const Stats st = summarize(samples, n);
        const uint32_t bytes_changed = static_cast<uint32_t>(w * h * 2);
        const uint32_t rate_kbs = st.median_us ? static_cast<uint32_t>((static_cast<uint64_t>(bytes_changed) * 1000ULL) / st.median_us) : 0;
        Serial.printf("PARTIAL,%d,%d,%u,%lu,%lu,%lu,%lu,%lu,%lu\n", w, h,
                      static_cast<unsigned>(n), static_cast<unsigned long>(st.median_us),
                      static_cast<unsigned long>(st.p95_us), static_cast<unsigned long>(st.p99_us),
                      static_cast<unsigned long>(st.max_us), static_cast<unsigned long>(bytes_changed),
                      static_cast<unsigned long>(rate_kbs));
        printRaw("PRAW", "push-dma", w, h, 0, samples, n);
        heap_caps_free(buffer);
    }
    Serial.println("END,PARTIAL");
}

void resetKernelInputs(uint8_t *byte_a, uint8_t *byte_b, size_t byte_count,
                       uint8_t *packed_a, uint8_t *packed_b, size_t packed_count,
                       uint32_t seed) {
    memset(byte_a, 0, byte_count);
    memset(byte_b, 0, byte_count);
    memset(packed_a, 0, packed_count);
    memset(packed_b, 0, packed_count);
    uint32_t s = seed ? seed : 0x6d2b79f5U;
    for (size_t i = 0; i < byte_count; ++i) {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        byte_a[i] = static_cast<uint8_t>((s >> 30) & 1U);
    }
    for (size_t i = 0; i < packed_count; ++i) {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        packed_a[i] = 0;
        for (int bit = 0; bit < 8; ++bit) {
            const size_t cell = i * 8 + bit;
            if (cell < byte_count) packed_a[i] |= byte_a[cell] << bit;
        }
    }
}

void runKernels() {
    constexpr int max_w = kWidth;
    constexpr int max_h = kTileRows;
    constexpr size_t max_pixels = static_cast<size_t>(max_w) * max_h;
    const int cell_widths[2] = {64, 128};
    const int cell_heights[2] = {48, 96};
    const size_t max_cells = static_cast<size_t>(128) * 96;
    const size_t max_packed = (max_cells + 7U) / 8U;

    uint16_t *out = static_cast<uint16_t *>(heap_caps_malloc(max_pixels * sizeof(uint16_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT));
    uint16_t *a565 = static_cast<uint16_t *>(heap_caps_malloc(max_pixels * sizeof(uint16_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    uint16_t *b565 = static_cast<uint16_t *>(heap_caps_malloc(max_pixels * sizeof(uint16_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    uint8_t *indices = static_cast<uint8_t *>(heap_caps_malloc(max_pixels, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    uint8_t *packed4 = static_cast<uint8_t *>(heap_caps_malloc((max_pixels + 1U) / 2U, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    uint8_t *cells_a = static_cast<uint8_t *>(heap_caps_malloc(max_cells, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    uint8_t *cells_b = static_cast<uint8_t *>(heap_caps_malloc(max_cells, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    uint8_t *life_a = static_cast<uint8_t *>(heap_caps_malloc(max_packed, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    uint8_t *life_b = static_cast<uint8_t *>(heap_caps_malloc(max_packed, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    int16_t *osc = static_cast<int16_t *>(heap_caps_malloc(512U * sizeof(int16_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    if (!out || !a565 || !b565 || !indices || !packed4 || !cells_a || !cells_b || !life_a || !life_b || !osc) {
        Serial.printf("ERROR,KERNELS,allocation_failed,free=%lu,largest=%lu\n",
                      static_cast<unsigned long>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
                      static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)));
        if (out) heap_caps_free(out); if (a565) heap_caps_free(a565); if (b565) heap_caps_free(b565);
        if (indices) heap_caps_free(indices); if (packed4) heap_caps_free(packed4);
        if (cells_a) heap_caps_free(cells_a); if (cells_b) heap_caps_free(cells_b);
        if (life_a) heap_caps_free(life_a); if (life_b) heap_caps_free(life_b); if (osc) heap_caps_free(osc);
        Serial.println("END,KERNELS");
        return;
    }
    for (size_t i = 0; i < max_pixels; ++i) {
        indices[i] = static_cast<uint8_t>((i * 37U + (i >> 4) * 13U) & 255U);
        packed4[i >> 1] = static_cast<uint8_t>((i * 11U) & 255U);
        a565[i] = static_cast<uint16_t>((i * 31U) & 0xffffU);
        b565[i] = static_cast<uint16_t>((i * 73U + 0x5610U) & 0xffffU);
    }
    constexpr size_t sample_count = kKernelSamples;
    uint32_t samples[sample_count];
    Serial.println("BEGIN,KERNELS");
    Serial.printf("KERNEL_CONTEXT,seed=%lu,samples_per_case=%d,repetitions=%d,warmups=3,delay_outside_us=1000,allocator=internal,workspace_bytes=%lu,opt=%s\n",
                  static_cast<unsigned long>(kKernelSeed), kKernelSamples, kKernelReps,
                  static_cast<unsigned long>(max_pixels * (sizeof(uint16_t) * 3U) + max_pixels + (max_pixels + 1U) / 2U + max_cells * 2U + max_packed * 2U + 512U * sizeof(int16_t)),
                  kOptimization);
    for (int size = 0; size < 2; ++size) {
        const int rows = size ? 16 : 4;
        const size_t pixels = static_cast<size_t>(max_w) * rows;
        const int cw = cell_widths[size], ch = cell_heights[size];
        const size_t cells = static_cast<size_t>(cw) * ch;
        const size_t packed = (cells + 7U) / 8U;
        for (int rep = 0; rep < kKernelReps; ++rep) {
            const uint32_t seed = kKernelSeed + static_cast<uint32_t>(size * 101);
            const char *names[] = {"rgb565-direct-trig", "rgb565-lut-q15", "interference-lut",
                                   "palette-expand-8", "palette-expand-4-interp", "blend-rgb565-4bit",
                                   "oscillator-float", "oscillator-q15", "cellular-byte", "cellular-packed",
                                   "feedback-stencil"};
            for (int kernel_id = 0; kernel_id < 11; ++kernel_id) {
                const char *name = names[kernel_id];
                resetKernelInputs(cells_a, cells_b, cells, life_a, life_b, packed, seed);
                for (int warm = 0; warm < 3; ++warm) {
                    if (kernel_id == 0) vl::renderDirectMath(out, 0, 0, max_w, rows, warm);
                    else if (kernel_id == 1) vl::renderLutQ15(out, 0, 0, max_w, rows, warm);
                    else if (kernel_id == 2) vl::renderInterference(out, 0, 0, max_w, rows, warm);
                    else if (kernel_id == 3) vl::expandIndexed(indices, out, pixels);
                    else if (kernel_id == 4) vl::expandPacked4(packed4, out, pixels);
                    else if (kernel_id == 5) vl::blend565(a565, b565, out, pixels, 7);
                    else if (kernel_id == 6) vl::oscillatorFloat(osc, size ? 512U : 128U, warm);
                    else if (kernel_id == 7) vl::oscillatorQ15(osc, size ? 512U : 128U, warm);
                    else if (kernel_id == 8) vl::lifeByteStep(cells_a, cells_b, cw, ch);
                    else if (kernel_id == 9) vl::lifePackedStep(life_a, life_b, cw, ch);
                    else vl::feedbackStep(cells_a, cells_b, cw, ch, warm);
                }
                resetKernelInputs(cells_a, cells_b, cells, life_a, life_b, packed, seed);
                uint32_t last_hash = 0;
                for (size_t s = 0; s < sample_count; ++s) {
                    const int64_t start = esp_timer_get_time();
                    if (kernel_id == 0) vl::renderDirectMath(out, 0, 0, max_w, rows, static_cast<uint32_t>(s));
                    else if (kernel_id == 1) vl::renderLutQ15(out, 0, 0, max_w, rows, static_cast<uint32_t>(s));
                    else if (kernel_id == 2) vl::renderInterference(out, 0, 0, max_w, rows, static_cast<uint32_t>(s));
                    else if (kernel_id == 3) vl::expandIndexed(indices, out, pixels);
                    else if (kernel_id == 4) vl::expandPacked4(packed4, out, pixels);
                    else if (kernel_id == 5) vl::blend565(a565, b565, out, pixels, 7);
                    else if (kernel_id == 6) vl::oscillatorFloat(osc, size ? 512U : 128U, static_cast<uint32_t>(s));
                    else if (kernel_id == 7) vl::oscillatorQ15(osc, size ? 512U : 128U, static_cast<uint32_t>(s));
                    else if (kernel_id == 8) {
                        vl::lifeByteStep(cells_a, cells_b, cw, ch);
                        uint8_t *tmp = cells_a; cells_a = cells_b; cells_b = tmp;
                    } else if (kernel_id == 9) {
                        vl::lifePackedStep(life_a, life_b, cw, ch);
                        uint8_t *tmp = life_a; life_a = life_b; life_b = tmp;
                    } else {
                        vl::feedbackStep(cells_a, cells_b, cw, ch, static_cast<uint32_t>(s));
                        uint8_t *tmp = cells_a; cells_a = cells_b; cells_b = tmp;
                    }
                    samples[s] = static_cast<uint32_t>(esp_timer_get_time() - start);
                    delay(1);
                }
                if (kernel_id == 6 || kernel_id == 7)
                    last_hash = vl::checksum32(osc, (size ? 512U : 128U) * sizeof(int16_t));
                else if (kernel_id == 8 || kernel_id == 10)
                    last_hash = vl::checksum32(cells_a, cells);
                else if (kernel_id == 9)
                    last_hash = vl::checksum32(life_a, packed);
                else last_hash = vl::checksum32(out, pixels * sizeof(uint16_t));
                const Stats st = summarize(samples, sample_count);
                Serial.printf("KERNEL,%s,%d,%d,%u,%lu,%lu,%lu,%lu,%08lx\n", name, size, rep,
                              static_cast<unsigned>(sample_count), static_cast<unsigned long>(st.median_us),
                              static_cast<unsigned long>(st.p95_us), static_cast<unsigned long>(st.p99_us),
                              static_cast<unsigned long>(st.max_us), static_cast<unsigned long>(last_hash));
                printRaw("KR", name, size, 0, rep, samples, sample_count);
            }
        }
    }
    heap_caps_free(out); heap_caps_free(a565); heap_caps_free(b565); heap_caps_free(indices);
    heap_caps_free(packed4); heap_caps_free(cells_a); heap_caps_free(cells_b);
    heap_caps_free(life_a); heap_caps_free(life_b); heap_caps_free(osc);
    Serial.println("END,KERNELS");
}

void runSceneSweep() {
    static const vl::Scene scenes[] = {vl::Scene::Plasma, vl::Scene::Interference, vl::Scene::Cellular, vl::Scene::Feedback};
    if (g_tile_count < 2) {
        Serial.println("ERROR,SCENES,two_dma_tiles_required");
        Serial.println("END,SCENES");
        return;
    }
    uint32_t total[kFrameSamples], compute[kFrameSamples], wait[kFrameSamples], cadence[kFrameSamples], background[kFrameSamples];
    Serial.println("BEGIN,SCENES");
    printMode();
    Serial.printf("SCENE_CONTEXT,frame=320x240,rgb565_bytes=153600,rows=%d,warmups=3,samples=%d,repetitions=3,strategies=wait-each,pipeline,write_hz=%u\n",
                  g_rows, kFrameSamples, kWriteHz);
    for (vl::Scene scene : scenes) {
        for (int strategy = 0; strategy < 2; ++strategy) {
            const bool pipeline = strategy != 0;
            for (int rep = 0; rep < 3; ++rep) {
                vl::DemoState state{};
                const bool needs_state = scene == vl::Scene::Cellular || scene == vl::Scene::Feedback;
                if (needs_state && !vl::allocateDemoState(&state, scene)) {
                    Serial.printf("SCENE_SKIP,%s,%s,allocation_failed\n", vl::sceneName(scene), pipeline ? "pipeline" : "wait-each");
                    break;
                }
                vl::resetDemoState(&state, kKernelSeed + static_cast<uint32_t>(rep));
                for (int w = 0; w < 3; ++w) { renderFrame(scene, pipeline, &state, static_cast<uint32_t>(w), g_tiles); delay(1); }
                FrameTimes t;
                for (size_t i = 0; i < kFrameSamples; ++i) {
                    t = renderFrame(scene, pipeline, &state, static_cast<uint32_t>(i + rep * 17), g_tiles);
                    total[i] = t.total_us;
                    compute[i] = t.compute_us;
                    wait[i] = t.submit_wait_us;
                    cadence[i] = t.present_us;
                    background[i] = t.background_us;
                    delay(1);
                }
                t.checksum=vl::checksum32(g_tiles[((kHeight-g_rows)/g_rows)&1],kWidth*g_rows*2);
                const Stats st = summarize(total, kFrameSamples);
                const Stats sc = summarize(compute, kFrameSamples);
                const Stats sw = summarize(wait, kFrameSamples);
                const uint32_t fps_x100 = st.median_us ? static_cast<uint32_t>(100000000ULL / st.median_us) : 0;
                Serial.printf("SCENE,%s,%s,%d,%u,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%u,%08lx\n",
                              vl::sceneName(scene), pipeline ? "pipeline" : "wait-each", rep,
                              static_cast<unsigned>(kFrameSamples), static_cast<unsigned long>(st.median_us),
                              static_cast<unsigned long>(st.p95_us), static_cast<unsigned long>(st.p99_us),
                              static_cast<unsigned long>(st.max_us), static_cast<unsigned long>(sc.median_us),
                              static_cast<unsigned long>(sw.median_us), static_cast<unsigned long>(st.sum_us / kFrameSamples),
                              fps_x100, t.checksum);
                printRaw("FR", vl::sceneName(scene), pipeline ? 1 : 0, rep, 0, total, kFrameSamples);
                printRaw("FRC", vl::sceneName(scene), pipeline ? 1 : 0, rep, 0, compute, kFrameSamples);
                printRaw("FRW", vl::sceneName(scene), pipeline ? 1 : 0, rep, 0, wait, kFrameSamples);
                printRaw("FRI", vl::sceneName(scene), pipeline ? 1 : 0, rep, 0, cadence, kFrameSamples);
                printRaw("FRB", vl::sceneName(scene), pipeline ? 1 : 0, rep, 0, background, kFrameSamples);
                vl::releaseDemoState(&state);
            }
        }
    }
    Serial.println("END,SCENES");
}

uint16_t *g_core_output = nullptr;
TaskHandle_t g_core_worker = nullptr;
TaskHandle_t g_core_main = nullptr;
uint32_t g_core_phase = 0;
std::atomic<bool> g_core_stop{false};

void coreWorker(void *) {
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        if (g_core_stop.load(std::memory_order_acquire)) {
            xTaskNotifyGive(g_core_main);
            vTaskDelete(nullptr);
            return;
        }
        vl::renderLutQ15(g_core_output + kWidth * 32, 0, 32, kWidth, 32, g_core_phase);
        xTaskNotifyGive(g_core_main);
    }
}

void runCoreSweep() {
    constexpr int rows = 64;
    constexpr size_t pixels = static_cast<size_t>(kWidth) * rows;
    constexpr size_t n = 48;
    uint32_t single[n], dual[n];
    g_core_output = static_cast<uint16_t *>(heap_caps_malloc(pixels * sizeof(uint16_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT));
    if (!g_core_output) {
        Serial.printf("ERROR,CORES,allocation_failed,bytes=%lu,largest=%lu\n", static_cast<unsigned long>(pixels * sizeof(uint16_t)),
                      static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT)));
        Serial.println("END,CORES");
        return;
    }
    g_core_main = xTaskGetCurrentTaskHandle();
    g_core_stop.store(false, std::memory_order_release);
    const BaseType_t created = xTaskCreatePinnedToCore(coreWorker, "vl-core0", 3072, nullptr, 2, &g_core_worker, 0);
    if (created != pdPASS) {
        Serial.println("ERROR,CORES,worker_create_failed");
        heap_caps_free(g_core_output);
        g_core_output = nullptr;
        Serial.println("END,CORES");
        return;
    }
    Serial.println("BEGIN,CORES");
    Serial.printf("CORE_CONTEXT,workload=lut-q15-rgb565,width=%d,height=%d,pixels=%lu,clock_mhz=%u,main_core=%d,worker_core=0,worker_stack_bytes=3072,samples=%u,repetitions=3\n",
                  kWidth, rows, static_cast<unsigned long>(pixels), static_cast<unsigned>(ESP.getCpuFreqMHz()),
                  xPortGetCoreID(), static_cast<unsigned>(n));
    for (int warm = 0; warm < 5; ++warm) {
        g_core_phase = static_cast<uint32_t>(warm);
        vl::renderLutQ15(g_core_output, 0, 0, kWidth, rows, g_core_phase);
        xTaskNotifyGive(g_core_worker);
        vl::renderLutQ15(g_core_output, 0, 0, kWidth, 32, g_core_phase);
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    }
    for (int rep = 0; rep < 3; ++rep) {
        for (size_t i = 0; i < n; ++i) {
            g_core_phase = static_cast<uint32_t>(i + rep * 37);
            int64_t start = esp_timer_get_time();
            vl::renderLutQ15(g_core_output, 0, 0, kWidth, rows, g_core_phase);
            single[i] = static_cast<uint32_t>(esp_timer_get_time() - start);
            delay(1);

            start = esp_timer_get_time();
            xTaskNotifyGive(g_core_worker);
            vl::renderLutQ15(g_core_output, 0, 0, kWidth, 32, g_core_phase);
            ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
            dual[i] = static_cast<uint32_t>(esp_timer_get_time() - start);
            delay(1);
        }
        const Stats ss = summarize(single, n), sd = summarize(dual, n);
        const uint32_t speedup_x100 = sd.median_us ? static_cast<uint32_t>((static_cast<uint64_t>(ss.median_us) * 100U) / sd.median_us) : 0;
        Serial.printf("CORE,%d,%d,%u,%lu,%lu,%lu,%lu,%lu,%lu,%u,%08lx\n", rep, 1, static_cast<unsigned>(n),
                      static_cast<unsigned long>(ss.median_us), static_cast<unsigned long>(ss.p95_us),
                      static_cast<unsigned long>(ss.p99_us), static_cast<unsigned long>(ss.max_us),
                      static_cast<unsigned long>(sd.median_us), static_cast<unsigned long>(sd.p95_us), speedup_x100,
                      vl::checksum32(g_core_output, pixels * sizeof(uint16_t)));
        printRaw("COR", "single", rep, 0, 0, single, n);
        printRaw("COR", "dual", rep, 0, 0, dual, n);
    }
    g_core_stop.store(true, std::memory_order_release);
    TaskHandle_t worker_to_stop = g_core_worker;
    xTaskNotifyGive(worker_to_stop);
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    g_core_worker = nullptr;
    heap_caps_free(g_core_output);
    g_core_output = nullptr;
    g_core_main = nullptr;
    Serial.println("END,CORES");
}

void rawScrollCommand(uint8_t command, const uint16_t *values, size_t count) {
    lcd.startWrite();
    lcd.writeCommand(command);
    for (size_t i = 0; i < count; ++i) {
        lcd.writeData(static_cast<uint8_t>(values[i] >> 8));
        lcd.writeData(static_cast<uint8_t>(values[i]));
    }
    lcd.endWrite();
}

void runHardwareScroll() {
    Serial.println("BEGIN,SCROLL");
    lcd.waitDMA();
    setDisplayRotation(6);
    lcd.fillScreen(0x0000);
    const int width = lcd.width();
    const int height = lcd.height();
    for (int y = 0; y < height; y += 8) {
        const uint16_t color = static_cast<uint16_t>(((y / 8) & 31) << 11 |
                                                      ((y * 2 / 8) & 63) << 5 |
                                                      ((y / 8 * 3) & 31));
        lcd.fillRect(0, y, width, 7, color);
    }
    const uint16_t def[] = {0, static_cast<uint16_t>(height), 0};
    rawScrollCommand(0x33, def, 3); // ILI9341 VSCRDEF: top, scroll, bottom fixed rows.
    const size_t n = 160;
    uint32_t samples[n];
    uint32_t offset = 0;
    for (size_t i = 0; i < n; ++i) {
        offset = static_cast<uint32_t>((offset + 2U) % height);
        const uint16_t start[] = {static_cast<uint16_t>(offset)};
        const int64_t begin = esp_timer_get_time();
        rawScrollCommand(0x37, start, 1); // ILI9341 VSCRSADD.
        samples[i] = static_cast<uint32_t>(esp_timer_get_time() - begin);
        delay(10);
    }
    const Stats st = summarize(samples, n);
    Serial.printf("SCROLL,driver=ILI9341,api=VSCRDEF+VSCRSADD,rotation=portrait-6,width=%d,height=%d,samples=%u,median_us=%lu,p95_us=%lu,p99_us=%lu,max_us=%lu,final_start=%lu,software_lgfx_scroll=copyRect\n",
                  width, height, static_cast<unsigned>(n), static_cast<unsigned long>(st.median_us),
                  static_cast<unsigned long>(st.p95_us), static_cast<unsigned long>(st.p99_us),
                  static_cast<unsigned long>(st.max_us), static_cast<unsigned long>(offset));
    printRaw("SCR", "VSCRSADD", height, 2, 0, samples, n);
    const uint16_t zero[] = {0};
    delay(1000);
    rawScrollCommand(0x37, zero, 1);
    const uint16_t clear_def[] = {0, static_cast<uint16_t>(height), 0};
    rawScrollCommand(0x33, clear_def, 3);
    setDisplayRotation(5);
    lcd.fillScreen(0x0000);
    Serial.println("END,SCROLL");
}

void runStress(uint32_t seconds) {
    if (!seconds) seconds = 600;
    if (seconds > 7200) seconds = 7200;
    Serial.printf("BEGIN,STRESS,seconds=%lu\n", static_cast<unsigned long>(seconds));
    const int64_t start = esp_timer_get_time();
    int64_t last_report = start;
    uint32_t frames = 0;
    uint32_t scene_frames[4] = {};
    uint64_t scene_render_us[4] = {};
    uint32_t minute = UINT32_MAX;
    bool stopped = false;
    while (!stopped) {
        const uint32_t elapsed_s = static_cast<uint32_t>((esp_timer_get_time() - start) / 1000000);
        if (elapsed_s >= seconds) break;
        const uint32_t current_minute = elapsed_s / 60U;
        const vl::Scene scene = static_cast<vl::Scene>(current_minute % 4U);
        if (current_minute != minute) {
            minute = current_minute;
            if (!setLiveScene(scene, kKernelSeed + minute * 101U)) {
                Serial.printf("STRESS_ERROR,scene_alloc=%s,free=%lu,largest=%lu\n", vl::sceneName(scene),
                              static_cast<unsigned long>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
                              static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)));
                break;
            }
        }
        FrameTimes rendered = renderFrame(scene, true, g_live_state_ready ? &g_live_state : nullptr, frames, g_tiles);
        ++scene_frames[static_cast<int>(scene)];
        scene_render_us[static_cast<int>(scene)] += rendered.total_us;
        delay(1); // Scheduler service included in sustained wall-clock FPS.
        ++frames;
        if (Serial.available()) {
            String stop = Serial.readStringUntil('\n');
            stop.trim();
            if (stop.equalsIgnoreCase("STOP")) stopped = true;
        }
        const int64_t now = esp_timer_get_time();
        if (now - last_report >= 60000000LL || stopped) {
            const uint32_t run_s = static_cast<uint32_t>((now - start) / 1000000);
            const uint32_t used_frames = frames;
            const uint32_t fps_x100 = run_s ? static_cast<uint32_t>((static_cast<uint64_t>(used_frames) * 100U) / run_s) : 0;
            const UBaseType_t stack_words = uxTaskGetStackHighWaterMark(nullptr);
            Serial.printf("STRESS,elapsed_s=%lu,frames=%lu,avg_fps_x100=%u,free=%lu,largest=%lu,lowwater=%lu,stack_free_bytes=%lu,scene=%s\n",
                          static_cast<unsigned long>(run_s), static_cast<unsigned long>(used_frames), fps_x100,
                          static_cast<unsigned long>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
                          static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
                          static_cast<unsigned long>(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
                          static_cast<unsigned long>(stack_words), vl::sceneName(scene));
            last_report = now;
        }
    }
    const uint32_t elapsed = static_cast<uint32_t>((esp_timer_get_time() - start) / 1000000);
    const uint32_t fps_x100 = elapsed ? static_cast<uint32_t>((static_cast<uint64_t>(frames) * 100U) / elapsed) : 0;
    Serial.printf("STRESS_END,elapsed_s=%lu,frames=%lu,avg_fps_x100=%u,stopped=%u,heap_free=%lu,heap_largest=%lu,heap_lowwater=%lu\n",
                  static_cast<unsigned long>(elapsed), static_cast<unsigned long>(frames), fps_x100, stopped ? 1U : 0U,
                  static_cast<unsigned long>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
                  static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
                  static_cast<unsigned long>(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)));
    vl::releaseDemoState(&g_live_state);
    g_live_state_ready = false;
    for(int i=0;i<4;++i) Serial.printf("STRESS_SCENE,%s,frames=%lu,render_us=%llu\n",vl::sceneName(static_cast<vl::Scene>(i)),static_cast<unsigned long>(scene_frames[i]),static_cast<unsigned long long>(scene_render_us[i]));
    Serial.println("END,STRESS");
}

void runOptimizationKernels() {
    Serial.println("BEGIN,OPT"); printMode();
    uint32_t samples[256];
    uint8_t *a = static_cast<uint8_t *>(heap_caps_malloc(1536, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    uint8_t *b = static_cast<uint8_t *>(heap_caps_malloc(1536, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    uint16_t *colors_a = static_cast<uint16_t *>(heap_caps_malloc(10240,MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    uint16_t *colors_b = static_cast<uint16_t *>(heap_caps_malloc(10240,MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    uint8_t *fa=static_cast<uint8_t *>(heap_caps_malloc(12288,MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    uint8_t *fb=static_cast<uint8_t *>(heap_caps_malloc(12288,MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    if(!a || !b || !colors_a || !colors_b || !fa || !fb || g_tile_count<2) {
        if(a) heap_caps_free(a); if(b) heap_caps_free(b);
        if(colors_a) heap_caps_free(colors_a); if(colors_b) heap_caps_free(colors_b);
        if(fa) heap_caps_free(fa); if(fb) heap_caps_free(fb);
        Serial.println("ERROR,OPT,alloc"); return;
    }
    for(int i=0;i<5120;++i) { colors_a[i]=static_cast<uint16_t>(i*7919); colors_b[i]=static_cast<uint16_t>(i*4153+12345); }
    vl::blend565(colors_a,colors_b,g_tiles[0],5120,7);
    vl::blendPacked565(colors_a,colors_b,g_tiles[1],5120,7);
    if(memcmp(g_tiles[0],g_tiles[1],10240)) { Serial.println("ERROR,OPT,blend_mismatch"); }
    const char *names[]={"rgb565-reference","rgb565-fast","rgb565-wire","cellular-packed-matched","cellular-bits","blend-reference","blend-packed","feedback-reference","feedback-rolling"};
    for (int size=0; size<2; ++size) {
        const int rows = size ? 16 : 4, pixels=kWidth*rows;
        const int cw = size ? 128 : 64, ch = size ? 96 : 48, bytes=cw*ch/8;
        for(int kernel=0; kernel<9; ++kernel) for(int rep=0; rep<3; ++rep) {
            for(int i=0;i<bytes;++i) a[i] = static_cast<uint8_t>(i*37+17);
            for(int i=0;i<cw*ch;++i) fa[i]=static_cast<uint8_t>(i*73+i/cw*37);
            auto step = [&](int phase, bool advance) {
                if(kernel==0) vl::renderLutQ15(g_tiles[0],0,0,kWidth,rows,phase);
                else if(kernel<3) vl::renderFast(g_tiles[0],0,0,kWidth,rows,vl::Scene::Plasma,nullptr,phase,kernel==2);
                else if(kernel<5) {
                    if(kernel==3) vl::lifePackedStep(a,b,cw,ch); else vl::lifeBitsStep(a,b,cw,ch);
                    if(advance) {uint8_t *t=a;a=b;b=t;}
                } else if(kernel==5) vl::blend565(colors_a,colors_b,g_tiles[0],pixels,7);
                else if(kernel==6) vl::blendPacked565(colors_a,colors_b,g_tiles[0],pixels,7);
                else {
                    if(kernel==7) vl::feedbackStep(fa,fb,cw,ch,phase);
                    else vl::feedbackFastStep(fa,fb,cw,ch,phase);
                    if(advance) { uint8_t *t=fa;fa=fb;fb=t; }
                }
            };
            for(int warm=0;warm<3;++warm) step(warm,false);
            for(int i=0;i<256;++i) {
                int64_t start=esp_timer_get_time(); step(i,true);
                samples[i]=static_cast<uint32_t>(esp_timer_get_time()-start); delay(1);
            }
            printRaw("KR",names[kernel],size,0,rep,samples,256);
            Serial.printf("OPT_HASH,%s,%d,%d,%08lx\n",names[kernel],size,rep,vl::checksum32(kernel>=7 ? static_cast<void *>(fa) : kernel==3 || kernel==4 ? static_cast<void *>(a) : static_cast<void *>(g_tiles[0]),kernel>=7 ? cw*ch : kernel==3 || kernel==4 ? bytes : pixels*2));
        }
    }
    heap_caps_free(a);heap_caps_free(b);heap_caps_free(colors_a);heap_caps_free(colors_b);heap_caps_free(fa);heap_caps_free(fb);
    Serial.println("END,OPT");
}

void runSelfTest() {
    Serial.println("BEGIN,SELFTEST");
    uint8_t a[64], b[64], pa[8] = {}, pb[8] = {};
    for (int i = 0; i < 64; ++i) {
        a[i] = ((i * 13 + i / 8 * 7) % 11) < 4;
        pa[i >> 3] |= a[i] << (i & 7);
    }
    bool life_ok = true;
    for (int step = 0; step < 20; ++step) {
        vl::lifeByteStep(a, b, 8, 8);
        vl::lifePackedStep(pa, pb, 8, 8);
        for (int i = 0; i < 64; ++i) if (b[i] != ((pb[i >> 3] >> (i & 7)) & 1)) life_ok = false;
        memcpy(a, b, sizeof(a)); memcpy(pa, pb, sizeof(pa));
    }
    int16_t f[128], q[128];
    vl::oscillatorFloat(f, 128, 17); vl::oscillatorQ15(q, 128, 17);
    int max_error = 0;
    for (int i = 0; i < 128; ++i) max_error = std::max(max_error, abs(int(f[i]) - int(q[i])));
    const uint16_t colors[] = {0xf800, 0x07e0, 0x001f, 0xffff};
    bool readback_ok = g_tile_count == 2;
    for (int i = 0; i < 4 && g_tile_count; ++i) {
        for (int pixel = 0; pixel < 64; ++pixel) g_tiles[0][pixel] = g_mode >= 2 ? static_cast<uint16_t>((colors[i]>>8)|(colors[i]<<8)) : colors[i];
        lcd.startWrite();
        if(g_mode>=2) lcd.pushImageDMA(i*12,0,8,8,reinterpret_cast<const lgfx::swap565_t *>(g_tiles[0]));
        else lcd.pushImageDMA(i * 12, 0, 8, 8, g_tiles[0]);
        lcd.waitDMA(); lcd.endWrite();
        uint16_t observed = lcd.readPixel(i * 12 + 4, 4);
        Serial.printf("PIXEL,expected=%04x,observed=%04x\n", colors[i], observed);
        if (observed != colors[i]) readback_ok = false;
    }
    bool fast_ok = true;
    uint8_t bits_a[16],bits_b[16],bits_ref[16];
    for(int i=0;i<16;++i) bits_a[i]=static_cast<uint8_t>(i*37+17);
    for(int step=0;step<20;++step) {
        vl::lifePackedStep(bits_a,bits_ref,32,4);
        if(!vl::lifeBitsStep(bits_a,bits_b,32,4) || memcmp(bits_ref,bits_b,16)) fast_ok=false;
        memcpy(bits_a,bits_b,16);
    }
    if(g_tile_count<2) fast_ok=false;
    uint8_t feedback_input[64],feedback_ref[64],feedback_fast[64];
    for(int i=0;i<64;++i) feedback_input[i]=static_cast<uint8_t>(i*73+17);
    for(int step=0;step<20;++step) {
        vl::feedbackStep(feedback_input,feedback_ref,8,8,step*7919U);
        vl::feedbackFastStep(feedback_input,feedback_fast,8,8,step*7919U);
        if(memcmp(feedback_ref,feedback_fast,64)) fast_ok=false;
        memcpy(feedback_input,feedback_ref,64);
    }
    for (vl::Scene scene : {vl::Scene::Plasma,vl::Scene::Interference,vl::Scene::Cellular,vl::Scene::Feedback}) {
        if(g_tile_count<2) break;
        vl::DemoState state{};
        if(!vl::allocateDemoState(&state,scene)) { fast_ok=false; break; }
        for(int y : {0,112,224}) {
            vl::renderRgb565(g_tiles[0],0,y,320,16,scene,&state,17);
            vl::renderFast(g_tiles[1],0,y,320,16,scene,&state,17,false);
            if(memcmp(g_tiles[0],g_tiles[1],10240)) fast_ok=false;
            vl::renderFast(g_tiles[1],0,y,320,16,scene,&state,17,true);
            for(int i=0;i<5120;++i) if(g_tiles[0][i] != static_cast<uint16_t>((g_tiles[1][i]>>8)|(g_tiles[1][i]<<8))) fast_ok=false;
        }
        vl::releaseDemoState(&state);
    }
    Serial.printf("FAST_EQUIVALENCE,pass=%u\n",fast_ok);
    const bool heap_ok = heap_caps_check_integrity_all(true);
    Serial.printf("SELFTEST,life_equivalent=%u,osc_max_lsb=%d,osc_ok=%u,lcd_readback=%u,heap_ok=%u\n",
                  life_ok, max_error, max_error <= 4, readback_ok, heap_ok);
    Serial.printf("SELFTEST_RESULT,%s\n", life_ok && max_error <= 4 && readback_ok && heap_ok && fast_ok ? "PASS" : "FAIL");
    Serial.println("END,SELFTEST");
}

void runPipelineCheck() {
    Serial.println("BEGIN,VERIFY");
    const int previous_mode=g_mode;
    const int previous_rows=g_rows;
    bool all_ok=true;
    for(vl::Scene scene : {vl::Scene::Plasma,vl::Scene::Interference,vl::Scene::Cellular,vl::Scene::Feedback}) {
        uint32_t hashes[8];
        bool scene_ok=true;
        for(int variant=0;variant<2;++variant) {
            configureMode(variant ? 5 : 2);
            g_rows=previous_rows;
            vl::DemoState state{};
            if(!vl::allocateDemoState(&state,scene)) { Serial.println("ERROR,VERIFY,allocation"); all_ok=false; scene_ok=false; break; }
            vl::resetDemoState(&state,0x51a7e123U);
            for(int frame=0;frame<8;++frame) {
                renderFrame(scene,true,&state,frame,g_tiles);
                const uint32_t fingerprint=vl::checksum32(g_tiles[((kHeight-g_rows)/g_rows)&1],kWidth*g_rows*2);
                if(!variant) hashes[frame]=fingerprint;
                else if(hashes[frame]!=fingerprint) scene_ok=false;
                Serial.printf("VERIFY_HASH,%s,mode=%d,frame=%d,last_tile=%08lx\n",vl::sceneName(scene),g_mode,frame,fingerprint);
                delay(1);
            }
            vl::releaseDemoState(&state);
        }
        all_ok=all_ok && scene_ok;
        Serial.printf("VERIFY_SCENE,%s,frames=8,match=%u\n",vl::sceneName(scene),scene_ok);
    }
    configureMode(previous_mode);
    g_rows=previous_rows;
    printMode();
    Serial.printf("VERIFY_RESULT,%s\n",all_ok ? "PASS" : "FAIL");
    Serial.println("END,VERIFY");
}

// MODE3 splits only the optimized wire producer across disjoint half-tiles.
// The other variants keep the worker parked. All draw identical logical pixels.
void generateCompositeTile(uint16_t *tile,int y,int rows,vl::CompositeScene scene,uint32_t frame,int variant) {
    if(!variant) vl::renderCompositeReference(tile,0,y,kWidth,rows,scene,frame);
    else if(variant==2 && g_mode==3 && g_render_worker) {
        g_render_job={tile+kWidth*(rows/2),y+rows/2,rows/2,vl::Scene::Plasma,nullptr,frame,true,true,scene};
        xTaskNotifyGive(g_render_worker);
        vl::renderCompositeFast(tile,0,y,kWidth,rows/2,scene,frame,true);
        ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
    } else vl::renderCompositeFast(tile,0,y,kWidth,rows,scene,frame,variant==2);
}

FrameTimes renderCompositeFrame(vl::CompositeScene scene, int variant, bool pipeline, uint32_t frame) {
    FrameTimes out;
    const int64_t begin=esp_timer_get_time();
    bool pending=false;
    lcd.startWrite();
    for(int y=0;y<kHeight;y+=g_rows) {
        uint16_t *tile=g_tiles[(y/g_rows)&1];
        int64_t stamp=esp_timer_get_time();
        generateCompositeTile(tile,y,g_rows,scene,frame,variant);
        out.compute_us+=static_cast<uint32_t>(esp_timer_get_time()-stamp);
        if(pending) {
            stamp=esp_timer_get_time(); lcd.waitDMA();
            out.submit_wait_us+=static_cast<uint32_t>(esp_timer_get_time()-stamp);
        }
        stamp=esp_timer_get_time();
        if(variant==2) lcd.pushImageDMA(0,y,kWidth,g_rows,tile);
        else lcd.pushImageDMA(0,y,kWidth,g_rows,tile);
        out.submit_wait_us+=static_cast<uint32_t>(esp_timer_get_time()-stamp);
        pending=true;
        if(!pipeline) {
            stamp=esp_timer_get_time(); lcd.waitDMA();
            out.submit_wait_us+=static_cast<uint32_t>(esp_timer_get_time()-stamp);
            pending=false;
        }
    }
    if(pending) {
        const int64_t stamp=esp_timer_get_time(); lcd.waitDMA();
        out.submit_wait_us+=static_cast<uint32_t>(esp_timer_get_time()-stamp);
    }
    lcd.endWrite();
    const int64_t end=esp_timer_get_time();
    out.total_us=static_cast<uint32_t>(end-begin);
    static int64_t previous=0;
    out.present_us=previous ? static_cast<uint32_t>(end-previous) : 0;
    previous=end;
    return out;
}

void runCompositeCheck() {
    Serial.println("BEGIN,COMPCHECK");
    Serial.printf("COMPCHECK_CONFIG,mode=%d,dual_wire=%u\n",g_mode,g_mode==3 && g_render_worker);
    bool okay=true;
    uint32_t checked=0;
    for(int scene=0;scene<kCompositeSceneCount;++scene) for(uint32_t frame : {0U,1U,17U,255U,65535U}) {
        for(int y=0;y<kHeight;y+=kTileRows) {
            const auto s=static_cast<vl::CompositeScene>(scene);
            vl::renderCompositeReference(g_tiles[0],0,y,kWidth,kTileRows,s,frame);
            vl::renderCompositeFast(g_tiles[1],0,y,kWidth,kTileRows,s,frame,false);
            if(memcmp(g_tiles[0],g_tiles[1],kTilePixels*2)) okay=false;
            generateCompositeTile(g_tiles[1],y,kTileRows,s,frame,2);
            for(size_t i=0;i<kTilePixels;++i)
                if(g_tiles[0][i]!=static_cast<uint16_t>((g_tiles[1][i]>>8)|(g_tiles[1][i]<<8))) okay=false;
            checked+=kTilePixels; delay(1);
        }
    }
    Serial.printf("COMPCHECK_RESULT,%s,pixels=%lu,scope=full_logical_frames_before_dma\n",okay ? "PASS" : "FAIL",static_cast<unsigned long>(checked));
    Serial.println("END,COMPCHECK");
}

void runCompositeKernels() {
    Serial.println("BEGIN,COMPKERNELS");
    uint32_t samples[kKernelSamples];
    for(int scene=0;scene<kCompositeSceneCount;++scene) for(int size=0;size<2;++size) for(int method=0;method<2;++method) for(int rep=0;rep<3;++rep) {
        const auto s=static_cast<vl::CompositeScene>(scene);
        const int rows=size ? 16 : 8;
        auto draw=[&](uint32_t frame) {
            if(method) vl::renderCompositeFast(g_tiles[0],0,112,kWidth,rows,s,frame,false);
            else vl::renderCompositeReference(g_tiles[0],0,112,kWidth,rows,s,frame);
        };
        for(int w=0;w<3;++w) draw(w);
        for(int i=0;i<kKernelSamples;++i) {
            const int64_t begin=esp_timer_get_time(); draw(i+rep*17);
            samples[i]=static_cast<uint32_t>(esp_timer_get_time()-begin); delay(1);
        }
        printRaw("CKR",vl::compositeName(s),size,method,rep,samples,kKernelSamples);
        Serial.printf("COMP_KERNEL_HASH,%s,%d,%d,%d,%08lx\n",vl::compositeName(s),size,method,rep,
                      static_cast<unsigned long>(vl::checksum32(g_tiles[0],kWidth*rows*2)));
    }
    Serial.println("END,COMPKERNELS");
}

void runCompositeBlend() {
    Serial.println("BEGIN,COMPBLEND");
    uint16_t *a=static_cast<uint16_t *>(heap_caps_malloc(kTilePixels*2,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
    uint16_t *b=static_cast<uint16_t *>(heap_caps_malloc(kTilePixels*2,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
    uint8_t *alpha=static_cast<uint8_t *>(heap_caps_malloc(kTilePixels,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
    uint8_t *source8=static_cast<uint8_t *>(heap_caps_malloc(kTilePixels,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
    if(!a || !b || !alpha || !source8) {
        heap_caps_free(a); heap_caps_free(b); heap_caps_free(alpha); heap_caps_free(source8);
        Serial.println("ERROR,COMPBLEND,allocation"); Serial.println("END,COMPBLEND"); return;
    }
    for(size_t i=0;i<kTilePixels;++i) {
        a[i]=static_cast<uint16_t>(i*7919U+17U); b[i]=static_cast<uint16_t>(i*4153U+12345U);
        alpha[i]=static_cast<uint8_t>(i%17);
        source8[i]=static_cast<uint8_t>(i*73U+17U);
    }
    const char *names[]={"constant-scalar","constant-packed","mask-scalar","mask-packed","a1-scalar","a1-packed","2222-scalar","2222-packed","2222-four-scalar","2222-four-packed","2222-invert-scalar","2222-invert-packed"};
    uint32_t samples[kKernelSamples];
    for(int size=0;size<2;++size) for(size_t kernel=0;kernel<sizeof(names)/sizeof(names[0]);++kernel) for(int rep=0;rep<3;++rep) {
        const size_t pixels=kWidth*(size ? 16 : 8);
        auto blend=[&]() {
            if(kernel==0) vl::blend565(a,b,g_tiles[0],pixels,7);
            else if(kernel==1) vl::blendPacked565(a,b,g_tiles[0],pixels,7);
            else if(kernel==2) vl::blendAlpha565Reference(a,b,g_tiles[0],alpha,pixels);
            else if(kernel==3) vl::blendAlpha565Fast(a,b,g_tiles[0],alpha,pixels);
            else if(kernel==4) vl::composite1555Reference(a,b,g_tiles[0],pixels);
            else if(kernel==5) vl::composite1555Fast(a,b,g_tiles[0],pixels);
            else if(kernel==6) vl::composite2222Reference(a,source8,g_tiles[0],pixels);
            else if(kernel==7) vl::composite2222Fast(a,source8,g_tiles[0],pixels);
            else if(kernel==8) vl::composite2222FourReference(a,source8,g_tiles[0],pixels);
            else if(kernel==9) vl::composite2222FourFast(a,source8,g_tiles[0],pixels);
            else if(kernel==10) vl::composite2222InvertReference(a,source8,g_tiles[0],pixels);
            else vl::composite2222InvertFast(a,source8,g_tiles[0],pixels);
        };
        for(int warm=0;warm<3;++warm) blend();
        for(int i=0;i<kKernelSamples;++i) {
            const int64_t begin=esp_timer_get_time(); blend();
            samples[i]=static_cast<uint32_t>(esp_timer_get_time()-begin); delay(1);
        }
        printRaw("CBR",names[kernel],size,0,rep,samples,kKernelSamples);
        Serial.printf("COMP_BLEND_HASH,%s,%d,%d,%08lx\n",names[kernel],size,rep,static_cast<unsigned long>(vl::checksum32(g_tiles[0],pixels*2)));
    }
    heap_caps_free(a); heap_caps_free(b); heap_caps_free(alpha); heap_caps_free(source8);
    Serial.println("END,COMPBLEND");
}

void runCompositeSweep() {
    Serial.println("BEGIN,COMPOSITE");
    Serial.printf("COMP_CONTEXT,width=320,height=240,bytes=153600,scenes=%d,rows=%d,mode=%d,worker_stack_bytes=%u,variants=scalar_native:packed_native:packed_wire,foreground_core=%d,worker_policy=%s,samples=40,repetitions=3,warmups=3\n",kCompositeSceneCount,g_rows,g_mode,g_render_worker ? 3072U : 0U,xPortGetCoreID(),g_mode==3 ? "split-wire" : "parked");
    uint32_t total[kFrameSamples],compute[kFrameSamples],wait[kFrameSamples],interval[kFrameSamples];
    for(int scene=0;scene<kCompositeSceneCount;++scene) for(int variant=0;variant<3;++variant) for(int strategy=0;strategy<2;++strategy) for(int rep=0;rep<3;++rep) {
        const auto s=static_cast<vl::CompositeScene>(scene);
        for(int warm=0;warm<3;++warm) { renderCompositeFrame(s,variant,strategy,warm); delay(1); }
        for(int i=0;i<kFrameSamples;++i) {
            const FrameTimes t=renderCompositeFrame(s,variant,strategy,i+rep*17);
            total[i]=t.total_us; compute[i]=t.compute_us; wait[i]=t.submit_wait_us; interval[i]=t.present_us;
            delay(1);
        }
        uint16_t *last=g_tiles[((kHeight-g_rows)/g_rows)&1];
        // Normalize wire bytes only after DMA drain and outside measured windows.
        if(variant==2) for(int i=0;i<kWidth*g_rows;++i) last[i]=static_cast<uint16_t>((last[i]>>8)|(last[i]<<8));
        Serial.printf("COMP_FRAME_HASH,%s,%d,%d,%d,%08lx\n",vl::compositeName(s),variant,strategy,rep,
                      static_cast<unsigned long>(vl::checksum32(last,kWidth*g_rows*2)));
        printRaw("CFR",vl::compositeName(s),variant,strategy,rep,total,kFrameSamples);
        printRaw("CFC",vl::compositeName(s),variant,strategy,rep,compute,kFrameSamples);
        printRaw("CFW",vl::compositeName(s),variant,strategy,rep,wait,kFrameSamples);
        printRaw("CFI",vl::compositeName(s),variant,strategy,rep,interval,kFrameSamples);
    }
    Serial.printf("COMP_WORKER,stack_free_bytes=%lu\n",g_render_worker ? static_cast<unsigned long>(uxTaskGetStackHighWaterMark(g_render_worker)) : 0UL);
    Serial.println("END,COMPOSITE");
}

void runCompositeStress(uint32_t seconds) {
    if(!seconds) seconds=420;
    seconds=std::min(seconds,7200U);
    Serial.printf("BEGIN,COMPSTRESS,seconds=%lu,rows=%d,variant=packed_wire\n",static_cast<unsigned long>(seconds),g_rows);
    const int64_t start=esp_timer_get_time();
    int64_t report=start;
    uint32_t frames=0,counts[kCompositeSceneCount]={};
    bool stopped=false;
    while(static_cast<uint64_t>(esp_timer_get_time()-start)<static_cast<uint64_t>(seconds)*1000000ULL && !stopped) {
        const int scene=static_cast<int>(((esp_timer_get_time()-start)/60000000)%kCompositeSceneCount);
        renderCompositeFrame(static_cast<vl::CompositeScene>(scene),2,true,frames++); ++counts[scene]; delay(1);
        if(Serial.available()) { String command=Serial.readStringUntil('\n'); command.trim(); stopped=command.equalsIgnoreCase("STOP"); }
        const int64_t now=esp_timer_get_time();
        if(now-report>=60000000LL) {
            Serial.printf("COMPSTRESS,elapsed_ms=%lu,frames=%lu,free=%lu,largest=%lu,scene=%s\n",
                          static_cast<unsigned long>((now-start)/1000),static_cast<unsigned long>(frames),
                          static_cast<unsigned long>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
                          static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
                          vl::compositeName(static_cast<vl::CompositeScene>(scene)));
            report=now;
        }
    }
    Serial.printf("COMPSTRESS_END,elapsed_us=%llu,frames=%lu,stopped=%u,heap_ok=%u\n",static_cast<unsigned long long>(esp_timer_get_time()-start),
                  static_cast<unsigned long>(frames),stopped,heap_caps_check_integrity_all(true));
    for(int scene=0;scene<kCompositeSceneCount;++scene) Serial.printf("COMPSTRESS_SCENE,%s,frames=%lu\n",vl::compositeName(static_cast<vl::CompositeScene>(scene)),static_cast<unsigned long>(counts[scene]));
    Serial.println("END,COMPSTRESS");
}

void logMaskMemory(const char *stage,int layers,size_t payload) {
    Serial.printf("MASK_MEMORY,stage=%s,layers=%d,plane_bytes=%u,payload_bytes=%lu,free=%lu,largest=%lu\n",
                  stage,layers,static_cast<unsigned>(vl::kMaskFrameBytes),static_cast<unsigned long>(payload),
                  static_cast<unsigned long>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
                  static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)));
}
void releaseMaskPlanes() {
    const int old=g_mask_layers;
    for(int i=0;i<vl::kMaskMaxLayers;++i) {
        if(g_mask_planes[i]) heap_caps_free(g_mask_planes[i]);
        g_mask_planes[i]=nullptr; g_mask_read[i]=nullptr;
    }
    g_mask_layers=0;
    if(old) logMaskMemory("released",old,0);
}
bool allocateMaskPlanes(int layers) {
    releaseMaskPlanes();
    if(layers!=1 && layers!=2 && layers!=4 && layers!=8) return false;
    g_mask_layers=layers;
    for(int i=0;i<layers;++i) {
        g_mask_planes[i]=static_cast<uint8_t *>(heap_caps_malloc(vl::kMaskFrameBytes,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
        if(!g_mask_planes[i]) { releaseMaskPlanes(); Serial.println("ERROR,MASK,allocation"); return false; }
        g_mask_read[i]=g_mask_planes[i];
    }
    logMaskMemory("allocated",layers,static_cast<size_t>(layers)*vl::kMaskFrameBytes);
    return true;
}
uint32_t maskPlanesHash(int layers) {
    uint32_t hash=2166136261U;
    for(int layer=0;layer<layers;++layer) for(size_t i=0;i<vl::kMaskFrameBytes;++i)
        hash=(hash^g_mask_planes[layer][i])*16777619U;
    return hash;
}
void generateMaskTile(uint16_t *tile,int y,int rows,uint32_t frame,int layers,bool fast,bool wire) {
    if(fast && wire && g_mode==3 && g_render_worker) {
        g_render_job={tile+kWidth*(rows/2),y+rows/2,rows/2,vl::Scene::Plasma,nullptr,frame,true,
                      false,vl::CompositeScene::DualField,true,layers};
        xTaskNotifyGive(g_render_worker);
        renderMaskTileDirect(tile,y,rows/2,frame,layers,true,true);
        ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
    } else renderMaskTileDirect(tile,y,rows,frame,layers,fast,wire);
}
struct MaskFrameTimes { FrameTimes frame; uint32_t fill_us=0; };
MaskFrameTimes renderMaskFrame(int layers,bool fast,bool pipeline,uint32_t frame) {
    MaskFrameTimes out;
    const int64_t begin=esp_timer_get_time();
    vl::fillMaskPlanes(g_mask_planes,layers,frame);
    out.fill_us=static_cast<uint32_t>(esp_timer_get_time()-begin);
    out.frame.compute_us=out.fill_us;
    lcd.startWrite();
    bool pending=false;
    for(int y=0;y<kHeight;y+=g_rows) {
        uint16_t *tile=g_tiles[(y/g_rows)&1];
        int64_t stamp=esp_timer_get_time();
        generateMaskTile(tile,y,g_rows,frame,layers,fast,true);
        out.frame.compute_us+=static_cast<uint32_t>(esp_timer_get_time()-stamp);
        if(pending) { stamp=esp_timer_get_time(); lcd.waitDMA();
            out.frame.submit_wait_us+=static_cast<uint32_t>(esp_timer_get_time()-stamp); }
        stamp=esp_timer_get_time();
        lcd.pushImageDMA(0,y,kWidth,g_rows,reinterpret_cast<const lgfx::swap565_t *>(tile));
        out.frame.submit_wait_us+=static_cast<uint32_t>(esp_timer_get_time()-stamp);
        pending=true;
        if(!pipeline) { stamp=esp_timer_get_time(); lcd.waitDMA();
            out.frame.submit_wait_us+=static_cast<uint32_t>(esp_timer_get_time()-stamp); pending=false; }
    }
    if(pending) { const int64_t stamp=esp_timer_get_time(); lcd.waitDMA();
        out.frame.submit_wait_us+=static_cast<uint32_t>(esp_timer_get_time()-stamp); }
    lcd.endWrite();
    const int64_t end=esp_timer_get_time();
    out.frame.total_us=static_cast<uint32_t>(end-begin);
    static int64_t previous=0;
    out.frame.present_us=previous ? static_cast<uint32_t>(end-previous) : 0;
    previous=end;
    return out;
}
void runMaskCheck() {
    Serial.println("BEGIN,MASKCHECK");
    Serial.printf("MASKCHECK_CONFIG,mode=%d,dual_wire=%u,rows=%d\n",g_mode,g_mode==3 && g_render_worker,g_rows);
    bool okay=true; uint32_t checked=0;
    for(int layers:kMaskLayerCounts) {
        if(!allocateMaskPlanes(layers)) { Serial.println("END,MASKCHECK"); return; }
        for(uint32_t frame:{0U,1U,17U,255U,65535U}) {
            vl::fillMaskPlanes(g_mask_planes,layers,frame);
            for(int y=0;y<kHeight;y+=g_rows) {
                renderMaskTileDirect(g_tiles[0],y,g_rows,frame,layers,false,false);
                renderMaskTileDirect(g_tiles[1],y,g_rows,frame,layers,true,false);
                if(memcmp(g_tiles[0],g_tiles[1],kWidth*g_rows*2)) okay=false;
                generateMaskTile(g_tiles[1],y,g_rows,frame,layers,true,true);
                for(int i=0;i<kWidth*g_rows;++i)
                    if(g_tiles[0][i]!=static_cast<uint16_t>((g_tiles[1][i]>>8)|(g_tiles[1][i]<<8))) okay=false;
                checked+=kWidth*g_rows; delay(1);
            }
        }
        releaseMaskPlanes();
    }
    Serial.printf("MASKCHECK_RESULT,%s,pixels=%lu,scope=full_logical_frames_before_dma\n",okay ? "PASS" : "FAIL",static_cast<unsigned long>(checked));
    Serial.println("END,MASKCHECK");
}

void runMaskKernels() {
    Serial.println("BEGIN,MASKKERNELS");
    Serial.println("MASK_KERNEL_CONTEXT,tile_x=0,tile_y=112,sizes=8:16,mask_frame_bytes=9600,generation=full_planes,apply=precomputed_base_and_planes,samples=256,repetitions=3,warmups=3");
    uint32_t samples[kKernelSamples];
    for(int layers:kMaskLayerCounts) {
        if(!allocateMaskPlanes(layers)) { Serial.println("END,MASKKERNELS"); return; }
        for(int rep=0;rep<kKernelReps;++rep) {
            for(int warm=0;warm<3;++warm) vl::fillMaskPlanes(g_mask_planes,layers,warm);
            for(int i=0;i<kKernelSamples;++i) {
                const int64_t start=esp_timer_get_time();
                vl::fillMaskPlanes(g_mask_planes,layers,i+rep*17);
                samples[i]=static_cast<uint32_t>(esp_timer_get_time()-start); delay(1);
            }
            printRaw("MGR","mask-fill",layers,0,rep,samples,kKernelSamples);
            Serial.printf("MASK_GEN_HASH,mask-fill,%d,0,%d,%08lx\n",layers,rep,static_cast<unsigned long>(maskPlanesHash(layers)));
        }
        for(int size=0;size<2;++size) for(int method=0;method<2;++method) for(int rep=0;rep<kKernelReps;++rep) {
            const int rows=size ? 16 : 8; const size_t pixels=kWidth*rows;
            vl::fillMaskPlanes(g_mask_planes,layers,17U+rep);
            vl::renderFast(g_tiles[1],0,112,kWidth,rows,vl::Scene::Plasma,nullptr,17U+rep,false);
            auto apply=[&]() {
                if(method) vl::applyMaskPlanesFast(g_tiles[1],g_tiles[0],g_mask_read,112U*kWidth,pixels,layers);
                else vl::applyMaskPlanesReference(g_tiles[1],g_tiles[0],g_mask_read,112U*kWidth,pixels,layers);
            };
            for(int warm=0;warm<3;++warm) apply();
            for(int i=0;i<kKernelSamples;++i) {
                const int64_t start=esp_timer_get_time(); apply();
                samples[i]=static_cast<uint32_t>(esp_timer_get_time()-start); delay(1);
            }
            const char *name=method ? "mask-fast" : "mask-reference";
            printRaw("MKR",name,layers,size,rep,samples,kKernelSamples);
            Serial.printf("MASK_KERNEL_HASH,%s,%d,%d,%d,%08lx\n",name,layers,size,rep,
                          static_cast<unsigned long>(vl::checksum32(g_tiles[0],pixels*2)));
        }
        releaseMaskPlanes();
    }
    Serial.println("END,MASKKERNELS");
}
void runMaskFrames() {
    Serial.println("BEGIN,MASKFRAMES");
    Serial.printf("MASK_CONTEXT,width=320,height=240,bytes=153600,mask_frame_bytes=9600,layer_counts=1:2:4:8,rows=%d,mode=%d,worker_stack_bytes=%u,worker_policy=%s,foreground_core=%d,methods=reference_wire:fast_wire,fill=included,samples=40,repetitions=3,warmups=3\n",
                  g_rows,g_mode,g_render_worker ? 3072U : 0U,g_mode==3 ? "split-fastwire" : "parked",xPortGetCoreID());
    uint32_t total[kFrameSamples],compute[kFrameSamples],fill[kFrameSamples],wait[kFrameSamples],interval[kFrameSamples];
    for(int layers:kMaskLayerCounts) {
        if(!allocateMaskPlanes(layers)) { Serial.println("END,MASKFRAMES"); return; }
        for(int method=0;method<2;++method) for(int strategy=0;strategy<2;++strategy) for(int rep=0;rep<kKernelReps;++rep) {
            for(int warm=0;warm<3;++warm) { renderMaskFrame(layers,method,strategy,warm); delay(1); }
            for(int i=0;i<kFrameSamples;++i) {
                const MaskFrameTimes t=renderMaskFrame(layers,method,strategy,i+rep*17);
                total[i]=t.frame.total_us; compute[i]=t.frame.compute_us; fill[i]=t.fill_us;
                wait[i]=t.frame.submit_wait_us; interval[i]=t.frame.present_us; delay(1);
            }
            uint16_t *last=g_tiles[((kHeight-g_rows)/g_rows)&1];
            for(int i=0;i<kWidth*g_rows;++i) last[i]=static_cast<uint16_t>((last[i]>>8)|(last[i]<<8));
            const char *name=method ? "mask-fast" : "mask-reference";
            Serial.printf("MASK_FRAME_HASH,%s,%d,%d,%d,%08lx\n",name,layers,strategy,rep,
                          static_cast<unsigned long>(vl::checksum32(last,kWidth*g_rows*2)));
            printRaw("MFR",name,layers,strategy,rep,total,kFrameSamples);
            printRaw("MFC",name,layers,strategy,rep,compute,kFrameSamples);
            printRaw("MFU",name,layers,strategy,rep,fill,kFrameSamples);
            printRaw("MFW",name,layers,strategy,rep,wait,kFrameSamples);
            printRaw("MFI",name,layers,strategy,rep,interval,kFrameSamples);
        }
        releaseMaskPlanes();
    }
    Serial.printf("MASK_WORKER,stack_free_bytes=%lu\n",g_render_worker ? static_cast<unsigned long>(uxTaskGetStackHighWaterMark(g_render_worker)) : 0UL);
    Serial.println("END,MASKFRAMES");
}
void runMaskStress(uint32_t seconds) {
    if(!seconds) seconds=240;
    seconds=std::min(seconds,7200U);
    Serial.printf("BEGIN,MASKSTRESS,seconds=%lu,rows=%d,method=fast_wire\n",static_cast<unsigned long>(seconds),g_rows);
    const int64_t start=esp_timer_get_time(); int64_t report=start;
    uint32_t frames=0,counts[4]={}; bool stopped=false;
    while(static_cast<uint64_t>(esp_timer_get_time()-start)<static_cast<uint64_t>(seconds)*1000000ULL && !stopped) {
        const int index=static_cast<int>(((esp_timer_get_time()-start)/60000000)%4);
        const int layers=kMaskLayerCounts[index];
        if(g_mask_layers!=layers && !allocateMaskPlanes(layers)) { Serial.println("END,MASKSTRESS"); return; }
        renderMaskFrame(layers,true,true,frames++); ++counts[index]; delay(1);
        if(Serial.available()) { String command=Serial.readStringUntil('\n'); command.trim(); stopped=command.equalsIgnoreCase("STOP"); }
        const int64_t now=esp_timer_get_time();
        if(now-report>=60000000LL) {
            Serial.printf("MASKSTRESS,elapsed_ms=%lu,frames=%lu,layers=%d,free=%lu,largest=%lu\n",
                          static_cast<unsigned long>((now-start)/1000),static_cast<unsigned long>(frames),layers,
                          static_cast<unsigned long>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
                          static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)));
            report=now;
        }
    }
    releaseMaskPlanes();
    Serial.printf("MASKSTRESS_END,elapsed_us=%llu,frames=%lu,stopped=%u,heap_ok=%u\n",
                  static_cast<unsigned long long>(esp_timer_get_time()-start),static_cast<unsigned long>(frames),stopped,heap_caps_check_integrity_all(true));
    for(int i=0;i<4;++i) Serial.printf("MASKSTRESS_LAYER,layers=%d,frames=%lu\n",kMaskLayerCounts[i],static_cast<unsigned long>(counts[i]));
    Serial.println("END,MASKSTRESS");
}


#ifdef VLAB_OILSLICK
bool ensureOilPlanes(int layers) {
    if (!(layers == 1 || layers == 2 || layers == 4)) return false;
    if (g_mask_layers == layers) return true;
    g_oil_mask_frame=UINT32_MAX;
    return allocateMaskPlanes(layers);
}
void renderOilTile(uint16_t *dst, int y, int rows, uint32_t frame, int layers, bool wire) {
    vl::renderOilBase(dst, 0, y, kWidth, rows, frame);
    vl::applyOilPlanes(dst, g_mask_read, static_cast<size_t>(y) * kWidth,
                       static_cast<size_t>(rows) * kWidth, layers);
    if (wire) for (int i=0;i<rows*kWidth;++i)
        dst[i]=static_cast<uint16_t>((dst[i]>>8)|(dst[i]<<8));
}
struct OilFrameTimes {
    uint32_t base_us=0, mask_us=0, apply_us=0, lcd_wait_us=0, total_us=0;
};
OilFrameTimes renderOilFrame(int layers, uint32_t frame, bool regenerate=true) {
    OilFrameTimes out;
    const int64_t begin=esp_timer_get_time();
    if (regenerate || g_oil_mask_frame==UINT32_MAX) {
        const int64_t t=esp_timer_get_time();
        vl::fillOilPlanes(g_mask_planes,layers,frame);
        out.mask_us=static_cast<uint32_t>(esp_timer_get_time()-t);
        g_oil_mask_frame=frame;
    }
    lcd.startWrite();
    bool pending=false;
    for(int y=0;y<kHeight;y+=g_rows) {
        uint16_t *tile=g_tiles[(y/g_rows)&1];
        int64_t t=esp_timer_get_time();
        vl::renderOilBase(tile,0,y,kWidth,g_rows,frame);
        out.base_us+=static_cast<uint32_t>(esp_timer_get_time()-t);
        t=esp_timer_get_time();
        vl::applyOilPlanes(tile,g_mask_read,static_cast<size_t>(y)*kWidth,
                           static_cast<size_t>(g_rows)*kWidth,layers);
        out.apply_us+=static_cast<uint32_t>(esp_timer_get_time()-t);
        if(pending) { t=esp_timer_get_time(); lcd.waitDMA();
            out.lcd_wait_us+=static_cast<uint32_t>(esp_timer_get_time()-t); }
        t=esp_timer_get_time();
        lcd.pushImageDMA(0,y,kWidth,g_rows,tile);
        out.lcd_wait_us+=static_cast<uint32_t>(esp_timer_get_time()-t);
        pending=true;
    }
    if(pending) { const int64_t t=esp_timer_get_time(); lcd.waitDMA();
        out.lcd_wait_us+=static_cast<uint32_t>(esp_timer_get_time()-t); }
    lcd.endWrite();
    out.total_us=static_cast<uint32_t>(esp_timer_get_time()-begin);
    return out;
}
uint16_t oilOracleOp(uint16_t p, int layer) {
    unsigned r=p>>11, g=(p>>5)&63U, b=p&31U;
    switch(layer) {
        case 0: return static_cast<uint16_t>((std::min(r+2U,31U)<<11) |
                    (std::min(g+10U,63U)<<5) | std::min(b+5U,31U));
        case 1: return static_cast<uint16_t>((b<<11) | ((r*2U)<<5) | (g/2U));
        case 2: return p^0x8010U;
        default: return static_cast<uint16_t>(((r*3U/4U)<<11) | ((g*3U/4U)<<5) | (b*3U/4U));
    }
}
void runOilCheck() {
    Serial.println("BEGIN,OILCHECK");
    Serial.printf("OILCHECK_CONTEXT,width=320,height=240,rows=%d,mode=%d,layers=1:2:4,phases=0:1:17:255,oracle=independent_pixel_ops\n",g_rows,g_mode);
    bool okay=true; uint32_t checked=0;
    for(int layers:{1,2,4}) {
        if(!ensureOilPlanes(layers)) { Serial.println("ERROR,OILCHECK,allocation"); Serial.println("END,OILCHECK"); return; }
        for(uint32_t frame:{0U,1U,17U,255U}) {
            vl::fillOilPlanes(g_mask_planes,layers,frame);
            uint32_t hash=2166136261U;
            // The reference generates base pixels individually and applies an independent
            // operator implementation; production generates and applies an entire tile.
            for(int y=0;y<kHeight;y+=g_rows) {
                for(int i=0;i<kWidth*g_rows;++i) {
                    uint16_t p;
                    vl::renderOilBase(&p,i%kWidth,y+i/kWidth,1,1,frame);
                    const size_t bit=static_cast<size_t>(y)*kWidth+i;
                    for(int l=0;l<layers;++l)
                        if((g_mask_read[l][bit>>3]>>(bit&7U))&1U) p=oilOracleOp(p,l);
                    g_tiles[0][i]=p;
                }
                renderOilTile(g_tiles[1],y,g_rows,frame,layers,false);
                if(memcmp(g_tiles[0],g_tiles[1],kWidth*g_rows*sizeof(uint16_t))) okay=false;
                for(int i=0;i<kWidth*g_rows;++i) {
                    const uint16_t p=g_tiles[1][i];
                    hash=(hash^(p&255U))*16777619U; hash=(hash^(p>>8))*16777619U;
                }
                checked+=kWidth*g_rows;
            }
            Serial.printf("OIL_CHECK_HASH,%d,%lu,%08lx\n",layers,(unsigned long)frame,(unsigned long)hash);
        }
        releaseMaskPlanes(); g_oil_mask_frame=UINT32_MAX;
    }
    const bool heap_ok=heap_caps_check_integrity_all(true);
    Serial.printf("OILCHECK_RESULT,%s,pixels=%lu,scope=independent_operator_oracle_and_tile_partitions,heap_ok=%u\n",
                  okay&&heap_ok?"PASS":"FAIL",(unsigned long)checked,heap_ok);
    Serial.println("END,OILCHECK");
}
void runOilFrames() {
    Serial.println("BEGIN,OILFRAMES");
    const uint32_t free_before=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    const uint32_t largest_before=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    Serial.printf("OIL_CONTEXT,width=320,height=240,plane_bytes=%u,layers=1:2:4,rows=%d,mode=%d,samples=%d,repetitions=%d,mask_policies=regenerated:persistent,timing=base|mask|apply|submit_wait|total|interval,warmups=3,interval_scope=completion_including_yield,worker=0,output=native_rgb565,strategy=pingpong\n",
                  (unsigned)vl::kOilPlaneBytes,g_rows,g_mode,kFrameSamples,kKernelReps);
    uint32_t total[kFrameSamples],basev[kFrameSamples],maskv[kFrameSamples],applyv[kFrameSamples],waitv[kFrameSamples],interval[kFrameSamples];
    for(int layers:{1,2,4}) {
        if(!ensureOilPlanes(layers)) { Serial.println("ERROR,OILFRAMES,allocation"); break; }
        for(int persistent=0;persistent<2;++persistent) for(int rep=0;rep<kKernelReps;++rep) {
            g_oil_mask_frame=UINT32_MAX;
            for(int warm=0;warm<3;++warm) renderOilFrame(layers,(uint32_t)warm,persistent==0);
            int64_t previous=esp_timer_get_time(); delay(1);
            for(int i=0;i<kFrameSamples;++i) {
                const OilFrameTimes t=renderOilFrame(layers,(uint32_t)(17+i+rep*43),persistent==0);
                const int64_t now=esp_timer_get_time(); interval[i]=static_cast<uint32_t>(now-previous); previous=now;
                total[i]=t.total_us;basev[i]=t.base_us;maskv[i]=t.mask_us;applyv[i]=t.apply_us;waitv[i]=t.lcd_wait_us;delay(1);
            }
            const char* policy=persistent?"persistent":"regenerated";
            printRaw("OFR",policy,layers,0,rep,total,kFrameSamples);
            printRaw("OFB",policy,layers,0,rep,basev,kFrameSamples);
            printRaw("OFM",policy,layers,0,rep,maskv,kFrameSamples);
            printRaw("OFA",policy,layers,0,rep,applyv,kFrameSamples);
            printRaw("OFW",policy,layers,0,rep,waitv,kFrameSamples);
            printRaw("OFI",policy,layers,0,rep,interval,kFrameSamples);
            const uint16_t *last=g_tiles[((kHeight/g_rows)-1)&1];
            uint32_t h=2166136261U;for(int i=0;i<g_rows*kWidth;++i){h=(h^(last[i]&255U))*16777619U;h=(h^(last[i]>>8))*16777619U;}
            Serial.printf("OIL_FRAME_HASH,%s,%d,0,%d,%08lx\n",policy,layers,rep,(unsigned long)h);
        }
    }
    releaseMaskPlanes(); g_oil_mask_frame=UINT32_MAX;
    Serial.printf("OIL_HEAP,integrity=%u,free=%lu,largest=%lu,min_free=%lu,free_before=%lu,largest_before=%lu\n",heap_caps_check_integrity_all(true),
                  (unsigned long)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
                  (unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
                  (unsigned long)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
                  (unsigned long)free_before,(unsigned long)largest_before);
    Serial.println("END,OILFRAMES");
}
void runOilStress(uint32_t seconds) {
    if(!seconds) seconds=240; seconds=std::min(seconds,7200U);
    Serial.printf("BEGIN,OILSTRESS,seconds=%lu,layers=4,mode=%d,rows=%d\n",static_cast<unsigned long>(seconds),g_mode,g_rows);
    const uint32_t before=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    const uint32_t before_largest=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    if(!ensureOilPlanes(4)) { Serial.println("ERROR,OILSTRESS,allocation"); Serial.println("END,OILSTRESS"); return; }
    const int64_t start=esp_timer_get_time(); uint32_t frames=0; bool stopped=false;
    while(static_cast<uint64_t>(esp_timer_get_time()-start)<static_cast<uint64_t>(seconds)*1000000ULL && !stopped) {
        renderOilFrame(4,frames++,true); delay(1);
        if(Serial.available()) { String command=Serial.readStringUntil('\n'); command.trim(); stopped=command.equalsIgnoreCase("STOP"); }
    }
    releaseMaskPlanes(); g_oil_mask_frame=UINT32_MAX;
    const uint32_t after=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    const uint32_t after_largest=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    const uint32_t min_free=heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    Serial.printf("OILSTRESS_END,frames=%lu,elapsed_us=%llu,stopped=%u,heap_before=%lu,heap_after=%lu,largest_before=%lu,largest_after=%lu,min_free=%lu,heap_ok=%u\n",
        static_cast<unsigned long>(frames),static_cast<unsigned long long>(esp_timer_get_time()-start),stopped,static_cast<unsigned long>(before),
        static_cast<unsigned long>(after),static_cast<unsigned long>(before_largest),
        static_cast<unsigned long>(after_largest),static_cast<unsigned long>(min_free),
        heap_caps_check_integrity_all(true));
    Serial.println("END,OILSTRESS");
}
struct FlowFrameTimes { uint32_t prepare_us=0,render_us=0,wait_us=0,total_us=0; };
FlowFrameTimes renderFlowFrame(unsigned preset, uint32_t tick) {
    FlowFrameTimes out;
    const int64_t start=esp_timer_get_time();
    vl::prepareOilFlow(tick,preset);
    out.prepare_us=static_cast<uint32_t>(esp_timer_get_time()-start);
    lcd.startWrite(); bool pending=false;
    for(int y=0;y<kHeight;y+=g_rows) {
        uint16_t *tile=g_tiles[(y/g_rows)&1];
        int64_t mark=esp_timer_get_time();
        vl::renderOilFlow(tile,0,y,kWidth,g_rows,tick,preset);
        out.render_us+=static_cast<uint32_t>(esp_timer_get_time()-mark);
        mark=esp_timer_get_time();
        if(pending) lcd.waitDMA();
        lcd.pushImageDMA(0,y,kWidth,g_rows,tile); pending=true;
        out.wait_us+=static_cast<uint32_t>(esp_timer_get_time()-mark);
    }
    const int64_t mark=esp_timer_get_time(); if(pending) lcd.waitDMA();
    out.wait_us+=static_cast<uint32_t>(esp_timer_get_time()-mark);
    lcd.endWrite(); out.total_us=static_cast<uint32_t>(esp_timer_get_time()-start);
    return out;
}
void runFlowCheck() {
    Serial.println("BEGIN,FLOWCHECK");
    for(unsigned preset=0;preset<3;++preset) {
        uint32_t hash=2166136261U;
        vl::prepareOilFlow(17,preset);
        for(int y=0;y<kHeight;y+=g_rows) {
            vl::renderOilFlow(g_tiles[0],0,y,kWidth,g_rows,17,preset);
            for(int i=0;i<kWidth*g_rows;++i) {
                const uint16_t p=g_tiles[0][i];
                hash=(hash^(p&255U))*16777619U; hash=(hash^(p>>8))*16777619U;
            }
        }
        Serial.printf("FLOW_CHECK_HASH,preset=%u,frame=17,rows=%d,fnv32=%08lx\n",preset,g_rows,(unsigned long)hash);
    }
    Serial.printf("FLOWCHECK_RESULT,%s,scope=hashes_require_native_comparison,state_bytes=%u\n",
                  heap_caps_check_integrity_all(true)?"PASS":"FAIL",(unsigned)vl::oilFlowStateBytes());
    Serial.println("END,FLOWCHECK");
}
void runFlowFrames() {
    Serial.println("BEGIN,FLOWFRAMES");
    Serial.printf("FLOW_CONTEXT,width=320,height=240,rows=%d,presets=0:1:2,worker=0,samples=40,repetitions=3,clock=30_ticks_per_second,warmups=3,interval_scope=completion_including_yield,output=native_rgb565,strategy=pingpong\n",g_rows);
    uint32_t total[40],prepare[40],render[40],wait[40],interval[40];
    for(unsigned preset=0;preset<3;++preset) for(int rep=0;rep<3;++rep) {
        for(uint32_t tick=0;tick<3;++tick) renderFlowFrame(preset,tick);
        int64_t previous=esp_timer_get_time(); delay(1);
        for(int i=0;i<40;++i) {
            const FlowFrameTimes t=renderFlowFrame(preset,17+i+43*rep);
            const int64_t now=esp_timer_get_time(); interval[i]=static_cast<uint32_t>(now-previous); previous=now;
            total[i]=t.total_us;prepare[i]=t.prepare_us;render[i]=t.render_us;wait[i]=t.wait_us;delay(1);
        }
        printRaw("FLR","flow",preset,g_rows,rep,total,40);
        printRaw("FLG","flow",preset,g_rows,rep,prepare,40);
        printRaw("FLA","flow",preset,g_rows,rep,render,40);
        printRaw("FLW","flow",preset,g_rows,rep,wait,40);
        printRaw("FLI","flow",preset,g_rows,rep,interval,40);
    }
    Serial.printf("FLOW_HEAP,integrity=%u,free=%lu,largest=%lu,state_bytes=%u\n",heap_caps_check_integrity_all(true),
                  (unsigned long)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
                  (unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),(unsigned)vl::oilFlowStateBytes());
    Serial.println("END,FLOWFRAMES");
}
#endif

#ifdef VLAB_MATERIALS
struct MaterialFrameTimes {
    uint32_t prepare_us=0, render_us=0, wait_us=0, total_us=0;
};

struct MaterialView {
    vl::MaterialViewport viewport;
    int rotation;
    const char* orientation;
    bool valid;
};

MaterialView selectMaterialView(unsigned effect, MaterialOrientation requested) {
    const bool supported = vl::materialFxSupportsPortrait(effect);
    if (requested == MaterialOrientation::Gallery && supported) {
        return {vl::materialPortraitViewport(), 0, "portrait", true};
    }
    if (requested == MaterialOrientation::Portrait && supported) {
        return {vl::materialPortraitViewport(), 0, "portrait", true};
    }
    if (requested == MaterialOrientation::PortraitFlipped && supported) {
        return {vl::materialPortraitViewport(), 2, "portrait-flipped", true};
    }
    if (requested == MaterialOrientation::Landscape ||
        (requested == MaterialOrientation::Gallery && !supported)) {
        return {vl::materialLandscapeViewport(), 5, "landscape", true};
    }
    return {vl::materialLandscapeViewport(), 5, "landscape", false};
}

// Material display transport. legacy: pushImageDMA of native rgb565 with
// setSwapBytes(true), so LovyanGFX converts each tile in chunks after waitDMA
// and blocks until the last chunk is queued. direct: the tile is byte-swapped
// in place before waitDMA (overlapping the previous DMA) and sent zero-copy as
// swap565. Both put identical bytes in LCD GRAM; the swap time is counted in
// the submit/wait (transport) bucket.
bool g_material_direct_xfer = false;

typedef uint32_t __attribute__((__may_alias__)) MaterialAliasWord;

inline void swapMaterialTile(uint16_t *tile, size_t pixels) {
    MaterialAliasWord *word = reinterpret_cast<MaterialAliasWord *>(tile);
    for (size_t i = 0; i < pixels / 2; ++i) {
        const uint32_t v = word[i];
        word[i] = ((v & 0x00ff00ffU) << 8) | ((v >> 8) & 0x00ff00ffU);
    }
}

MaterialFrameTimes renderMaterialFrame(unsigned effect, uint32_t tick,
                                       MaterialOrientation orientation = MaterialOrientation::Landscape,
                                       bool singleSteamPortrait = false,
                                       bool fullScreenVapourPortrait = false,
                                       bool noPanVapourPortrait = false) {
    MaterialView view = selectMaterialView(effect, orientation);
    if (!view.valid) view = selectMaterialView(effect, MaterialOrientation::Landscape);
    const int width = view.viewport.width;
    const int height = view.viewport.height;
    MaterialFrameTimes out;
    const int64_t begin=esp_timer_get_time();
    int64_t mark=begin;
    if(view.viewport.width==vl::kMaterialLandscapeWidth) {
        vl::prepareMaterialFx(tick,effect);
        out.prepare_us=static_cast<uint32_t>(esp_timer_get_time()-mark);
    } else if(effect==vl::kMaterialSmoke || effect==vl::kMaterialSteam) {
        const unsigned vapourEffect=effect==vl::kMaterialSmoke ? 0U : 1U;
        vl::prepareVapourFxPortrait(noPanVapourPortrait ? 0U : tick,vapourEffect);
        out.prepare_us=static_cast<uint32_t>(esp_timer_get_time()-mark);
    }
    setDisplayRotation(view.rotation);
    lcd.startWrite();
    bool pending=false;
    for(int y=0;y<height;y+=g_rows) {
        const int rows = std::min(g_rows, height - y);
        uint16_t *tile=g_tiles[(y/g_rows)&1];
        mark=esp_timer_get_time();
        if(fullScreenVapourPortrait && noPanVapourPortrait &&
           view.viewport.width==vl::kMaterialPortraitWidth &&
           (effect==vl::kMaterialSmoke || effect==vl::kMaterialSteam)) {
            vl::renderVapourFxPortraitFullscreenNoPan(tile,0,y,width,rows,tick,
                effect==vl::kMaterialSmoke ? 0U : 1U);
        } else if(fullScreenVapourPortrait && view.viewport.width==vl::kMaterialPortraitWidth &&
           (effect==vl::kMaterialSmoke || effect==vl::kMaterialSteam)) {
            vl::renderVapourFxPortraitFullscreen(tile,0,y,width,rows,tick,
                effect==vl::kMaterialSmoke ? 0U : 1U);
        } else if(singleSteamPortrait && effect==vl::kMaterialSteam &&
           view.viewport.width==vl::kMaterialPortraitWidth) {
            vl::renderSteamPortraitSingleStream(tile,0,y,width,rows,tick);
        } else {
            vl::renderMaterialFxViewport(tile,0,y,width,rows,tick,effect,view.viewport);
        }
        out.render_us+=static_cast<uint32_t>(esp_timer_get_time()-mark);
        if(g_material_direct_xfer) {
            mark=esp_timer_get_time();
            swapMaterialTile(tile,static_cast<size_t>(width)*rows);
            out.wait_us+=static_cast<uint32_t>(esp_timer_get_time()-mark);
        }
        if(pending) {
            mark=esp_timer_get_time(); lcd.waitDMA();
            out.wait_us+=static_cast<uint32_t>(esp_timer_get_time()-mark);
        }
        mark=esp_timer_get_time();
        if(g_material_direct_xfer)
            lcd.pushImageDMA(0,y,width,rows,reinterpret_cast<const lgfx::swap565_t *>(tile));
        else
            lcd.pushImageDMA(0,y,width,rows,tile);
        out.wait_us+=static_cast<uint32_t>(esp_timer_get_time()-mark);
        pending=true;
    }
    if(pending) {
        mark=esp_timer_get_time(); lcd.waitDMA();
        out.wait_us+=static_cast<uint32_t>(esp_timer_get_time()-mark);
    }
    lcd.endWrite();
    out.total_us=static_cast<uint32_t>(esp_timer_get_time()-begin);
    return out;
}

MaterialFrameTimes renderStandaloneVisualScene(StandaloneVisualScene scene,
                                               uint32_t tick,
                                               int16_t steeringQ8,
                                               uint32_t progressQ8,
                                               uint8_t hiddenEncounterMask,
                                               uint32_t shotAgeTicks) {
    MaterialFrameTimes out;
    if (scene == StandaloneVisualScene::None || !g_tiles[0] || !g_tiles[1]) return out;
    const int64_t begin = esp_timer_get_time();
    setDisplayRotation(5);
    lcd.startWrite();
    bool pending = false;
    for (int y = 0; y < kHeight; y += g_rows) {
        const int rows = std::min(g_rows, kHeight - y);
        uint16_t *tile = g_tiles[(y / g_rows) & 1];
        const int64_t renderStart = esp_timer_get_time();
        if (scene == StandaloneVisualScene::DeltaVWorld) {
            vl::TrenchFlightPose pose{};
            pose.steeringQ8 = steeringQ8;
            pose.progressQ8 = progressQ8;
            vl::renderTrenchFlight(tile, 0, y, kWidth, rows, tick, pose,
                                   hiddenEncounterMask);
            if (shotAgeTicks < 8U) {
                const int headY = 224 - static_cast<int>(shotAgeTicks) * 15;
                const uint16_t head = 0xffc0u;
                const uint16_t trail = 0xfd20u;
                for (int beamY = headY + 1; beamY <= headY + 6; ++beamY) {
                    if (beamY < y || beamY >= y + rows) continue;
                    const int beamX = 159 + (224 - beamY) / 28;
                    if (beamX >= 0 && beamX < kWidth) {
                        tile[(beamY - y) * kWidth + beamX] = trail;
                    }
                }
                if (headY >= y && headY < y + rows) {
                    const int center = 160 + (224 - headY) / 28;
                    for (int dx = -1; dx <= 1; ++dx) {
                        if (center + dx >= 0 && center + dx < kWidth)
                            tile[(headY - y) * kWidth + center + dx] = head;
                    }
                }
            }
        } else {
            vl::renderCockpitScene(tile, 0, y, kWidth, rows, tick);
        }
        out.render_us += static_cast<uint32_t>(esp_timer_get_time() - renderStart);
        if (pending) {
            const int64_t waitStart = esp_timer_get_time();
            lcd.waitDMA();
            out.wait_us += static_cast<uint32_t>(esp_timer_get_time() - waitStart);
        }
        const int64_t submitStart = esp_timer_get_time();
        lcd.pushImageDMA(0, y, kWidth, rows, tile);
        out.wait_us += static_cast<uint32_t>(esp_timer_get_time() - submitStart);
        pending = true;
    }
    if (pending) {
        const int64_t waitStart = esp_timer_get_time();
        lcd.waitDMA();
        out.wait_us += static_cast<uint32_t>(esp_timer_get_time() - waitStart);
    }
    lcd.endWrite();
    out.total_us = static_cast<uint32_t>(esp_timer_get_time() - begin);
    return out;
}

void runFlightFrames() {
    Serial.println("BEGIN,FLIGHTFRAMES");
    Serial.printf("FLIGHT_CONTEXT,width=320,height=240,rows=%d,mode=%d,scenes=deltav|cockpit,samples=%d,repetitions=%d,warmups=3,timing=total|raster|submit_wait|completion_interval,interval_includes_yield=1,output=native_rgb565,pipeline=pingpong,worker=0\n",
                  g_rows, g_mode, kFrameSamples, kKernelReps);
    uint32_t total[kFrameSamples], raster[kFrameSamples], wait[kFrameSamples],
             interval[kFrameSamples];
    const StandaloneVisualScene scenes[] = {StandaloneVisualScene::DeltaVWorld,
                                             StandaloneVisualScene::Cockpit};
    const char* const names[] = {"deltav", "cockpit"};
    const uint32_t freeBefore = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    const uint32_t largestBefore = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    for (size_t scene = 0; scene < 2; ++scene) {
        for (int rep = 0; rep < kKernelReps; ++rep) {
            for (int warm = 0; warm < 3; ++warm) {
                const uint32_t tick = static_cast<uint32_t>(warm + rep * 43);
                renderStandaloneVisualScene(scenes[scene], tick, 0, tick << 8,
                                            0, UINT32_MAX);
            }
            int64_t previous = esp_timer_get_time();
            delay(1);
            for (int i = 0; i < kFrameSamples; ++i) {
                const uint32_t tick = static_cast<uint32_t>(17 + i + rep * 43);
                const MaterialFrameTimes timing = renderStandaloneVisualScene(
                    scenes[scene], tick, 0, tick << 8, 0, UINT32_MAX);
                const int64_t now = esp_timer_get_time();
                interval[i] = static_cast<uint32_t>(now - previous);
                previous = now;
                total[i] = timing.total_us;
                raster[i] = timing.render_us;
                wait[i] = timing.wait_us;
                delay(1);
            }
            printRaw("DVT", names[scene], 0, 0, rep, total, kFrameSamples);
            printRaw("DVR", names[scene], 0, 0, rep, raster, kFrameSamples);
            printRaw("DVW", names[scene], 0, 0, rep, wait, kFrameSamples);
            printRaw("DVI", names[scene], 0, 0, rep, interval, kFrameSamples);
        }
    }
    const uint32_t freeAfter = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    const uint32_t largestAfter = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    Serial.printf("FLIGHT_HEAP,integrity=%u,free_before=%lu,free_after=%lu,largest_before=%lu,largest_after=%lu,min_free=%lu\n",
                  heap_caps_check_integrity_all(true),
                  static_cast<unsigned long>(freeBefore),
                  static_cast<unsigned long>(freeAfter),
                  static_cast<unsigned long>(largestBefore),
                  static_cast<unsigned long>(largestAfter),
                  static_cast<unsigned long>(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)));
    Serial.println("END,FLIGHTFRAMES");
}

uint32_t hashMaterialFrame(unsigned effect, uint32_t tick) {
    uint32_t hash=2166136261U;
    vl::prepareMaterialFx(tick,effect);
    for(int y=0;y<kHeight;y+=g_rows) {
        vl::renderMaterialFx(g_tiles[0],0,y,kWidth,g_rows,tick,effect);
        for(int i=0;i<kWidth*g_rows;++i) {
            const uint16_t p=g_tiles[0][i];
            hash=(hash^static_cast<uint8_t>(p))*16777619U;
            hash=(hash^static_cast<uint8_t>(p>>8))*16777619U;
        }
    }
    return hash;
}

uint32_t hashMaterialFrameView(unsigned effect, uint32_t tick,
                               MaterialOrientation orientation) {
    MaterialView view=selectMaterialView(effect,orientation);
    if(!view.valid) return 0;
    const int width=view.viewport.width;
    const int height=view.viewport.height;
    uint32_t hash=2166136261U;
    if(width==vl::kMaterialLandscapeWidth) vl::prepareMaterialFx(tick,effect);
    for(int y=0;y<height;y+=g_rows) {
        const int rows=std::min(g_rows,height-y);
        vl::renderMaterialFxViewport(g_tiles[0],0,y,width,rows,tick,effect,view.viewport);
        for(int i=0;i<width*rows;++i) {
            const uint16_t pixel=g_tiles[0][i];
            hash=(hash^static_cast<uint8_t>(pixel))*16777619U;
            hash=(hash^static_cast<uint8_t>(pixel>>8))*16777619U;
        }
    }
    return hash;
}

void runMaterialCheck() {
    Serial.println("BEGIN,MATERIALCHECK");
    Serial.printf("MATERIAL_CONTEXT,width=320,height=240,rows=%d,mode=%d,tick=17,format=rgb565,output=direct,scope=repeatability_and_full_frame_hash\n",g_rows,g_mode);
    bool okay=true;
    for(unsigned effect=0;effect<vl::kMaterialFxCount;++effect) {
        const uint32_t first=hashMaterialFrame(effect,17);
        const uint32_t replay=hashMaterialFrame(effect,17);
        const uint32_t next=hashMaterialFrame(effect,18);
        const bool stable=first==replay;
        const bool animated=first!=next;
        okay &= stable && animated && first!=0;
        Serial.printf("MATERIAL_HASH,%s,tick=17,fnv32=%08lx,replay=%08lx,next=%08lx,stable=%u,animated=%u\n",
                      vl::materialFxName(effect),static_cast<unsigned long>(first),
                      static_cast<unsigned long>(replay),static_cast<unsigned long>(next),stable,animated);
    }
    const bool heap_ok=heap_caps_check_integrity_all(true);
    Serial.printf("MATERIALCHECK_RESULT,%s,effects=%u,active_cache_payload_bytes=%lu,extended_workspace_bytes=%lu,heap_ok=%u\n",
                  okay&&heap_ok?"PASS":"FAIL",static_cast<unsigned>(vl::kMaterialFxCount),
                  static_cast<unsigned long>(vl::materialFxTotalStateBytes()),
                  static_cast<unsigned long>(vl::materialFxWorkspaceBytes()),heap_ok);
    Serial.println("END,MATERIALCHECK");
}

void runMaterialPortraitCheck() {
    Serial.println("BEGIN,MATERIALPORTRAITCHECK");
    Serial.printf("MATERIAL_PORTRAIT_CONTEXT,width=240,height=320,rows=%d,format=rgb565,output=direct,scenes=fire|smoke|steam,rotations=0|2,geometry=native_portrait\n",g_rows);
    bool okay=true;
    const unsigned effects[]={vl::kMaterialFire,vl::kMaterialSmoke,vl::kMaterialSteam};
    for(unsigned effect:effects) {
        const uint32_t first=hashMaterialFrameView(effect,17,MaterialOrientation::Portrait);
        const uint32_t replay=hashMaterialFrameView(effect,17,MaterialOrientation::Portrait);
        const uint32_t next=hashMaterialFrameView(effect,18,MaterialOrientation::Portrait);
        const uint32_t flipped=hashMaterialFrameView(effect,17,MaterialOrientation::PortraitFlipped);
        const bool stable=first==replay && first==flipped;
        const bool animated=first!=next;
        okay &= stable && animated && first!=0;
        Serial.printf("MATERIAL_PORTRAIT_HASH,%s,width=240,height=320,tick=17,rotation0=%08lx,rotation2=%08lx,replay=%08lx,next=%08lx,stable=%u,animated=%u\n",
                      vl::materialFxName(effect),static_cast<unsigned long>(first),
                      static_cast<unsigned long>(flipped),static_cast<unsigned long>(replay),
                      static_cast<unsigned long>(next),stable,animated);
    }
    const bool heap_ok=heap_caps_check_integrity_all(true);
    Serial.printf("MATERIALPORTRAITCHECK_RESULT,%s,scenes=3,heap_ok=%u\n",
                  okay&&heap_ok?"PASS":"FAIL",heap_ok);
    Serial.println("END,MATERIALPORTRAITCHECK");
}

void runMaterialFrames() {
    Serial.println("BEGIN,MATERIALFRAMES");
    const uint32_t free_before=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    const uint32_t largest_before=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    Serial.printf("MATERIAL_FRAMES_CONTEXT,width=320,height=240,rows=%d,mode=%d,effects=%u,samples=%d,repetitions=%d,warmups=3,timing=prepare|raster|submit_wait|total|completion_interval,interval_includes_yield=1,output=native_rgb565,pipeline=pingpong,worker=0,transfer=%s\n",
                  g_rows,g_mode,static_cast<unsigned>(vl::kMaterialFxCount),kFrameSamples,kKernelReps,
                  g_material_direct_xfer ? "direct" : "legacy");
    uint32_t total[kFrameSamples],prep[kFrameSamples],raster[kFrameSamples],wait[kFrameSamples],interval[kFrameSamples];
    for(unsigned effect=0;effect<vl::kMaterialFxCount;++effect) {
        for(int rep=0;rep<kKernelReps;++rep) {
            for(int warm=0;warm<3;++warm) renderMaterialFrame(effect,static_cast<uint32_t>(warm));
            int64_t previous=esp_timer_get_time(); delay(1);
            for(int i=0;i<kFrameSamples;++i) {
                const uint32_t tick=static_cast<uint32_t>(17+i+rep*43);
                const MaterialFrameTimes t=renderMaterialFrame(effect,tick);
                const int64_t now=esp_timer_get_time();
                interval[i]=static_cast<uint32_t>(now-previous); previous=now;
                total[i]=t.total_us; prep[i]=t.prepare_us; raster[i]=t.render_us; wait[i]=t.wait_us;
                delay(1);
            }
            const char* name=vl::materialFxName(effect);
            printRaw("MFT",name,0,0,rep,total,kFrameSamples);
            printRaw("MFP",name,0,0,rep,prep,kFrameSamples);
            printRaw("MFR",name,0,0,rep,raster,kFrameSamples);
            printRaw("MFW",name,0,0,rep,wait,kFrameSamples);
            printRaw("MFI",name,0,0,rep,interval,kFrameSamples);
            Serial.printf("MATERIAL_FRAME_HASH,%s,rep=%d,tick=%u,fnv32=%08lx\n",name,rep,
                          17U+static_cast<unsigned>(kFrameSamples-1)+static_cast<unsigned>(rep)*43U,
                          static_cast<unsigned long>(hashMaterialFrame(effect,
                              17U+static_cast<unsigned>(kFrameSamples-1)+static_cast<unsigned>(rep)*43U)));
        }
    }
    Serial.printf("MATERIAL_HEAP,integrity=%u,free=%lu,largest=%lu,min_free=%lu,free_before=%lu,largest_before=%lu\n",
                  heap_caps_check_integrity_all(true),
                  static_cast<unsigned long>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
                  static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
                  static_cast<unsigned long>(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
                  static_cast<unsigned long>(free_before),static_cast<unsigned long>(largest_before));
    Serial.println("END,MATERIALFRAMES");
}

void runSteamPortraitAB() {
    Serial.println("BEGIN,STEAMAB");
    Serial.printf("STEAMAB_CONTEXT,width=240,height=320,rows=%d,mode=%d,samples=%d,repetitions=%d,warmups=3,timing=prepare|raster|submit_wait|full_frame|completion_interval,output=native_rgb565,layout=native_portrait,variants=one_stream|two_streams,order=alternating\n",
                  g_rows,g_mode,kFrameSamples,kKernelReps);
    uint32_t oneTotal[kFrameSamples],onePrep[kFrameSamples],oneRaster[kFrameSamples];
    uint32_t oneWait[kFrameSamples],oneInterval[kFrameSamples];
    uint32_t twoTotal[kFrameSamples],twoPrep[kFrameSamples],twoRaster[kFrameSamples];
    uint32_t twoWait[kFrameSamples],twoInterval[kFrameSamples];
    int64_t previous=0;
    for(int rep=0;rep<kKernelReps;++rep) {
        for(int warm=0;warm<3;++warm) {
            const uint32_t tick=static_cast<uint32_t>(warm+rep*43);
            const bool oneFirst=((warm+rep)&1)==0;
            if(oneFirst) {
                renderMaterialFrame(vl::kMaterialSteam,tick,MaterialOrientation::Portrait,true);
                renderMaterialFrame(vl::kMaterialSteam,tick+10000U,MaterialOrientation::Portrait,false);
            } else {
                renderMaterialFrame(vl::kMaterialSteam,tick+10000U,MaterialOrientation::Portrait,false);
                renderMaterialFrame(vl::kMaterialSteam,tick,MaterialOrientation::Portrait,true);
            }
        }
        previous=esp_timer_get_time();
        delay(1);
        for(int i=0;i<kFrameSamples;++i) {
            const uint32_t tick=static_cast<uint32_t>(17+i+rep*43);
            const bool oneFirst=((i+rep)&1)==0;
            auto measure=[&](bool single,uint32_t* total,uint32_t* prep,
                             uint32_t* raster,uint32_t* wait,uint32_t* interval) {
                const MaterialFrameTimes times=renderMaterialFrame(
                    vl::kMaterialSteam,
                    tick+(single?0U:10000U),
                    MaterialOrientation::Portrait,single);
                const int64_t now=esp_timer_get_time();
                total[i]=times.total_us;
                prep[i]=times.prepare_us;
                raster[i]=times.render_us;
                wait[i]=times.wait_us;
                interval[i]=static_cast<uint32_t>(now-previous);
                previous=now;
                delay(1);
            };
            if(oneFirst) {
                measure(true,oneTotal,onePrep,oneRaster,oneWait,oneInterval);
                measure(false,twoTotal,twoPrep,twoRaster,twoWait,twoInterval);
            } else {
                measure(false,twoTotal,twoPrep,twoRaster,twoWait,twoInterval);
                measure(true,oneTotal,onePrep,oneRaster,oneWait,oneInterval);
            }
        }
        printRaw("S1T","steam-one",0,0,rep,oneTotal,kFrameSamples);
        printRaw("S1P","steam-one",0,0,rep,onePrep,kFrameSamples);
        printRaw("S1R","steam-one",0,0,rep,oneRaster,kFrameSamples);
        printRaw("S1W","steam-one",0,0,rep,oneWait,kFrameSamples);
        printRaw("S1I","steam-one",0,0,rep,oneInterval,kFrameSamples);
        printRaw("S2T","steam-two",0,0,rep,twoTotal,kFrameSamples);
        printRaw("S2P","steam-two",0,0,rep,twoPrep,kFrameSamples);
        printRaw("S2R","steam-two",0,0,rep,twoRaster,kFrameSamples);
        printRaw("S2W","steam-two",0,0,rep,twoWait,kFrameSamples);
        printRaw("S2I","steam-two",0,0,rep,twoInterval,kFrameSamples);
    }
    Serial.printf("STEAMAB_HEAP,integrity=%u,free=%lu,largest=%lu,min_free=%lu\n",
                  heap_caps_check_integrity_all(true),
                  static_cast<unsigned long>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
                  static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
                  static_cast<unsigned long>(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)));
    Serial.println("END,STEAMAB");
}

void runVapourPanAB() {
    Serial.println("BEGIN,VAPOURPAN");
    Serial.printf("VAPOURPAN_CONTEXT,width=240,height=320,rows=%d,mode=%d,samples=%d,repetitions=%d,warmups=3,timing=prepare|raster|submit_wait|full_frame|completion_interval,output=native_rgb565,layout=native_portrait,scenes=smoke|steam,variants=pan|fixed,order=alternating_per_repetition\n",
                  g_rows,g_mode,kFrameSamples,kKernelReps);
    const unsigned effects[2]={vl::kMaterialSmoke,vl::kMaterialSteam};
    const char* names[2]={"smoke","steam"};
    struct Sample { uint32_t prepare,raster,wait,total,interval; };
    Sample samples[kFrameSamples];
    for(unsigned scene=0;scene<2;++scene) {
        for(int rep=0;rep<kKernelReps;++rep) {
            for(int pass=0;pass<2;++pass) {
                const bool fixed=((rep&1)==0) ? (pass==1) : (pass==0);
                const char* variant=fixed ? "fixed" : "pan";
                for(int warm=0;warm<3;++warm) {
                    const uint32_t tick=static_cast<uint32_t>(warm+rep*43+(fixed?10000U:0U));
                    renderMaterialFrame(effects[scene],tick,MaterialOrientation::Portrait,
                                        false,true,fixed);
                }
                delay(1);
                int64_t previous=esp_timer_get_time();
                for(int i=0;i<kFrameSamples;++i) {
                    const uint32_t tick=static_cast<uint32_t>(17+i+rep*43+(fixed?10000U:0U));
                    const MaterialFrameTimes t=renderMaterialFrame(
                        effects[scene],tick,MaterialOrientation::Portrait,false,true,fixed);
                    const int64_t now=esp_timer_get_time();
                    samples[i]={t.prepare_us,t.render_us,t.wait_us,t.total_us,
                                static_cast<uint32_t>(now-previous)};
                    previous=now;
                    delay(1);
                }
                for(int i=0;i<kFrameSamples;++i) {
                    Serial.printf("VAPOURPAN_SAMPLE,scene=%s,variant=%s,rep=%d,sample=%d,prepare_us=%lu,raster_us=%lu,submit_wait_us=%lu,full_frame_us=%lu,completion_interval_us=%lu\n",
                        names[scene],variant,rep,i,static_cast<unsigned long>(samples[i].prepare),
                        static_cast<unsigned long>(samples[i].raster),
                        static_cast<unsigned long>(samples[i].wait),
                        static_cast<unsigned long>(samples[i].total),
                        static_cast<unsigned long>(samples[i].interval));
                }
            }
        }
    }
    Serial.printf("VAPOURPAN_HEAP,integrity=%u,free=%lu,largest=%lu,min_free=%lu\n",
                  heap_caps_check_integrity_all(true),
                  static_cast<unsigned long>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
                  static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
                  static_cast<unsigned long>(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)));
    Serial.println("END,VAPOURPAN");
}

void runMaterialStress(uint32_t seconds) {
    if(!seconds) seconds=600;
    seconds=std::min(seconds,7200U);
    const uint32_t before=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    const uint32_t largest_before=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    Serial.printf("BEGIN,MATERIALSTRESS,seconds=%lu,rotation_seconds=5,rows=%d,mode=%d,transfer=%s\n",
                  static_cast<unsigned long>(seconds),g_rows,g_mode,
                  g_material_direct_xfer ? "direct" : "legacy");
    const int64_t start=esp_timer_get_time();
    int64_t report=start;
    uint32_t frames=0;
    bool stopped=false;
    while(static_cast<uint64_t>(esp_timer_get_time()-start)<static_cast<uint64_t>(seconds)*1000000ULL && !stopped) {
        const int64_t elapsed=esp_timer_get_time()-start;
        const unsigned effect=static_cast<unsigned>((elapsed/5000000LL)%vl::kMaterialFxCount);
        const uint32_t tick=static_cast<uint32_t>((elapsed/33333LL)%kMaterialGalleryTicks);
        renderMaterialFrame(effect,tick);
        ++frames;
        if(Serial.available()) { String command=Serial.readStringUntil('\n'); command.trim(); stopped=command.equalsIgnoreCase("STOP"); }
        const int64_t now=esp_timer_get_time();
        if(now-report>=60000000LL) {
            Serial.printf("MATERIALSTRESS,elapsed_ms=%lu,frames=%lu,effect=%s,free=%lu,largest=%lu,min_free=%lu,heap_ok=%u\n",
                          static_cast<unsigned long>((now-start)/1000),static_cast<unsigned long>(frames),
                          vl::materialFxName(effect),
                          static_cast<unsigned long>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
                          static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
                          static_cast<unsigned long>(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
                          heap_caps_check_integrity_all(true));
            report=now;
        }
        delay(1);
    }
    Serial.printf("MATERIALSTRESS_END,frames=%lu,elapsed_us=%llu,stopped=%u,free_before=%lu,free_after=%lu,largest_before=%lu,largest_after=%lu,min_free=%lu,heap_ok=%u\n",
                  static_cast<unsigned long>(frames),static_cast<unsigned long long>(esp_timer_get_time()-start),stopped,
                  static_cast<unsigned long>(before),
                  static_cast<unsigned long>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
                  static_cast<unsigned long>(largest_before),
                  static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
                  static_cast<unsigned long>(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
                  heap_caps_check_integrity_all(true));
    Serial.println("END,MATERIALSTRESS");
}
#endif

void runSnapshot(char *args) {
    while(*args==' ' || *args=='\t') ++args;
    char *name=args;
    while(*args && *args!=' ' && *args!='\t') ++args;
    if(*args) *args++='\0';
    uint32_t frame=17;
    bool frame_given=false, orientation_given=false;
    MaterialOrientation orientation=MaterialOrientation::Landscape;
    while(*args) {
        while(*args==' ' || *args=='\t') ++args;
        if(!*args) break;
        char *token=args;
        while(*args && *args!=' ' && *args!='\t') ++args;
        if(*args) *args++='\0';
        if(strcasecmp(token,"landscape")==0 || strcasecmp(token,"portrait")==0 ||
           strcasecmp(token,"portrait-flipped")==0) {
            if(orientation_given) { Serial.println("ERROR,SNAP,one_orientation_allowed"); return; }
            orientation_given=true;
            if(strcasecmp(token,"portrait")==0) orientation=MaterialOrientation::Portrait;
            else if(strcasecmp(token,"portrait-flipped")==0) orientation=MaterialOrientation::PortraitFlipped;
            else orientation=MaterialOrientation::Landscape;
        } else {
            if(frame_given || *token<'0' || *token>'9') { Serial.println("ERROR,SNAP,frame_or_orientation_required"); return; }
            char *end=nullptr; const unsigned long long value=strtoull(token,&end,10);
            if(*end || value>UINT32_MAX) { Serial.println("ERROR,SNAP,frame_uint32_required"); return; }
            frame=static_cast<uint32_t>(value); frame_given=true;
        }
    }
    int scene=-1,layers=0,flow=-1; bool oil=false;
#ifdef VLAB_MATERIALS
    const bool singleSteam=strcasecmp(name,"steam-single")==0;
    const bool fullScreenSmoke=strcasecmp(name,"smoke-fullscreen")==0;
    const bool fullScreenSteam=strcasecmp(name,"steam-fullscreen")==0;
    const bool fullScreenSmokeNoPan=strcasecmp(name,"smoke-fullscreen-no-pan")==0 ||
                                    strcasecmp(name,"smoke-fullscreen-static")==0;
    const bool fullScreenSteamNoPan=strcasecmp(name,"steam-fullscreen-no-pan")==0 ||
                                    strcasecmp(name,"steam-fullscreen-static")==0;
    const bool noPanVapour=fullScreenSmokeNoPan || fullScreenSteamNoPan;
    const bool fullScreenVapour=fullScreenSmoke || fullScreenSteam || noPanVapour;
    const int material=singleSteam || fullScreenSteam || fullScreenSteamNoPan ? vl::kMaterialSteam :
                       fullScreenSmoke || fullScreenSmokeNoPan ? vl::kMaterialSmoke :
                       vl::parseMaterialFx(name);
    const bool deltavWorld = strcasecmp(name, "deltav") == 0 ||
                             strcasecmp(name, "trench") == 0;
    const bool cockpitScene = strcasecmp(name, "cockpit") == 0;
#endif
    for(int i=0;i<vl::kCompositeSceneCount;++i)
        if(strcmp(name,vl::compositeName(static_cast<vl::CompositeScene>(i)))==0) scene=i;
    for(int count:kMaskLayerCounts) {
        char candidate[16]; snprintf(candidate,sizeof(candidate),"mask-%d",count);
        if(strcmp(name,candidate)==0) layers=count;
    }
#ifdef VLAB_OILSLICK
    if(strcmp(name,"oil")==0) oil=true;
    for(int p=0;p<3;++p) { char label[8]; snprintf(label,sizeof(label),"oil%d",p+2); if(strcmp(name,label)==0) flow=p; }
#endif
    if(scene<0 && !layers && !oil && flow<0
#ifdef VLAB_MATERIALS
       && material<0 && !deltavWorld && !cockpitScene
#endif
       ) { Serial.println("ERROR,SNAP,unknown_effect"); return; }
    int snapshotWidth=kWidth, snapshotHeight=kHeight, snapshotRotation=5;
    const char* snapshotOrientation="landscape";
#ifdef VLAB_MATERIALS
    if(material>=0) {
        const MaterialView view=selectMaterialView(static_cast<unsigned>(material),orientation);
        if(!view.valid) { Serial.println("ERROR,SNAP,portrait_supported_for_fire_smoke_steam"); return; }
        if((singleSteam || fullScreenVapour) && orientation!=MaterialOrientation::Portrait &&
           orientation!=MaterialOrientation::PortraitFlipped) {
            Serial.println("ERROR,SNAP,vapour_variant_requires_portrait"); return;
        }
        snapshotWidth=view.viewport.width; snapshotHeight=view.viewport.height;
        snapshotRotation=view.rotation; snapshotOrientation=view.orientation;
    } else if(orientation_given && orientation!=MaterialOrientation::Landscape) {
        Serial.println("ERROR,SNAP,orientation_only_supported_for_materials"); return;
    }
    if ((deltavWorld || cockpitScene) && orientation_given &&
        orientation != MaterialOrientation::Landscape) {
        Serial.println("ERROR,SNAP,orientation_only_supported_for_materials"); return;
    }
#else
    if(orientation_given && orientation!=MaterialOrientation::Landscape) {
        Serial.println("ERROR,SNAP,orientation_only_supported_for_materials"); return;
    }
#endif
    setDisplayRotation(snapshotRotation);
    if(layers && !allocateMaskPlanes(layers)) return;
#ifdef VLAB_OILSLICK
    if(oil && !ensureOilPlanes(4)) return;
#endif
    const uint16_t probe[4]={0xf800,0x07e0,0x001f,0xffff};
    for(int i=0;i<4;++i) lcd.drawPixel(i,0,probe[i]);
    lcd.readRect(0,0,4,1,g_tiles[0]);
    for(int i=0;i<4;++i) if(g_tiles[0][i]!=probe[i] || lcd.readPixel(i,0)!=probe[i]) {
        releaseMaskPlanes(); Serial.println("ERROR,SNAP,lcd_rgb565_readback_probe_failed"); return;
    }
#ifdef VLAB_OILSLICK
    if(flow>=0) renderFlowFrame(static_cast<unsigned>(flow),frame);
    else if(oil) { g_oil_mask_frame=UINT32_MAX; renderOilFrame(4,frame,true); }
    else
#endif
#ifdef VLAB_MATERIALS
    if (deltavWorld) renderStandaloneVisualScene(StandaloneVisualScene::DeltaVWorld,
                                                frame, 0, frame << 8, 0, UINT32_MAX);
    else if (cockpitScene) renderStandaloneVisualScene(StandaloneVisualScene::Cockpit,
                                                       frame, 0, 0, 0, UINT32_MAX);
    else if(material>=0) renderMaterialFrame(static_cast<unsigned>(material),frame,orientation,
                                              singleSteam,fullScreenVapour,noPanVapour);
    else
#endif
    if(layers) renderMaskFrame(layers,true,true,frame);
    else if(scene>=0 && scene<vl::kCompositeSceneCount) renderCompositeFrame(static_cast<vl::CompositeScene>(scene),2,true,frame);
    else { releaseMaskPlanes(); Serial.println("ERROR,SNAP,invalid_scene"); return; }
    lcd.waitDMA();
    Serial.printf("BEGIN,SNAP,scene=%s,frame=%lu,width=%d,height=%d,orientation=%s,rotation=%d,format=rgb565,source=lcd-gram\n",
                  name,static_cast<unsigned long>(frame),snapshotWidth,snapshotHeight,
                  snapshotOrientation,snapshotRotation);
    uint32_t hash=2166136261U; bool consistent=true;
    const char hex[]="0123456789abcdef";
    // No framebuffer: one existing DMA row and a bounded 1281-byte serial line.
    char row[1281];
    for(int y=0;y<snapshotHeight;++y) {
        lcd.readRect(0,y,snapshotWidth,1,g_tiles[0]);
        // Verify the typed native RGB565 read path against readPixel at four corners.
        if(y==0 || y==snapshotHeight-1) {
            consistent &= g_tiles[0][0]==lcd.readPixel(0,y);
            consistent &= g_tiles[0][snapshotWidth-1]==lcd.readPixel(snapshotWidth-1,y);
        }
        for(int x=0;x<snapshotWidth;++x) {
            const uint16_t pixel=g_tiles[0][x];
            hash=(hash ^ static_cast<uint8_t>(pixel))*16777619U;
            hash=(hash ^ static_cast<uint8_t>(pixel>>8))*16777619U;
            for(int nibble=0;nibble<4;++nibble) row[x*4+nibble]=hex[(pixel>>(12-4*nibble))&15];
        }
        row[snapshotWidth*4]='\0'; Serial.printf("LCDROW,%d,%s\n",y,row); delay(1);
    }
    releaseMaskPlanes();
    Serial.printf("SNAP_RESULT,%s,rows=%d,pixels=%lu,fnv32=%08lx\n",consistent ? "PASS" : "FAIL",
                  snapshotHeight,static_cast<unsigned long>(snapshotWidth*snapshotHeight),
                  static_cast<unsigned long>(hash));
    Serial.println("END,SNAP");
}

void printHelp() {
    Serial.println("COMMANDS,ID,SELFTEST,VERIFY,STOP,REBOOT,MODE 0..5,ROWS 4|8|16,MEM,KERNELS,OPT,LCD,PARTIAL,SCENES,CORES,SCROLL,STRESS seconds,DEMO plasma|interference|cellular|feedback,HELP");
    Serial.println("NOTE,graphics-only,no radios,no audio,no overclocking,RGB565 320x240,ILI9341 SPI2 40MHz");
    Serial.println("COMPOSITING,COMPCHECK,COMPBLEND,COMPKERNELS,COMPOSITE,COMPSTRESS seconds");
    Serial.println("MASKS,MASKCHECK,MASKKERNELS,MASKFRAMES,MASKSTRESS seconds");
#ifdef VLAB_OILSLICK
    Serial.println("OILSLICK,OILCHECK,OILFRAMES,OILSTRESS seconds,DEMO oil");
    Serial.println("OILFLOW,FLOWCHECK,FLOWFRAMES,DEMO oil2|oil3|oil4,SNAP oil2|oil3|oil4 [frame]");
#endif
#ifdef VLAB_MATERIALS
    Serial.println("MATERIALS,MATERIALCHECK,MATERIALPORTRAITCHECK,MATERIALFRAMES,MATERIALXFER legacy|direct,MATERIALSTRESS seconds,DEMO <material> [landscape|portrait|portrait-flipped]|materials,SNAP <material> [tick] [orientation]");
    Serial.println("STEAMAB,portrait steam streams; VAPOURPAN,fullscreen moving-vs-fixed smoke/steam; DEMO smoke-fullscreen[-no-pan]|steam-fullscreen[-no-pan] portrait");
    Serial.println("FLIGHT,DEMO deltav|cockpit,SNAP deltav|cockpit [tick],PLAY deltav,TOUCHCHECK,FLIGHTFRAMES (drag steers; a tap fires)");
#endif
    Serial.println("SNAPSHOT,SNAP composite-name|mask-1|mask-2|mask-4|mask-8|oil [frame_uint32]");
}

void handleCommand(char *line) {
    while (*line == ' ' || *line == '\t') ++line;
    if (!*line) return;
    if (strcasecmp(line, "STOP") == 0) {
        g_live_enabled = false;
        g_live_oil = false;
        g_live_flow = false;
#ifdef VLAB_MATERIALS
        g_live_material=false; g_material_gallery=false; g_material_single_steam=false;
        g_material_fullscreen_vapour=false; g_material_vapour_no_pan=false;
        g_live_standalone_scene=StandaloneVisualScene::None;
        g_live_deltav_play=false; g_live_touch_check=false;
#endif
        releaseMaskPlanes(); g_oil_mask_frame=UINT32_MAX;
        vl::releaseDemoState(&g_live_state);
        g_live_state_ready = false;
        setDisplayRotation(5);
        Serial.println("OK,STOP,idle");
        return;
    }
    // Every measurement runs from idle with no retained demo allocation.
    g_live_enabled = false;
    if(g_live_oil) { releaseMaskPlanes(); g_oil_mask_frame=UINT32_MAX; }
    g_live_oil = false;
    g_live_flow = false;
#ifdef VLAB_MATERIALS
    g_live_material=false; g_material_gallery=false; g_material_single_steam=false;
    g_material_fullscreen_vapour=false; g_material_vapour_no_pan=false;
    g_live_standalone_scene=StandaloneVisualScene::None;
    g_live_deltav_play=false; g_live_touch_check=false;
#endif
    setDisplayRotation(5);
    vl::releaseDemoState(&g_live_state);
    g_live_state_ready = false;
    if(g_tile_count<2 && (strcasecmp(line,"SELFTEST")==0 || strcasecmp(line,"VERIFY")==0 ||
        strcasecmp(line,"OPT")==0 || strcasecmp(line,"SCENES")==0 || strncasecmp(line,"COMP",4)==0 || strncasecmp(line,"MASK",4)==0 || strncasecmp(line,"OIL",3)==0 || strncasecmp(line,"FLOW",4)==0 ||
        strncasecmp(line,"STRESS",6)==0 || strncasecmp(line,"DEMO",4)==0 || strncasecmp(line,"SNAP",4)==0
#ifdef VLAB_MATERIALS
        || strncasecmp(line,"MATERIAL",8)==0 || strncasecmp(line,"PLAY",4)==0 ||
           strcasecmp(line,"TOUCHCHECK")==0 || strcasecmp(line,"FLIGHTFRAMES")==0 ||
           strcasecmp(line,"STEAMAB")==0 || strcasecmp(line,"VAPOURPAN")==0
#endif
        )) {
        Serial.println("ERROR,display,two_dma_tiles_required"); return;
    }
    if (strncasecmp(line, "MODE ", 5) == 0) {
        int mode = atoi(line + 5);
        if (mode < 0 || mode > 5) Serial.println("ERROR,MODE,range_0_to_5");
        else { configureMode(mode); Serial.println("END,MODE"); }
    }
    else if (strcasecmp(line, "REBOOT") == 0) { Serial.println("REBOOTING"); Serial.flush(); ESP.restart(); }
    else if (strncasecmp(line,"ROWS ",5)==0) {
        const int rows=atoi(line+5);
        if(rows!=4 && rows!=8 && rows!=16) Serial.println("ERROR,ROWS,choose_4_8_16");
        else { g_rows=rows; printMode(); Serial.println("END,ROWS"); }
    }
    else if (strcasecmp(line, "OPT") == 0) runOptimizationKernels();
    else if (strcasecmp(line, "VERIFY") == 0) runPipelineCheck();
    else if (strcasecmp(line, "SELFTEST") == 0) runSelfTest();
    else if (strcasecmp(line, "ID") == 0) printIdentity();
    else if (strcasecmp(line, "MEM") == 0) runMemory();
    else if (strcasecmp(line, "KERNELS") == 0) runKernels();
    else if (strcasecmp(line, "LCD") == 0) runLcdSweep();
    else if (strcasecmp(line, "PARTIAL") == 0) runPartialSweep();
    else if (strcasecmp(line, "SCENES") == 0) runSceneSweep();
    else if (strcasecmp(line,"COMPCHECK")==0) runCompositeCheck();
    else if (strcasecmp(line,"COMPKERNELS")==0) runCompositeKernels();
    else if (strcasecmp(line,"COMPBLEND")==0) runCompositeBlend();
    else if (strcasecmp(line,"COMPOSITE")==0) runCompositeSweep();
    else if (strncasecmp(line,"COMPSTRESS",10)==0) runCompositeStress(static_cast<uint32_t>(strtoul(line+10,nullptr,10)));
    else if (strcasecmp(line,"MASKCHECK")==0) runMaskCheck();
    else if (strcasecmp(line,"MASKKERNELS")==0) runMaskKernels();
    else if (strcasecmp(line,"MASKFRAMES")==0) runMaskFrames();
    else if (strncasecmp(line,"MASKSTRESS",10)==0) runMaskStress(static_cast<uint32_t>(strtoul(line+10,nullptr,10)));
#ifdef VLAB_OILSLICK
    else if (strcasecmp(line,"FLOWCHECK")==0) runFlowCheck();
    else if (strcasecmp(line,"FLOWFRAMES")==0) runFlowFrames();
    else if (strcasecmp(line,"OILCHECK")==0) runOilCheck();
    else if (strcasecmp(line,"OILFRAMES")==0) runOilFrames();
    else if (strncasecmp(line,"OILSTRESS",9)==0 && (line[9]=='\0' || line[9]==' ')) {
        char *arg=line+9; while(*arg==' ') ++arg;
        char *end=nullptr; const unsigned long seconds=*arg?strtoul(arg,&end,10):240;
        if((*arg && (end==arg || *end)) || seconds<1 || seconds>7200)
            Serial.println("ERROR,OILSTRESS,seconds_1_to_7200");
        else runOilStress(static_cast<uint32_t>(seconds));
    }
#endif
#ifdef VLAB_MATERIALS
    else if (strcasecmp(line,"FLIGHTFRAMES")==0) runFlightFrames();
    else if (strcasecmp(line,"MATERIALCHECK")==0) runMaterialCheck();
    else if (strcasecmp(line,"MATERIALPORTRAITCHECK")==0) runMaterialPortraitCheck();
    else if (strcasecmp(line,"MATERIALFRAMES")==0) runMaterialFrames();
    else if (strncasecmp(line,"MATERIALXFER",12)==0) {
        const char *arg=line+12;
        while(*arg==' ') ++arg;
        if(strcasecmp(arg,"legacy")==0) g_material_direct_xfer=false;
        else if(strcasecmp(arg,"direct")==0) g_material_direct_xfer=true;
        else if(*arg) Serial.println("ERROR,MATERIALXFER,expected=legacy|direct");
        Serial.printf("OK,MATERIALXFER,transfer=%s\n",g_material_direct_xfer ? "direct" : "legacy");
        Serial.println("END,MATERIALXFER");
    }
    else if (strcasecmp(line,"STEAMAB")==0) runSteamPortraitAB();
    else if (strcasecmp(line,"VAPOURPAN")==0) runVapourPanAB();
    else if (strncasecmp(line,"MATERIALSTRESS",14)==0 && (line[14]=='\0' || line[14]==' ')) {
        char *arg=line+14; while(*arg==' ') ++arg;
        char *end=nullptr; const unsigned long seconds=*arg?strtoul(arg,&end,10):600;
        if((*arg && (end==arg || *end)) || seconds<1 || seconds>7200)
            Serial.println("ERROR,MATERIALSTRESS,seconds_1_to_7200");
        else runMaterialStress(static_cast<uint32_t>(seconds));
    }
    else if (strcasecmp(line,"PLAY deltav")==0) {
        beginDeltaVPlay();
        Serial.println("OK,PLAY,deltav,input=touch-drag-steer,tap-fire,scene=world-only");
    }
    else if (strcasecmp(line,"TOUCHCHECK")==0) {
        g_live_touch_check=true;
        g_live_enabled=true;
        Serial.println("OK,TOUCHCHECK,tap-screen-to-stream-normalized-coordinates,STOP-to-exit");
    }
#endif
    else if (strncasecmp(line,"SNAP ",5)==0) runSnapshot(line+5);
    else if (strcasecmp(line, "CORES") == 0) runCoreSweep();
    else if (strcasecmp(line, "SCROLL") == 0) runHardwareScroll();
    else if (strncasecmp(line, "STRESS", 6) == 0) {
        uint32_t seconds = 600;
        if (line[6]) seconds = static_cast<uint32_t>(strtoul(line + 6, nullptr, 10));
        runStress(seconds);
    } else if (strncasecmp(line, "DEMO", 4) == 0) {
        char *name = line + 4;
        while (*name == ' ' || *name == '\t') ++name;
#ifdef VLAB_MATERIALS
        if(strcasecmp(name,"materials")==0) {
            g_material_gallery=true; g_material_orientation=MaterialOrientation::Gallery;
            g_material_single_steam=false;
            g_material_fullscreen_vapour=false;
            g_material_vapour_no_pan=false;
            g_live_material=true; g_material_start=esp_timer_get_time();
            renderMaterialFrame(vl::kMaterialFire,0,g_material_orientation);
            g_live_enabled=true;
            Serial.printf("OK,DEMO,materials,rotation_seconds=5,effects=%u,portrait=fire|smoke|steam\n",static_cast<unsigned>(vl::kMaterialFxCount));
            Serial.flush(); return;
        }
        if (strcasecmp(name, "deltav") == 0 || strcasecmp(name, "trench") == 0) {
            g_live_standalone_scene = StandaloneVisualScene::DeltaVWorld;
            g_standalone_scene_start = esp_timer_get_time();
            renderStandaloneVisualScene(g_live_standalone_scene, 0, 0, 0, 0,
                                        UINT32_MAX);
            g_live_enabled = true;
            Serial.println("OK,DEMO,deltav,scene=world-only,width=320,height=240");
            Serial.flush(); return;
        }
        if (strcasecmp(name, "cockpit") == 0) {
            g_live_standalone_scene = StandaloneVisualScene::Cockpit;
            g_standalone_scene_start = esp_timer_get_time();
            renderStandaloneVisualScene(g_live_standalone_scene, 0, 0, 0, 0,
                                        UINT32_MAX);
            g_live_enabled = true;
            Serial.println("OK,DEMO,cockpit,scene=standalone,width=320,height=240");
            Serial.flush(); return;
        }
        char *orientationText=nullptr;
        char *separator=strchr(name,' ');
        if(separator) {
            *separator++='\0'; while(*separator==' ' || *separator=='\t') ++separator;
            orientationText=separator;
            while(*separator && *separator!=' ' && *separator!='\t') ++separator;
            if(*separator) {
                *separator++='\0'; while(*separator==' ' || *separator=='\t') ++separator;
                if(*separator) { Serial.println("ERROR,DEMO,one_orientation_allowed"); return; }
            }
        }
        MaterialOrientation requested=MaterialOrientation::Landscape;
        if(orientationText) {
            if(strcasecmp(orientationText,"landscape")==0) requested=MaterialOrientation::Landscape;
            else if(strcasecmp(orientationText,"portrait")==0) requested=MaterialOrientation::Portrait;
            else if(strcasecmp(orientationText,"portrait-flipped")==0) requested=MaterialOrientation::PortraitFlipped;
            else { Serial.println("ERROR,DEMO,orientation_landscape_portrait_or_portrait_flipped"); return; }
        }
        const bool singleSteam=strcasecmp(name,"steam-single")==0;
        const bool fullScreenSmoke=strcasecmp(name,"smoke-fullscreen")==0;
        const bool fullScreenSteam=strcasecmp(name,"steam-fullscreen")==0;
        const bool fullScreenSmokeNoPan=strcasecmp(name,"smoke-fullscreen-no-pan")==0 ||
                                        strcasecmp(name,"smoke-fullscreen-static")==0;
        const bool fullScreenSteamNoPan=strcasecmp(name,"steam-fullscreen-no-pan")==0 ||
                                        strcasecmp(name,"steam-fullscreen-static")==0;
        const bool noPanVapour=fullScreenSmokeNoPan || fullScreenSteamNoPan;
        const bool fullScreenVapour=fullScreenSmoke || fullScreenSteam || noPanVapour;
        const int material=singleSteam || fullScreenSteam || fullScreenSteamNoPan ? vl::kMaterialSteam :
                           fullScreenSmoke || fullScreenSmokeNoPan ? vl::kMaterialSmoke :
                           vl::parseMaterialFx(name);
        if(material>=0) {
            const MaterialView view=selectMaterialView(static_cast<unsigned>(material),requested);
            if(!view.valid) { Serial.println("ERROR,DEMO,portrait_supported_for_fire_smoke_steam"); return; }
            if((singleSteam || fullScreenVapour) && requested!=MaterialOrientation::Portrait &&
               requested!=MaterialOrientation::PortraitFlipped) {
                Serial.println("ERROR,DEMO,vapour_variant_requires_portrait"); return;
            }
            g_material_gallery=false; g_material_effect=static_cast<unsigned>(material);
            g_material_single_steam=singleSteam;
            g_material_fullscreen_vapour=fullScreenVapour;
            g_material_vapour_no_pan=noPanVapour;
            g_material_orientation=requested;
            g_material_start=esp_timer_get_time();
            renderMaterialFrame(g_material_effect,0,g_material_orientation,
                                g_material_single_steam,g_material_fullscreen_vapour,
                                g_material_vapour_no_pan);
            g_live_material=true; g_live_enabled=true;
            const char* demoName=singleSteam ? "steam-single" :
                fullScreenSmoke ? "smoke-fullscreen" :
                fullScreenSteam ? "steam-fullscreen" :
                fullScreenSmokeNoPan ? "smoke-fullscreen-no-pan" :
                fullScreenSteamNoPan ? "steam-fullscreen-no-pan" :
                vl::materialFxName(g_material_effect);
            Serial.printf("OK,DEMO,%s,orientation=%s,rotation=%d,width=%d,height=%d\n",
                          demoName,view.orientation,view.rotation,
                          view.viewport.width,view.viewport.height);
            Serial.flush(); return;
        }
        if(orientationText) {
            Serial.println("ERROR,DEMO,orientation_only_supported_for_materials");
            return;
        }
#endif
#ifdef VLAB_OILSLICK
        for(unsigned p=0;p<3;++p) {
            char label[8]; snprintf(label,sizeof(label),"oil%u",p+2);
            if(strcasecmp(name,label)==0) {
                releaseMaskPlanes(); g_flow_preset=p; g_flow_start=esp_timer_get_time();
                renderFlowFrame(p,0); g_live_flow=true; g_live_enabled=true;
                Serial.printf("OK,DEMO,%s,preset=%s\n",label,vl::oilFlowPresetName(p)); Serial.flush(); return;
            }
        }
        if (strcasecmp(name,"oil")==0) {
            if(ensureOilPlanes(4)) {
                g_live_oil=true; g_live_enabled=true; g_live_frame=1; g_oil_mask_frame=UINT32_MAX;
                renderOilFrame(4,0,true);
                Serial.println("OK,DEMO,oil");
            } else Serial.println("ERROR,DEMO,oil_allocation_failed");
            Serial.flush(); return;
        }
#endif
        vl::Scene scene;
        if (vl::parseScene(name, &scene) && setLiveScene(scene)) {
            setDisplayRotation(5);
            g_live_enabled = true;
            Serial.printf("OK,DEMO,%s\n", vl::sceneName(scene));
        } else {
            Serial.printf("ERROR,DEMO,unknown_or_allocation_failed,%s\n", name);
        }
    } else if (strcasecmp(line, "HELP") == 0) printHelp();
    else Serial.printf("ERROR,unknown_command,%s\n", line);
    Serial.flush();
}

void readCommands() {
    while (Serial.available()) {
        const int ch = Serial.read();
        if (ch == '\r') continue;
        if (ch == '\n') {
            g_command[g_command_len] = '\0';
            handleCommand(g_command);
            g_command_len = 0;
        } else if (g_command_len + 1 < sizeof(g_command)) {
            g_command[g_command_len++] = static_cast<char>(ch);
        }
    }
}

#ifdef VLAB_MATERIALS
bool readCydTouch(int16_t* x, int16_t* y) {
    if (!x || !y) return false;
    lgfx::touch_point_t point;
    if (lcd.getTouch(&point, 1) == 0) return false;
    *x = point.x;
    *y = point.y;
    return true;
}

int16_t clampFlightSteering(int value) {
    if (value < -256) value = -256;
    if (value > 256) value = 256;
    return static_cast<int16_t>(value);
}

void beginDeltaVPlay() {
    g_deltav_play = DeltaVPlayState{};
    const int64_t now = esp_timer_get_time();
    g_deltav_play.lastFrameUs = now;
    g_deltav_play.lastCollisionUs = now;
    g_standalone_scene_start = now;
    g_live_standalone_scene = StandaloneVisualScene::DeltaVWorld;
    g_live_deltav_play = true;
    g_live_touch_check = false;
    g_live_enabled = true;
    renderStandaloneVisualScene(StandaloneVisualScene::DeltaVWorld, 0, 0, 0,
                                0, UINT32_MAX);
}

void updateDeltaVPlay(int64_t now) {
    int16_t touchX = 0, touchY = 0;
    const bool down = readCydTouch(&touchX, &touchY);
    int targetSteering = g_deltav_play.steeringQ8;
    if (down) {
        if (!g_deltav_play.touchWasDown) {
            g_deltav_play.touchPressX = touchX;
            g_deltav_play.touchPressY = touchY;
            g_deltav_play.touchMoved = false;
        }
        const int dx = static_cast<int>(touchX) - g_deltav_play.touchPressX;
        const int dy = static_cast<int>(touchY) - g_deltav_play.touchPressY;
        if (dx * dx + dy * dy > 196) g_deltav_play.touchMoved = true;
        targetSteering = ((static_cast<int>(touchX) - 160) * 256) / 140;
        targetSteering = clampFlightSteering(targetSteering);
    } else if (g_deltav_play.touchWasDown && !g_deltav_play.touchMoved) {
        // A short stationary contact fires; a drag only steers.
        g_deltav_play.shotStartedUs = now;
        vl::TrenchFlightPose pose{};
        pose.steeringQ8 = g_deltav_play.steeringQ8;
        pose.progressQ8 = g_deltav_play.progressQ8;
        vl::TrenchFlightObstacle obstacles[vl::kTrenchFlightObstacleCount];
        vl::queryTrenchFlightObstacles(g_deltav_play.tick, pose, obstacles);
        const vl::TrenchFlightObstacle& craft = obstacles[1];
        const int playerX = static_cast<int>(g_deltav_play.steeringQ8) * 48 / 256;
        const int craftX = static_cast<int>(craft.lateralCenterQ8) / 256;
        const int dx = playerX - craftX;
        const uint32_t depth = craft.depthQ8 >> 8;
        const int halfWidth = craft.halfWidthQ8 >> 8;
        if (depth >= 80U && depth <= 280U &&
            (dx < 0 ? -dx : dx) <= halfWidth) {
            g_deltav_play.targetDisabledUntilUs = now + 1200000;
            ++g_deltav_play.targetsHit;
        }
    }
    g_deltav_play.touchWasDown = down;

    int64_t deltaUs = now - g_deltav_play.lastFrameUs;
    g_deltav_play.lastFrameUs = now;
    if (deltaUs < 0) deltaUs = 0;
    if (deltaUs > 100000) deltaUs = 100000;
    const uint64_t progressAdvance =
        static_cast<uint64_t>(deltaUs) * 90U * 256U / 1000000U;
    g_deltav_play.progressQ8 += static_cast<uint32_t>(progressAdvance);
    g_deltav_play.tick = static_cast<uint32_t>(
        (now - g_standalone_scene_start) / 33333);

    const int steerDelta = targetSteering - g_deltav_play.steeringQ8;
    int steerStep = steerDelta / 3;
    if (steerStep == 0 && steerDelta != 0) steerStep = steerDelta > 0 ? 1 : -1;
    g_deltav_play.steeringQ8 = clampFlightSteering(
        g_deltav_play.steeringQ8 + steerStep);

    vl::TrenchFlightPose pose{};
    pose.steeringQ8 = g_deltav_play.steeringQ8;
    pose.progressQ8 = g_deltav_play.progressQ8;
    vl::TrenchFlightObstacle obstacles[vl::kTrenchFlightObstacleCount];
    vl::queryTrenchFlightObstacles(g_deltav_play.tick, pose, obstacles);
    if (now - g_deltav_play.lastCollisionUs >= 650000) {
        const int playerX = static_cast<int>(g_deltav_play.steeringQ8) * 48 / 256;
        for (size_t i = 0; i < vl::kTrenchFlightObstacleCount; ++i) {
            if (now < g_deltav_play.targetDisabledUntilUs && i == 1U) continue;
            const vl::TrenchFlightObstacle& obstacle = obstacles[i];
            const uint32_t depth = obstacle.depthQ8 >> 8;
            if (depth > 104U) continue;
            const int objectX = static_cast<int>(obstacle.lateralCenterQ8) / 256;
            const int difference = playerX - objectX;
            const int distance = difference < 0 ? -difference : difference;
            bool collision = false;
            if (obstacle.type == vl::kTrenchFlightGate) {
                const int opening = obstacle.openingWidthQ8 >> 9;
                collision = distance > opening - 6;
            } else if (obstacle.type == vl::kTrenchFlightCraft) {
                collision = distance < (obstacle.halfWidthQ8 >> 9);
            } else if (obstacle.type == vl::kTrenchFlightWallBlock) {
                collision = distance < ((obstacle.halfWidthQ8 >> 8) + 6);
            }
            if (collision) {
                g_deltav_play.progressQ8 =
                    g_deltav_play.progressQ8 > (12U * 256U)
                        ? g_deltav_play.progressQ8 - 12U * 256U : 0U;
                g_deltav_play.lastCollisionUs = now;
                ++g_deltav_play.collisions;
                break;
            }
        }
    }
}
#endif

void liveDraw() {
    if (!g_live_enabled || !g_tile_count) { delay(1); return; }
#ifdef VLAB_OILSLICK
    if (g_live_flow) {
        const uint32_t tick=static_cast<uint32_t>((esp_timer_get_time()-g_flow_start)/33333);
        renderFlowFrame(g_flow_preset,tick); delay(1); return;
    }
    if (g_live_oil) { renderOilFrame(g_live_oil_layers,g_live_frame++,true); delay(1); return; }
#endif
#ifdef VLAB_MATERIALS
    if (g_live_touch_check) {
        static int64_t lastTouchPrintUs = 0;
        int16_t x = 0, y = 0;
        const int64_t now = esp_timer_get_time();
        if (readCydTouch(&x, &y) && now - lastTouchPrintUs >= 50000) {
            Serial.printf("TOUCH,%d,%d\n", static_cast<int>(x), static_cast<int>(y));
            lastTouchPrintUs = now;
        }
        delay(10); return;
    }
    if (g_live_deltav_play) {
        const int64_t now = esp_timer_get_time();
        updateDeltaVPlay(now);
        int steering = g_deltav_play.steeringQ8;
        const bool impact = now - g_deltav_play.lastCollisionUs < 220000;
        if (impact) steering += (g_deltav_play.tick & 1U) ? 70 : -70;
        const int16_t renderSteering = clampFlightSteering(steering);
        const uint8_t hidden = now < g_deltav_play.targetDisabledUntilUs ? 0x02u : 0u;
        const uint32_t shotAge = g_deltav_play.shotStartedUs > 0 &&
            now - g_deltav_play.shotStartedUs < 8 * 33333
                ? static_cast<uint32_t>((now - g_deltav_play.shotStartedUs) / 33333)
                : UINT32_MAX;
        renderStandaloneVisualScene(StandaloneVisualScene::DeltaVWorld,
            g_deltav_play.tick, renderSteering, g_deltav_play.progressQ8,
            hidden, shotAge);
        delay(1); return;
    }
    if(g_live_material) {
        const uint32_t elapsed=static_cast<uint32_t>((esp_timer_get_time()-g_material_start)/33333);
        const unsigned effect=g_material_gallery ? (elapsed/kMaterialGalleryTicks)%vl::kMaterialFxCount : g_material_effect;
        const uint32_t tick=g_material_gallery ? elapsed%kMaterialGalleryTicks : elapsed;
        renderMaterialFrame(effect,tick,g_material_orientation,g_material_single_steam,
                            g_material_fullscreen_vapour,g_material_vapour_no_pan); delay(1); return;
    }
    if (g_live_standalone_scene != StandaloneVisualScene::None) {
        const uint32_t tick = static_cast<uint32_t>(
            (esp_timer_get_time() - g_standalone_scene_start) / 33333);
        renderStandaloneVisualScene(g_live_standalone_scene, tick, 0, tick << 8,
                                    0, UINT32_MAX);
        delay(1); return;
    }
#endif
    if ((g_live_scene == vl::Scene::Cellular || g_live_scene == vl::Scene::Feedback) && !g_live_state_ready) {
        if (!setLiveScene(g_live_scene)) return;
    }
    renderFrame(g_live_scene, g_tile_count > 1, g_live_state_ready ? &g_live_state : nullptr,
                g_live_frame++, g_tiles);
    delay(1);
}

} // namespace

void setup() {
    pinMode(21, OUTPUT);
    digitalWrite(21, HIGH);
    Serial.begin(115200);
    Serial.setTimeout(5);
    delay(100);
    vl::initTables();
    lcd.init();
    lcd.initDMA();
    lcd.setSwapBytes(true);
    lcd.setColorDepth(16);
    setDisplayRotation(5);
    lcd.setBrightness(255);
    lcd.fillScreen(0x0000);
    allocateTiles();
    Serial.println("VISION_LAB,version=2,profile=graphics-only,network=0,audio=0");
    printIdentity();
    Serial.printf("DISPLAY_READY,width=%d,height=%d,tile_count=%u,tile_rows=%d,tile_bytes=%lu,probe=ILI9341\n",
                  lcd.width(), lcd.height(), static_cast<unsigned>(g_tile_count), kTileRows,
                  static_cast<unsigned long>(kTilePixels * sizeof(uint16_t)));
    Serial.println("READY");
    lcd.drawString("CYD VISION LAB", 8, 8);
}

void loop() {
    readCommands();
    liveDraw();
}

