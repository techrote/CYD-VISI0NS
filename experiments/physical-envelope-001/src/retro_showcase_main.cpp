#include <Arduino.h>
#include <esp_chip_info.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <esp_timer.h>

#include <lgfx/v1/panel/Panel_ILI9341.hpp>
#include <lgfx/v1/platforms/esp32/Bus_SPI.hpp>
#include <LovyanGFX.hpp>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <strings.h>

#include "retro_showcase_dispatch.h"
#if defined(VLAB_RETRO_PFX)
#include "retro_param_lab.h"
#endif

namespace {
constexpr int kWidth = 320;
constexpr int kHeight = 240;
constexpr int kTileRows = 4;       // qualified default and SELFTEST hash tiling
constexpr int kMaxTileRows = 16;   // DMA buffers are sized for the largest ROWS option
constexpr int kSamples = 40;
constexpr int kRepetitions = 3;
constexpr uint32_t kWriteHz = 40000000;
constexpr uint32_t kReadHz = 4000000;
constexpr size_t kTilePixels = static_cast<size_t>(kWidth) * kTileRows;
constexpr size_t kMaxTilePixels = static_cast<size_t>(kWidth) * kMaxTileRows;
#if defined(VLAB_RETRO_PFX)
constexpr unsigned kPfxScene = UINT32_MAX;
#endif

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

CydDisplay lcd;
uint16_t *g_tiles[2] = {nullptr, nullptr};
uint8_t g_tile_count = 0;
bool g_live = false;
bool g_gallery = false;
unsigned g_live_scene = 0;
uint32_t g_live_tick = 0;
unsigned g_gallery_first = 0;
unsigned g_gallery_count = 0;
int64_t g_gallery_start = 0;
char g_line[96];

// Display transport. All modes put the same RGB565 bytes into LCD GRAM.
//  legacy: candidate-001 path. LovyanGFX byte-swaps each tile (setSwapBytes)
//          inside pushImageDMA, in chunks, blocking the CPU until the last chunk
//          is queued; rendering overlaps only the tail of each transfer.
//  direct: the tile is byte-swapped in place right after rendering (overlapped
//          with the previous DMA) and sent zero-copy as swap565 with one
//          address window per tile.
//  stream: as direct, but one address window per frame; tiles continue the same
//          RAMWR, so no per-tile window commands are sent.
// PIPE 1 (direct/stream only) renders the next frame's first tile while the
// previous frame's final DMA drains; every frame is still sent completely.
enum class Transfer : uint8_t { Legacy = 0, Direct = 1, Stream = 2 };
Transfer g_transfer = Transfer::Legacy;
int g_rows = kTileRows;
bool g_pipe = false;
bool g_pipe_open = false;      // a startWrite() transaction held across frames
bool g_dma_in_flight = false;  // a frame's final DMA may still be running
uint8_t g_next_buffer = 0;

const char *transferName(Transfer mode) {
    return mode == Transfer::Legacy ? "legacy" : (mode == Transfer::Direct ? "direct" : "stream");
}
size_t g_line_length = 0;
#if defined(VLAB_RETRO_PFX)
vl::RetroParamLabParams g_pfx_params = vl::retroParamLabDefaults();
#endif

#ifdef VLAB_OPT_O3
constexpr const char *kOptimization = "O3";
#else
constexpr const char *kOptimization = "O2";
#endif

bool allocateTiles() {
    for (uint8_t i = 0; i < 2; ++i) {
        g_tiles[i] = static_cast<uint16_t *>(heap_caps_malloc(
            kMaxTilePixels * sizeof(uint16_t),
            MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT));
        if (!g_tiles[i]) break;
        ++g_tile_count;
    }
    if (g_tile_count != 2) {
        for (uint8_t i = 0; i < g_tile_count; ++i) {
            heap_caps_free(g_tiles[i]);
            g_tiles[i] = nullptr;
        }
        g_tile_count = 0;
        return false;
    }
    return true;
}

void releaseTiles() {
    for (uint8_t i = 0; i < g_tile_count; ++i) {
        heap_caps_free(g_tiles[i]);
        g_tiles[i] = nullptr;
    }
    g_tile_count = 0;
}

bool renderTile(uint16_t *tile, int x, int y, int w, int h, uint32_t tick,
                unsigned scene) {
#if defined(VLAB_RETRO_PFX)
    if (scene == kPfxScene) {
#if defined(VLAB_RETRO_PFX_PHASE_CACHE)
        vl::renderRetroParamLabCachedPhases(tile, x, y, w, h, tick, g_pfx_params);
#elif defined(VLAB_RETRO_PFX_SPECIALIZED_BLEND)
        vl::renderRetroParamLabSpecializedBlend(tile, x, y, w, h, tick, g_pfx_params);
#else
        vl::renderRetroParamLab(tile, x, y, w, h, tick, g_pfx_params);
#endif
        return true;
    }
#endif
    vl::renderRetroShowcase(tile, x, y, w, h, tick, scene);
    return true;
}

// Byte-swap one tile in place (rgb565 -> panel swap565). Equivalent to the
// conversion LovyanGFX applies when swap bytes is enabled. Tiles are 32-bit
// aligned heap buffers holding an even number of pixels.
typedef uint32_t __attribute__((__may_alias__)) AliasWord;

inline void swapTileBytes(uint16_t *tile, size_t pixels) {
    AliasWord *word = reinterpret_cast<AliasWord *>(tile);
    for (size_t i = 0; i < pixels / 2; ++i) {
        const uint32_t v = word[i];
        word[i] = ((v & 0x00ff00ffU) << 8) | ((v >> 8) & 0x00ff00ffU);
    }
}

// Complete any frame left in flight by PIPE 1 and close the held transaction.
void flushPipeline() {
    if (g_dma_in_flight) lcd.waitDMA();
    g_dma_in_flight = false;
    if (g_pipe_open) {
        lcd.endWrite();
        g_pipe_open = false;
    }
}

bool renderDisplayedFrameLegacy(unsigned scene, uint32_t tick) {
    lcd.startWrite();
    bool pending = false;
    for (int y = 0; y < kHeight; y += g_rows) {
        const uint8_t index = static_cast<uint8_t>((y / g_rows) & 1);
        if (!renderTile(g_tiles[index], 0, y, kWidth, g_rows, tick, scene)) return false;
        if (pending) lcd.waitDMA();
        lcd.pushImageDMA(0, y, kWidth, g_rows, g_tiles[index]);
        pending = true;
    }
    if (pending) lcd.waitDMA();
    lcd.endWrite();
    return true;
}

bool renderDisplayedFrameFast(unsigned scene, uint32_t tick) {
    const size_t pixels = static_cast<size_t>(kWidth) * g_rows;
    const bool stream = g_transfer == Transfer::Stream;
    if (!g_pipe_open) {
        lcd.startWrite();
        g_pipe_open = true;
    }
    for (int y = 0; y < kHeight; y += g_rows) {
        uint16_t *tile = g_tiles[g_next_buffer];
        if (!renderTile(tile, 0, y, kWidth, g_rows, tick, scene)) return false;
        swapTileBytes(tile, pixels);
        if (g_dma_in_flight) lcd.waitDMA();
        const auto *raw = reinterpret_cast<const lgfx::swap565_t *>(tile);
        if (!stream) {
            lcd.pushImageDMA(0, y, kWidth, g_rows, raw);
        } else {
            if (y == 0) lcd.setAddrWindow(0, 0, kWidth, kHeight);
            lcd.writePixelsDMA(raw, static_cast<int32_t>(pixels));
        }
        g_dma_in_flight = true;
        g_next_buffer ^= 1U;
    }
    if (!g_pipe) flushPipeline();
    return true;
}

bool renderDisplayedFrame(unsigned scene, uint32_t tick) {
#if defined(VLAB_RETRO_PFX)
    const bool pfx_scene = scene == kPfxScene;
#else
    const bool pfx_scene = false;
#endif
    if ((!pfx_scene && scene >= vl::kRetroShowcaseCount) || g_tile_count != 2) return false;
    if (g_transfer == Transfer::Legacy) return renderDisplayedFrameLegacy(scene, tick);
    return renderDisplayedFrameFast(scene, tick);
}

uint32_t hashScene(unsigned scene, uint32_t tick) {
    uint32_t hash = 2166136261U;
    for (int y = 0; y < kHeight; y += kTileRows) {
        vl::renderRetroShowcase(g_tiles[0], 0, y, kWidth, kTileRows, tick, scene);
        for (size_t i = 0; i < kTilePixels; ++i) {
            const uint16_t pixel = g_tiles[0][i];
            hash = (hash ^ static_cast<uint8_t>(pixel)) * 16777619U;
            hash = (hash ^ static_cast<uint8_t>(pixel >> 8)) * 16777619U;
        }
    }
    return hash;
}

void printIdentity() {
    esp_chip_info_t chip{};
    esp_chip_info(&chip);
    Serial.printf("IDENTITY,model=%s,revision=%u,cores=%u,cpu_mhz=%u,flash_bytes=%llu,flash_hz=%u,psram_api_bytes=%llu,psram_init=not_requested,display=ILI9341,rotation=landscape-5,spi_host=SPI2,sclk=14,mosi=13,miso=12,dc=2,cs=15,write_hz=%u,read_hz=%u,profile=graphics-only,opt=%s,idf=%s\n",
                  ESP.getChipModel(), static_cast<unsigned>(chip.revision),
                  static_cast<unsigned>(chip.cores), static_cast<unsigned>(ESP.getCpuFreqMHz()),
                  static_cast<unsigned long long>(ESP.getFlashChipSize()),
                  static_cast<unsigned>(ESP.getFlashChipSpeed()),
                  static_cast<unsigned long long>(ESP.getPsramSize()),
                  kWriteHz, kReadHz, kOptimization, esp_get_idf_version());
    Serial.printf("PROVENANCE,source_digest=%s,sketch_md5=%s,build=%s %s\n",
                  VLAB_SOURCE_DIGEST, ESP.getSketchMD5().c_str(), __DATE__, __TIME__);
    Serial.flush();
}

void runMemory() {
    Serial.println("BEGIN,MEMORY");
    const uint32_t free_now = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    const uint32_t largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    void *probe = heap_caps_malloc(65536, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT);
    Serial.printf("HEAP,internal-dma,free=%lu,largest=%lu,min_free=%lu,tile_bytes=%lu,tile_count=%u,probe_bytes=%u,probe_ok=%u,probe_dma=%u,psram=%llu\n",
                  static_cast<unsigned long>(free_now), static_cast<unsigned long>(largest),
                  static_cast<unsigned long>(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
                  static_cast<unsigned long>(kMaxTilePixels * sizeof(uint16_t)),
                  static_cast<unsigned>(g_tile_count), probe ? 65536U : 0U, probe ? 1U : 0U,
                  probe && esp_ptr_dma_capable(probe) ? 1U : 0U,
                  static_cast<unsigned long long>(ESP.getPsramSize()));
    if (probe) heap_caps_free(probe);
    Serial.printf("HEAP_INTEGRITY,all=%u\n", heap_caps_check_integrity_all(true));
    Serial.println("END,MEMORY");
}

void runSelfTest() {
    Serial.println("BEGIN,SELFTEST");
    if (g_tile_count != 2) {
        Serial.println("SELFTEST_RESULT,FAIL,reason=dma_tile_allocation");
        Serial.println("END,SELFTEST");
        return;
    }
    bool okay = true;
    for (unsigned scene = 0; scene < vl::kRetroShowcaseCount; ++scene) {
        const uint32_t first = hashScene(scene, 17);
        const uint32_t replay = hashScene(scene, 17);
        const uint32_t next = hashScene(scene, 18);
        const bool scene_ok = first == replay && first != 0 && first != next;
        okay = okay && scene_ok;
        const auto *info = vl::retroShowcaseInfo(scene);
        Serial.printf("SHOWCASE_CHECK,id=%u,name=%s,hash=%08lx,next_hash=%08lx,repeat_ok=%u,motion_ok=%u\n",
                      scene, info ? info->name : "unknown",
                      static_cast<unsigned long>(first), static_cast<unsigned long>(next),
                      (first == replay && first != 0) ? 1U : 0U, first != next ? 1U : 0U);
    }
    Serial.printf("SELFTEST_RESULT,%s,scenes=%u,heap_ok=%u\n", okay ? "PASS" : "FAIL",
                  vl::kRetroShowcaseCount, heap_caps_check_integrity_all(true) ? 1U : 0U);
    Serial.println("END,SELFTEST");
}

uint32_t percentile(const uint32_t *values, size_t count, unsigned pct) {
    uint32_t sorted[kSamples * kRepetitions];
    if (count > kSamples * kRepetitions) return 0;
    memcpy(sorted, values, count * sizeof(uint32_t));
    std::sort(sorted, sorted + count);
    const size_t rank = (count * pct + 99U) / 100U;
    return sorted[rank ? rank - 1U : 0U];
}

#if defined(VLAB_RETRO_PFX)
void printPfxTupleFields() {
    Serial.printf("phase=%u,speed=%u,hue=%u,scale_q8=%u,layers=%u,blend=%u,detail=%u,tuple=%08lx",
                  static_cast<unsigned>(g_pfx_params.phase),
                  static_cast<unsigned>(g_pfx_params.speed),
                  static_cast<unsigned>(g_pfx_params.hue),
                  static_cast<unsigned>(g_pfx_params.scale_q8),
                  static_cast<unsigned>(g_pfx_params.layers),
                  static_cast<unsigned>(g_pfx_params.blend),
                  static_cast<unsigned>(g_pfx_params.detail),
                  static_cast<unsigned long>(vl::retroParamLabTupleHash(g_pfx_params)));
}

uint32_t hashPfxFrame(uint32_t tick) {
    uint32_t hash = 2166136261U;
    for (int y = 0; y < kHeight; y += kMaxTileRows) {
        renderTile(g_tiles[0], 0, y, kWidth, kMaxTileRows, tick, kPfxScene);
        for (size_t i = 0; i < kMaxTilePixels; ++i) {
            const uint16_t pixel = g_tiles[0][i];
            hash = (hash ^ static_cast<uint8_t>(pixel)) * 16777619U;
            hash = (hash ^ static_cast<uint8_t>(pixel >> 8)) * 16777619U;
        }
    }
    return hash;
}

void runPfxBench(unsigned samples) {
    if (g_tile_count != 2 || samples < 3 || samples > kSamples * kRepetitions) {
        Serial.println("ERROR,PFX_BENCH,frames_range=3..120");
        Serial.println("END,PFX");
        return;
    }
    g_live = false;
    g_gallery = false;
    uint32_t render_us[kSamples * kRepetitions];
    uint32_t interval_us[kSamples * kRepetitions];
    uint32_t frame = 0;
    flushPipeline();
    for (unsigned warm = 0; warm < 3; ++warm)
        renderDisplayedFrame(kPfxScene, frame++);
    int64_t previous_done = esp_timer_get_time();
    for (unsigned sample = 0; sample < samples; ++sample) {
        const int64_t begin = esp_timer_get_time();
        renderDisplayedFrame(kPfxScene, frame++);
        const int64_t rendered = esp_timer_get_time();
        render_us[sample] = static_cast<uint32_t>(rendered - begin);
        yield();
        const int64_t done = esp_timer_get_time();
        interval_us[sample] = static_cast<uint32_t>(done - previous_done);
        previous_done = done;
    }
    flushPipeline();
    const uint32_t frame_tick = samples + 2U;
    const uint32_t frame_hash = hashPfxFrame(frame_tick);
    const uint32_t tuple_hash = vl::retroParamLabTupleHash(g_pfx_params);
    for (unsigned sample = 0; sample < samples; ++sample)
        Serial.printf("PFX_SAMPLE,index=%u,render_us=%lu,interval_us=%lu,tuple=%08lx\n",
                      sample, static_cast<unsigned long>(render_us[sample]),
                      static_cast<unsigned long>(interval_us[sample]),
                      static_cast<unsigned long>(tuple_hash));
    const uint32_t render_p50 = percentile(render_us, samples, 50);
    const uint32_t render_p95 = percentile(render_us, samples, 95);
    const uint32_t interval_p50 = percentile(interval_us, samples, 50);
    const uint32_t interval_p95 = percentile(interval_us, samples, 95);
    const uint32_t heap_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    const uint32_t heap_largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    const uint32_t heap_min_free = heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    const unsigned heap_integrity = heap_caps_check_integrity_all(false) ? 1U : 0U;
    Serial.printf("PFX_BENCH,frames=%u,warmups=3,render_p50_us=%lu,render_p95_us=%lu,interval_p50_us=%lu,interval_p95_us=%lu,fps_p95_x100=%lu,frame_tick=%lu,frame_hash=%08lx,heap_free=%lu,heap_largest=%lu,heap_min_free=%lu,heap_integrity=%u,",
                  samples, static_cast<unsigned long>(render_p50),
                  static_cast<unsigned long>(render_p95),
                  static_cast<unsigned long>(interval_p50),
                  static_cast<unsigned long>(interval_p95),
                  interval_p95 ? static_cast<unsigned long>(100000000ULL / interval_p95) : 0UL,
                  static_cast<unsigned long>(frame_tick),
                  static_cast<unsigned long>(frame_hash),
                  static_cast<unsigned long>(heap_free),
                  static_cast<unsigned long>(heap_largest),
                  static_cast<unsigned long>(heap_min_free), heap_integrity);
    printPfxTupleFields();
    Serial.println();
    Serial.println("END,PFX");
}
#endif

void benchGroup(unsigned first_scene, unsigned scene_count) {
    const auto *first_info = vl::retroShowcaseInfo(first_scene);
    const uint8_t target = first_info ? first_info->target_fps : 0;
    if (g_tile_count != 2 || !target) { Serial.printf("ERROR,BENCH%u,dma_tile_allocation\n", target); return; }
    uint32_t render_us[kSamples * kRepetitions];
    uint32_t interval_us[kSamples * kRepetitions];
    flushPipeline();
    Serial.printf("BEGIN,BENCH%u,scenes=%u,rows=%d,samples=%d,repetitions=%d,warmups=3,frame_timing=%s,interval_timing=task_yield,target_p95_us=%lu,transfer=%s,pipe=%u\n",
                  target, scene_count, g_rows, kSamples, kRepetitions,
                  g_pipe && g_transfer != Transfer::Legacy ? "render_plus_dma_submit_pipelined" : "render_plus_dma_wait",
                  static_cast<unsigned long>(1000000U / target), transferName(g_transfer),
                  g_pipe && g_transfer != Transfer::Legacy ? 1U : 0U);
    for (unsigned scene = first_scene; scene < first_scene + scene_count; ++scene) {
        size_t count = 0;
        uint32_t frame = 0;
        for (int rep = 0; rep < kRepetitions; ++rep) {
            for (int warm = 0; warm < 3; ++warm) renderDisplayedFrame(scene, frame++);
            int64_t previous_done = esp_timer_get_time();
            for (int sample = 0; sample < kSamples; ++sample) {
                const int64_t begin = esp_timer_get_time();
                renderDisplayedFrame(scene, frame++);
                const int64_t rendered = esp_timer_get_time();
                render_us[count] = static_cast<uint32_t>(rendered - begin);
                yield();
                const int64_t done = esp_timer_get_time();
                interval_us[count] = static_cast<uint32_t>(done - previous_done);
                previous_done = done;
                ++count;
            }
        }
        flushPipeline();
        const uint32_t render_p50 = percentile(render_us, count, 50);
        const uint32_t render_p95 = percentile(render_us, count, 95);
        const uint32_t interval_p50 = percentile(interval_us, count, 50);
        const uint32_t interval_p95 = percentile(interval_us, count, 95);
        const bool pass = static_cast<uint64_t>(interval_p95) * target <= 1000000ULL;
        const auto *info = vl::retroShowcaseInfo(scene);
        Serial.printf("BENCH_RESULT,target=%u,id=%u,name=%s,render_p50_us=%lu,render_p95_us=%lu,interval_p50_us=%lu,interval_p95_us=%lu,fps_p50_x100=%lu,fps_p95_x100=%lu,target_pass_p95=%u\n",
                      static_cast<unsigned>(target), scene, info ? info->name : "unknown",
                      static_cast<unsigned long>(render_p50), static_cast<unsigned long>(render_p95),
                      static_cast<unsigned long>(interval_p50), static_cast<unsigned long>(interval_p95),
                      interval_p50 ? static_cast<unsigned long>(100000000ULL / interval_p50) : 0UL,
                      interval_p95 ? static_cast<unsigned long>(100000000ULL / interval_p95) : 0UL, pass ? 1U : 0U);
    }
    Serial.printf("BENCH_HEAP,free=%lu,largest=%lu,min_free=%lu,integrity=%u\n",
                  static_cast<unsigned long>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
                  static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
                  static_cast<unsigned long>(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
                  heap_caps_check_integrity_all(true) ? 1U : 0U);
    Serial.printf("END,BENCH%u\n", target);
}

bool parseSceneToken(char *token, unsigned *scene) {
    if (!token || !scene) return false;
    char *end = nullptr;
    const unsigned long numeric = strtoul(token, &end, 10);
    if (end != token && *end == '\0' && numeric < vl::kRetroShowcaseCount) {
        *scene = static_cast<unsigned>(numeric);
        return true;
    }
    const int parsed = vl::parseRetroShowcase(token);
    if (parsed < 0) return false;
    *scene = static_cast<unsigned>(parsed);
    return true;
}

void runSnapshot(char *args) {
    if (g_tile_count != 2) { Serial.println("ERROR,SNAP,dma_tile_allocation"); return; }
    while (*args == ' ' || *args == '\t') ++args;
    char *token = args;
    while (*args && *args != ' ' && *args != '\t') ++args;
    if (*args) *args++ = '\0';
    unsigned scene = 0;
#if defined(VLAB_RETRO_PFX)
    const bool pfx_scene = strcasecmp(token, "pfx") == 0;
    if (pfx_scene) scene = kPfxScene;
    else if (!parseSceneToken(token, &scene)) { Serial.println("ERROR,SNAP,unknown_scene"); return; }
#else
    const bool pfx_scene = false;
    if (!parseSceneToken(token, &scene)) { Serial.println("ERROR,SNAP,unknown_scene"); return; }
#endif
    while (*args == ' ' || *args == '\t') ++args;
    uint32_t tick = 17;
    if (*args) {
        char *end = nullptr;
        const unsigned long value = strtoul(args, &end, 10);
        if (end == args || *end || value > UINT32_MAX) { Serial.println("ERROR,SNAP,tick_uint32_required"); return; }
        tick = static_cast<uint32_t>(value);
    }
    g_live = false;
    renderDisplayedFrame(scene, tick);
    flushPipeline();
    if (pfx_scene) {
        Serial.printf("BEGIN,SNAP,scene=pfx,frame=%lu,width=320,height=240,orientation=landscape,rotation=5,format=rgb565,source=lcd-gram,",
                      static_cast<unsigned long>(tick));
        printPfxTupleFields();
        Serial.println();
    } else {
        const auto *info = vl::retroShowcaseInfo(scene);
        Serial.printf("BEGIN,SNAP,scene=%s,frame=%lu,width=320,height=240,orientation=landscape,rotation=5,format=rgb565,source=lcd-gram\n",
                      info->name, static_cast<unsigned long>(tick));
    }
    uint32_t hash = 2166136261U;
    char row[kWidth * 4 + 1];
    const char hex[] = "0123456789abcdef";
    for (int y = 0; y < kHeight; ++y) {
        lcd.readRect(0, y, kWidth, 1, g_tiles[0]);
        for (int x = 0; x < kWidth; ++x) {
            const uint16_t pixel = g_tiles[0][x];
            hash = (hash ^ static_cast<uint8_t>(pixel)) * 16777619U;
            hash = (hash ^ static_cast<uint8_t>(pixel >> 8)) * 16777619U;
            for (int nibble = 0; nibble < 4; ++nibble)
                row[x * 4 + nibble] = hex[(pixel >> (12 - nibble * 4)) & 15];
        }
        row[kWidth * 4] = '\0';
        Serial.printf("LCDROW,%d,%s\n", y, row);
        delay(1);
    }
    Serial.printf("SNAP_RESULT,PASS,rows=%d,pixels=%d,fnv32=%08lx\n", kHeight, kWidth * kHeight,
                  static_cast<unsigned long>(hash));
    Serial.println("END,SNAP");
}

#if defined(VLAB_RETRO_PFX)
char *nextPfxToken(char **cursor) {
    if (!cursor || !*cursor) return nullptr;
    while (**cursor == ' ' || **cursor == '\t') ++*cursor;
    if (!**cursor) return nullptr;
    char *token = *cursor;
    while (**cursor && **cursor != ' ' && **cursor != '\t') ++*cursor;
    if (**cursor) *(*cursor)++ = '\0';
    return token;
}

bool parsePfxUnsigned(const char *token, unsigned long *value) {
    if (!token || !*token || !value || *token == '-') return false;
    char *end = nullptr;
    const unsigned long parsed = strtoul(token, &end, 10);
    if (end == token || *end) return false;
    *value = parsed;
    return true;
}

void pfxEnd() { Serial.println("END,PFX"); }

void pfxAck(const char *action) {
    Serial.printf("OK,PFX_%s,active=%u,tick=%lu,", action,
                  (g_live && g_live_scene == kPfxScene) ? 1U : 0U,
                  static_cast<unsigned long>(g_live_tick));
    printPfxTupleFields();
    Serial.println();
}

void handlePfxCommand(char *args) {
    char *cursor = args;
    char *operation = nextPfxToken(&cursor);
    if (!operation) {
        Serial.println("ERROR,PFX,expected=STATUS|SET|START|STOP|BENCH");
        pfxEnd();
        return;
    }
    if (strcasecmp(operation, "STATUS") == 0) {
        if (nextPfxToken(&cursor)) {
            Serial.println("ERROR,PFX_STATUS,unexpected_argument");
        } else {
            Serial.printf("PFX_STATUS,active=%u,tick=%lu,",
                          (g_live && g_live_scene == kPfxScene) ? 1U : 0U,
                          static_cast<unsigned long>(g_live_tick));
            printPfxTupleFields();
            Serial.println();
        }
        pfxEnd();
        return;
    }
    if (strcasecmp(operation, "SET") == 0) {
        char *name = nextPfxToken(&cursor);
        char *value_token = nextPfxToken(&cursor);
        unsigned long value = 0;
        if (!name || !value_token || nextPfxToken(&cursor) || !parsePfxUnsigned(value_token, &value)) {
            Serial.println("ERROR,PFX_SET,expected=name,value");
            pfxEnd();
            return;
        }
        vl::RetroParamLabParams candidate = g_pfx_params;
        unsigned long min_value = 0, max_value = 0;
        if (strcasecmp(name, "phase") == 0) {
            min_value = 0; max_value = 65535;
            if (value <= max_value) candidate.phase = static_cast<uint16_t>(value);
        } else if (strcasecmp(name, "speed") == 0) {
            min_value = 0; max_value = 8;
            if (value <= max_value) candidate.speed = static_cast<uint8_t>(value);
        } else if (strcasecmp(name, "hue") == 0) {
            min_value = 0; max_value = 255;
            if (value <= max_value) candidate.hue = static_cast<uint8_t>(value);
        } else if (strcasecmp(name, "scale_q8") == 0) {
            min_value = 64; max_value = 1024;
            if (value >= min_value && value <= max_value) candidate.scale_q8 = static_cast<uint16_t>(value);
        } else if (strcasecmp(name, "layers") == 0) {
            min_value = 1; max_value = 8;
            if (value >= min_value && value <= max_value) candidate.layers = static_cast<uint8_t>(value);
        } else if (strcasecmp(name, "blend") == 0) {
            min_value = 0; max_value = 3;
            if (value <= max_value) candidate.blend = static_cast<uint8_t>(value);
        } else if (strcasecmp(name, "detail") == 0) {
            min_value = 1; max_value = 4;
            if (value >= min_value && value <= max_value) candidate.detail = static_cast<uint8_t>(value);
        } else {
            Serial.println("ERROR,PFX_SET,unknown_name");
            pfxEnd();
            return;
        }
        if (value < min_value || value > max_value) {
            Serial.printf("ERROR,PFX_SET,name=%s,range=%lu..%lu\n", name, min_value, max_value);
            pfxEnd();
            return;
        }
        g_pfx_params = candidate;  // Commit only after the full command validates.
        Serial.printf("OK,PFX_SET,name=%s,value=%lu,", name, value);
        printPfxTupleFields();
        Serial.println();
        pfxEnd();
        return;
    }
    if (strcasecmp(operation, "START") == 0) {
        if (nextPfxToken(&cursor)) {
            Serial.println("ERROR,PFX_START,unexpected_argument");
        } else if (g_tile_count != 2) {
            Serial.println("ERROR,PFX_START,dma_tile_allocation");
        } else {
            g_gallery = false;
            g_live_scene = kPfxScene;
            g_live_tick = 0;
            g_live = true;
            pfxAck("START");
        }
        pfxEnd();
        return;
    }
    if (strcasecmp(operation, "STOP") == 0) {
        if (nextPfxToken(&cursor)) {
            Serial.println("ERROR,PFX_STOP,unexpected_argument");
        } else {
            if (g_live && g_live_scene == kPfxScene) g_live = false;
            pfxAck("STOP");
        }
        pfxEnd();
        return;
    }
    if (strcasecmp(operation, "BENCH") == 0) {
        char *frames_token = nextPfxToken(&cursor);
        unsigned long frames = 0;
        if (!frames_token || nextPfxToken(&cursor) || !parsePfxUnsigned(frames_token, &frames) ||
            frames < 3 || frames > kSamples * kRepetitions) {
            Serial.println("ERROR,PFX_BENCH,frames_range=3..120");
            pfxEnd();
            return;
        }
        runPfxBench(static_cast<unsigned>(frames));
        return;
    }
    Serial.println("ERROR,PFX,expected=STATUS|SET|START|STOP|BENCH");
    pfxEnd();
}
#endif

void handleCommand(char *line) {
    while (*line == ' ' || *line == '\t') ++line;
    if (!*line) return;
    // Every command first completes a frame left in flight by PIPE 1, so no
    // command can reuse a tile buffer while DMA still reads it.
    flushPipeline();
    if (strcasecmp(line, "STOP") == 0) {
        g_live = false;
        g_gallery = false;
        flushPipeline();
        lcd.fillScreen(0x0000);
        Serial.println("OK,STOP,idle");
        return;
    }
    if (strcasecmp(line, "ID") == 0) { printIdentity(); return; }
#if defined(VLAB_RETRO_PFX)
    if (strncasecmp(line, "PFX", 3) == 0 && (line[3] == '\0' || line[3] == ' ' || line[3] == '\t')) {
        handlePfxCommand(line + 3);
        return;
    }
#endif
    if (strncasecmp(line, "XFER", 4) == 0 || strncasecmp(line, "ROWS", 4) == 0 ||
        strncasecmp(line, "PIPE", 4) == 0) {
        const bool xfer = strncasecmp(line, "XFER", 4) == 0;
        const bool rows = strncasecmp(line, "ROWS", 4) == 0;
        const char *marker = xfer ? "XFER" : (rows ? "ROWS" : "PIPE");
        char *arg = line + 4;
        while (*arg == ' ' || *arg == '\t') ++arg;
        bool okay = true;
        flushPipeline();
        if (*arg) {
            if (xfer) {
                if (strcasecmp(arg, "legacy") == 0) g_transfer = Transfer::Legacy;
                else if (strcasecmp(arg, "direct") == 0) g_transfer = Transfer::Direct;
                else if (strcasecmp(arg, "stream") == 0) g_transfer = Transfer::Stream;
                else okay = false;
            } else if (rows) {
                const int value = atoi(arg);
                if (value == 4 || value == 8 || value == 16) g_rows = value;
                else okay = false;
            } else {
                if (strcmp(arg, "0") == 0) g_pipe = false;
                else if (strcmp(arg, "1") == 0) g_pipe = true;
                else okay = false;
            }
        }
        if (okay) {
            Serial.printf("OK,%s,transfer=%s,rows=%d,pipe=%u,pipe_effective=%u\n", marker,
                          transferName(g_transfer), g_rows, g_pipe ? 1U : 0U,
                          g_pipe && g_transfer != Transfer::Legacy ? 1U : 0U);
        } else {
            Serial.printf("ERROR,%s,expected=%s\n", marker,
                          xfer ? "legacy|direct|stream" : (rows ? "4|8|16" : "0|1"));
        }
        Serial.printf("END,%s\n", marker);
        return;
    }
    if (strcasecmp(line, "MEM") == 0) { runMemory(); return; }
    if (strcasecmp(line, "SELFTEST") == 0) { runSelfTest(); return; }
    if (strcasecmp(line, "LIST") == 0) {
        Serial.printf("SHOWCASE_LIST,count=%u,width=%d,height=%d,format=rgb565\n", vl::kRetroShowcaseCount, kWidth, kHeight);
        for (unsigned i = 0; i < vl::kRetroShowcaseCount; ++i) {
            const auto *info = vl::retroShowcaseInfo(i);
            Serial.printf("SCENE,id=%u,name=%s,target_fps=%u\n", i, info->name, info->target_fps);
        }
        Serial.println("END,LIST");
        return;
    }
    if (strncasecmp(line, "DEMO ", 5) == 0) {
        if (g_tile_count != 2) { Serial.println("ERROR,DEMO,dma_tile_allocation"); return; }
        char *token = line + 5;
        while (*token == ' ' || *token == '\t') ++token;
        if (strcasecmp(token, "gallery24") == 0 || strcasecmp(token, "gallery30") == 0 ||
            strcasecmp(token, "gallery32") == 0
#if defined(VLAB_RETRO_CATALOG)
            || strcasecmp(token, "gallery18") == 0 || strcasecmp(token, "gallery26") == 0 ||
            strcasecmp(token, "gallery108") == 0 || strcasecmp(token, "gallery140") == 0
#endif
#if defined(VLAB_RETRO_HQ)
            || strcasecmp(token, "galleryhq30") == 0 || strcasecmp(token, "galleryhq16") == 0 ||
            strcasecmp(token, "galleryhq") == 0 || strcasecmp(token, "galleryhq32") == 0
#endif
        ) {
            g_gallery = true;
            g_live = true;
            g_live_tick = 0;
            g_gallery_start = esp_timer_get_time();
#if defined(VLAB_RETRO_CATALOG)
            if (strcasecmp(token, "gallery18") == 0) {
                g_gallery_first = 32U; g_gallery_count = 36U;
            } else if (strcasecmp(token, "gallery26") == 0) {
                g_gallery_first = 68U; g_gallery_count = 36U;
            } else if (strcasecmp(token, "gallery32") == 0) {
                g_gallery_first = 104U; g_gallery_count = 36U;
            } else if (strcasecmp(token, "gallery108") == 0) {
                g_gallery_first = 32U; g_gallery_count = 108U;
            } else if (strcasecmp(token, "gallery140") == 0) {
                g_gallery_first = 0U; g_gallery_count = 140U;
#if defined(VLAB_RETRO_HQ)
            } else if (strcasecmp(token, "galleryhq30") == 0) {
                g_gallery_first = vl::kRetroHq30First; g_gallery_count = 24U;
            } else if (strcasecmp(token, "galleryhq16") == 0) {
                g_gallery_first = vl::kRetroHq16First; g_gallery_count = 24U;
            } else if (strcasecmp(token, "galleryhq32") == 0) {
                g_gallery_first = vl::kRetroHq32First; g_gallery_count = 24U;
            } else if (strcasecmp(token, "galleryhq") == 0) {
                g_gallery_first = vl::kRetroHq30First; g_gallery_count = 48U;
#endif
            } else if (strcasecmp(token, "gallery30") == 0) {
                g_gallery_first = 16U; g_gallery_count = 16U;
            } else {
                g_gallery_first = 0U; g_gallery_count = 16U;
            }
#else
            g_gallery_first = strcasecmp(token, "gallery30") == 0 ? 16U : 0U;
            g_gallery_count = strcasecmp(token, "gallery32") == 0 ? 32U : 16U;
#endif
            Serial.printf("OK,DEMO,gallery=%s,scenes=%u,seconds_per_scene=2.5\n", token, g_gallery_count);
            return;
        }
        unsigned scene = 0;
        if (!parseSceneToken(token, &scene)) { Serial.println("ERROR,DEMO,unknown_scene"); return; }
        g_live_scene = scene;
        g_live_tick = 0;
        g_gallery = false;
        g_live = true;
        const auto *info = vl::retroShowcaseInfo(scene);
        Serial.printf("OK,DEMO,id=%u,name=%s,target_fps=%u\n", scene, info->name, info->target_fps);
        return;
    }
    if (strncasecmp(line, "SNAP ", 5) == 0) { runSnapshot(line + 5); return; }
    if (strcasecmp(line, "BENCH24") == 0) { g_live = false; benchGroup(0, 16); return; }
    if (strcasecmp(line, "BENCH30") == 0) { g_live = false; benchGroup(16, 16); return; }
#if defined(VLAB_RETRO_CATALOG)
    if (strcasecmp(line, "BENCH18") == 0) { g_live = false; benchGroup(32, 36); return; }
    if (strcasecmp(line, "BENCH26") == 0) { g_live = false; benchGroup(68, 36); return; }
    if (strcasecmp(line, "BENCH108") == 0) {
        g_live = false; g_gallery = false;
        benchGroup(32, 36); benchGroup(68, 36); benchGroup(104, 36);
        Serial.println("END,BENCH108"); return;
    }
    if (strcasecmp(line, "BENCH140") == 0) {
        g_live = false; g_gallery = false;
        benchGroup(0, 16); benchGroup(16, 16); benchGroup(32, 36);
        benchGroup(68, 36); benchGroup(104, 36);
        Serial.println("END,BENCH140"); return;
    }
    if (strcasecmp(line, "BENCH32") == 0) {
        g_live = false; g_gallery = false; benchGroup(104, 36);
        Serial.println("END,BENCH32"); return;
    }
#if defined(VLAB_RETRO_HQ)
    if (strcasecmp(line, "BENCHHQ30") == 0) {
        g_live = false; g_gallery = false; benchGroup(vl::kRetroHq30First, 24);
        Serial.println("END,BENCHHQ30"); return;
    }
    if (strcasecmp(line, "BENCHHQ16") == 0) {
        g_live = false; g_gallery = false; benchGroup(vl::kRetroHq16First, 24);
        Serial.println("END,BENCHHQ16"); return;
    }
    if (strcasecmp(line, "BENCHHQ32") == 0) {
        g_live = false; g_gallery = false; benchGroup(vl::kRetroHq32First, 24);
        Serial.println("END,BENCHHQ32"); return;
    }
    if (strcasecmp(line, "BENCHHQ") == 0) {
        g_live = false; g_gallery = false;
        benchGroup(vl::kRetroHq30First, 24); benchGroup(vl::kRetroHq16First, 24);
        Serial.println("END,BENCHHQ"); return;
    }
#endif
#else
    if (strcasecmp(line, "BENCH32") == 0) {
        g_live = false;
        g_gallery = false;
        benchGroup(0, 16);
        benchGroup(16, 16);
        Serial.println("END,BENCH32");
        return;
    }
#endif
    Serial.println("ERROR,COMMAND,unknown");
}

void readSerialCommands() {
    while (Serial.available()) {
        const char c = static_cast<char>(Serial.read());
        if (c == '\r') continue;
        if (c == '\n') {
            g_line[g_line_length] = '\0';
            handleCommand(g_line);
            g_line_length = 0;
        } else if (g_line_length + 1U < sizeof(g_line)) {
            g_line[g_line_length++] = c;
        }
    }
}
}  // namespace

void setup() {
    pinMode(21, OUTPUT);
    digitalWrite(21, HIGH);
    Serial.begin(115200);
    Serial.setTimeout(5);
    delay(100);
    lcd.init();
    lcd.initDMA();
    lcd.setSwapBytes(true);
    lcd.setColorDepth(16);
    lcd.setRotation(5);
    lcd.setBrightness(255);
    allocateTiles();
    lcd.fillScreen(0x0000);
    Serial.println("RETRO_SHOWCASE,profile=graphics-only,audio=0,network=0,scaled=0,overlay=0");
    printIdentity();
    Serial.printf("DISPLAY_READY,width=%d,height=%d,rows=%d,tile_count=%u,tile_bytes=%lu,transfer=%s,pipe=%u\n",
                  lcd.width(), lcd.height(), g_rows, static_cast<unsigned>(g_tile_count),
                  static_cast<unsigned long>(kMaxTilePixels * sizeof(uint16_t)),
                  transferName(g_transfer), g_pipe ? 1U : 0U);
    if (g_tile_count != 2) Serial.println("ERROR,DISPLAY,dma_tile_allocation");
    Serial.println("READY");
}

void loop() {
    readSerialCommands();
    if (g_live) {
        unsigned scene = g_live_scene;
        if (g_gallery && g_gallery_count) {
            const uint32_t slot = static_cast<uint32_t>((esp_timer_get_time() - g_gallery_start) / 2500000LL);
            scene = g_gallery_first + slot % g_gallery_count;
        }
        renderDisplayedFrame(scene, g_live_tick++);
        yield();
    }
}
