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

namespace {
constexpr int kWidth = 320;
constexpr int kHeight = 240;
#ifndef VLAB_RETRO_TILE_ROWS
#define VLAB_RETRO_TILE_ROWS 4
#endif
constexpr int kTileRows = VLAB_RETRO_TILE_ROWS;
static_assert(kTileRows == 4 || kTileRows == 8 || kTileRows == 16,
              "supported DMA tile heights are 4, 8, and 16 rows");
constexpr int kSamples = 40;
constexpr int kRepetitions = 3;
constexpr uint32_t kWriteHz = 40000000;
constexpr uint32_t kReadHz = 4000000;
constexpr size_t kTilePixels = static_cast<size_t>(kWidth) * kTileRows;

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
size_t g_line_length = 0;

#ifdef VLAB_OPT_O3
constexpr const char *kOptimization = "O3";
#else
constexpr const char *kOptimization = "O2";
#endif

bool allocateTiles() {
    for (uint8_t i = 0; i < 2; ++i) {
        g_tiles[i] = static_cast<uint16_t *>(heap_caps_malloc(
            kTilePixels * sizeof(uint16_t),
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

bool renderDisplayedFrame(unsigned scene, uint32_t tick) {
    if (scene >= vl::kRetroShowcaseCount || g_tile_count != 2) return false;
    lcd.startWrite();
    bool pending = false;
    for (int y = 0; y < kHeight; y += kTileRows) {
        const uint8_t index = static_cast<uint8_t>((y / kTileRows) & 1);
        vl::renderRetroShowcase(g_tiles[index], 0, y, kWidth, kTileRows, tick, scene);
        if (pending) lcd.waitDMA();
        lcd.pushImageDMA(0, y, kWidth, kTileRows, g_tiles[index]);
        pending = true;
    }
    if (pending) lcd.waitDMA();
    lcd.endWrite();
    return true;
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
                  static_cast<unsigned long>(kTilePixels * sizeof(uint16_t)),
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

void benchGroup(unsigned first_scene, unsigned scene_count) {
    const auto *first_info = vl::retroShowcaseInfo(first_scene);
    const uint8_t target = first_info ? first_info->target_fps : 0;
    if (g_tile_count != 2 || !target) { Serial.printf("ERROR,BENCH%u,dma_tile_allocation\n", target); return; }
    uint32_t render_us[kSamples * kRepetitions];
    uint32_t interval_us[kSamples * kRepetitions];
    Serial.printf("BEGIN,BENCH%u,scenes=%u,rows=%d,samples=%d,repetitions=%d,warmups=3,frame_timing=render_plus_dma_wait,interval_timing=task_yield,target_p95_us=%lu\n",
                  target, scene_count, kTileRows, kSamples, kRepetitions,
                  static_cast<unsigned long>(1000000U / target));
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
    if (!parseSceneToken(token, &scene)) { Serial.println("ERROR,SNAP,unknown_scene"); return; }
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
    const auto *info = vl::retroShowcaseInfo(scene);
    Serial.printf("BEGIN,SNAP,scene=%s,frame=%lu,width=320,height=240,orientation=landscape,rotation=5,format=rgb565,source=lcd-gram\n",
                  info->name, static_cast<unsigned long>(tick));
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

void handleCommand(char *line) {
    while (*line == ' ' || *line == '\t') ++line;
    if (!*line) return;
    if (strcasecmp(line, "STOP") == 0) {
        g_live = false;
        g_gallery = false;
        lcd.fillScreen(0x0000);
        Serial.println("OK,STOP,idle");
        return;
    }
    if (strcasecmp(line, "ID") == 0) { printIdentity(); return; }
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
    Serial.printf("DISPLAY_READY,width=%d,height=%d,rows=%d,tile_count=%u,tile_bytes=%lu\n",
                  lcd.width(), lcd.height(), kTileRows, static_cast<unsigned>(g_tile_count),
                  static_cast<unsigned long>(kTilePixels * sizeof(uint16_t)));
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
