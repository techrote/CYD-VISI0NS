// Included in the authenticated Retro Catalog #18 transport harness only.
namespace trial = visions::board::lcd_trial;
// Keep a successful exact probe for this power session on the dedicated worker.
trial::Guard retro_clock{true};
bool retro_dual = false;
TaskHandle_t retro_worker = nullptr;
SemaphoreHandle_t retro_done = nullptr;
struct RetroJob { uint16_t* data; int y, height; uint32_t tick; unsigned scene; };
RetroJob retro_job{};
std::atomic<bool> retro_job_ready{false};

void retroWorker(void*) {
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        if (retro_job_ready.exchange(false, std::memory_order_acquire)) {
            const auto job = retro_job;
            vl::renderRetroShowcase(job.data, 0, job.y, kWidth, job.height, job.tick, job.scene);
            xSemaphoreGive(retro_done);
        }
    }
}
bool enableRetroWorker() {
    if (retro_worker) return true;
    if (xPortGetCoreID() == 0) return false; // Do not label same-core work dual.
    retro_done = xSemaphoreCreateBinary();
    if (!retro_done) return false;
    if (xTaskCreatePinnedToCore(retroWorker, "retro-rows", 3072, nullptr, 1, &retro_worker, 0) != pdPASS) {
        vSemaphoreDelete(retro_done); retro_done = nullptr; return false;
    }
    return true;
}
void renderTrialTile(uint16_t* dst, int x, int y, int w, int h, uint32_t tick, unsigned scene) {
    if (!retro_dual || h < 2 || x != 0 || w != kWidth) {
        vl::renderRetroShowcase(dst, x, y, w, h, tick, scene);
        return;
    }
    const int split = h / 2;
    retro_job = { dst + split * w, y + split, h - split, tick, scene };
    retro_job_ready.store(true, std::memory_order_release);
    xTaskNotifyGive(retro_worker);
    vl::renderRetroShowcase(dst, 0, y, w, split, tick, scene);
    xSemaphoreTake(retro_done, portMAX_DELAY);
}

void retroSetClock(unsigned hz) {
    flushPipeline(); // Preserve write ownership and force a new clock transaction.
    lcd.setWriteClock(hz);
}
bool retroClockExpired() {
    if (!retro_clock.expired(millis())) return false;
    retro_clock.restore(); retroSetClock(trial::kReferenceHz);
    Serial.println("LCD_CLOCK,write_hz=40000000,reason=lease-expired");
    return true;
}
uint32_t retroGramErrors(unsigned phase, uint32_t& write_us) {
    if (g_tile_count != 2) return trial::kNotRun;
    flushPipeline();
    constexpr int rows = 16;
    const uint32_t start = micros();
    lcd.startWrite();
    lcd.setAddrWindow(0, 0, kWidth, kHeight);
    for (int y = 0; y < kHeight; y += rows) {
        for (int ry = 0; ry < rows; ++ry) for (int x = 0; x < kWidth; ++x)
            g_tiles[0][ry * kWidth + x] = trial::pattern(x, y + ry, phase);
        swapTileBytes(g_tiles[0], kWidth * rows);
        lcd.writePixelsDMA(reinterpret_cast<const lgfx::swap565_t*>(g_tiles[0]), kWidth * rows);
        lcd.waitDMA();
    }
    lcd.endWrite();
    write_us = micros() - start;
    uint32_t errors = 0;
    lcd.setSwapBytes(true); // Native RGB565 read; also the archived draw convention.
    for (int y = 0; y < kHeight; ++y) {
        for (int x = 0; x < kWidth; ++x) g_tiles[0][x] = uint16_t(~trial::pattern(x, y, phase));
        lcd.readRect(0, y, kWidth, 1, g_tiles[0]);
        for (int x = 0; x < kWidth; ++x) errors += g_tiles[0][x] != trial::pattern(x, y, phase);
        if ((y & 15) == 15) delay(1);
    }
    return errors;
}
void retroClockProbe() {
    trial::Probe p;
    retro_clock.restore(); retroSetClock(trial::kReferenceHz);
    for (unsigned i = 0; i < trial::kPatterns; ++i)
        p.reference_errors[i] = retroGramErrors(i, p.reference_us[i]);
    if (trial::Probe::exact(p.reference_errors)) {
        retroSetClock(trial::kFastHz);
        for (unsigned i = 0; i < trial::kPatterns; ++i)
            p.fast_errors[i] = retroGramErrors(i + trial::kPatterns, p.fast_us[i]);
    }
    retroSetClock(trial::kReferenceHz);
    p.return_errors = retroGramErrors(6, p.return_us);
    retro_clock.record(p, millis());
    Serial.printf("LCD_PROBE,pass=%u,read_hz=4000000,write_hz=40000000,reference=%u/%u/%u,fast=%u/%u/%u,return=%u,ref_us=%u/%u/%u,fast_us=%u/%u/%u,return_us=%u\n",
        unsigned(p.passed()),p.reference_errors[0],p.reference_errors[1],p.reference_errors[2],
        p.fast_errors[0],p.fast_errors[1],p.fast_errors[2],p.return_errors,
        p.reference_us[0],p.reference_us[1],p.reference_us[2],p.fast_us[0],p.fast_us[1],p.fast_us[2],p.return_us);
}

constexpr uint8_t kReturnAppSha[32] = {
  0x40,0x9a,0xe2,0x8e,0x70,0x4b,0x48,0x8b,0x1f,0xda,0xd5,0x15,0xb7,0x9b,0xf4,0x91,
  0x7b,0x35,0x2a,0x67,0x6b,0x89,0x9d,0x7a,0xf4,0xc5,0x43,0x68,0x8b,0x7d,0x58,0x65
};
constexpr static size_t kReturnAppSize=933328;
const esp_partition_t* verifiedResidentReturn() {
    const auto* running=esp_ota_get_running_partition();
    const auto* other=esp_ota_get_next_update_partition(nullptr);
    esp_ota_img_states_t state;
    if (!running||!other||other->size!=0x140000||running->size!=0x140000||
        !((running->address==0x10000&&other->address==0x150000)||
          (running->address==0x150000&&other->address==0x10000))||
        esp_ota_get_state_partition(other,&state)!=ESP_OK||state!=ESP_OTA_IMG_VALID) return nullptr;
    mbedtls_sha256_context c;
    mbedtls_sha256_init(&c);
    alignas(4) uint8_t block[1024],digest[32];
    bool ok=mbedtls_sha256_starts_ret(&c,0)==0;
    for (size_t offset=0; ok&&offset<kReturnAppSize; offset+=sizeof(block)) {
        size_t n=std::min(sizeof(block),kReturnAppSize-offset);
        ok=esp_partition_read(other,offset,block,n)==ESP_OK&&mbedtls_sha256_update_ret(&c,block,n)==0;
        if ((offset&16383u)==0) delay(1);
    }
    ok=ok&&mbedtls_sha256_finish_ret(&c,digest)==0;
    mbedtls_sha256_free(&c);
    return ok&&std::memcmp(digest,kReturnAppSha,sizeof(digest))==0?other:nullptr;
}
bool pendingRetroVerify() {
    const auto* part=esp_ota_get_running_partition();
    esp_ota_img_states_t state;
    return part&&esp_ota_get_state_partition(part,&state)==ESP_OK&&state==ESP_OTA_IMG_PENDING_VERIFY;
}
void retroStartupWitness(bool lcd_ready) {
    if (!pendingRetroVerify())return;
    uint32_t us=0;
    const bool passed=lcd_ready&&lcd.width()==kWidth&&lcd.height()==kHeight&&
        verifiedResidentReturn()&&retroGramErrors(7,us)==0&&renderDisplayedFrame(133,0);
    flushPipeline();
    if (passed&&esp_ota_mark_app_valid_cancel_rollback()==ESP_OK) {
        Serial.println("RETRO_OTA_SELFTEST,PASS,checked-return-slot,lcd-gram,retained-fx");
        return;
    }
    Serial.println("RETRO_OTA_SELFTEST,FAIL,rollback");
    Serial.flush();
    if (esp_ota_mark_app_invalid_rollback_and_reboot()!=ESP_OK)ESP.restart();
}
uint32_t retroRuntimeHash(unsigned scene, uint32_t tick) {
    uint32_t hash=2166136261U;
    for (int y=0; y<kHeight; y+=g_rows) {
        renderTrialTile(g_tiles[0],0,y,kWidth,g_rows,tick,scene);
        for (int i=0;i<g_rows*kWidth;++i) {
            const auto pixel=g_tiles[0][i];
            hash=(hash^uint8_t(pixel))*16777619U;
            hash=(hash^uint8_t(pixel>>8))*16777619U;
        }
    }
    return hash;
}
bool retroTrialCommand(char* line) {
    if (strcasecmp(line,"RETRO STATUS")==0) {
        const auto* p=esp_ota_get_running_partition();
        esp_ota_img_states_t state=ESP_OTA_IMG_UNDEFINED;
        const auto rc=p?esp_ota_get_state_partition(p,&state):ESP_ERR_INVALID_STATE;
        Serial.printf("RETRO_STATUS,identity=%s,commit=%s,running_offset=%u,ota_state=%u,state_result=%d,qualification_scope=boot\n",
            kRetroBuild,kRetroFullSha,p?unsigned(p->address):0,unsigned(state),int(rc));
        return true;
    }
    if (strcasecmp(line,"LCD PROBE")==0) {retroClockProbe();return true;}
    if (strcasecmp(line,"LCD 40")==0) {
        retro_clock.restore();retroSetClock(trial::kReferenceHz);
        Serial.println("LCD_CLOCK,write_hz=40000000,reason=manual");return true;
    }
    if (strcasecmp(line,"LCD 80")==0) {
        if (!retro_clock.enable(millis())) Serial.println("ERROR,LCD,exact_probe_required_or_lease_active");
        else {retroSetClock(trial::kFastHz);Serial.println("LCD_CLOCK,write_hz=80000000,lease_ms=90000");}
        return true;
    }
    if (strcasecmp(line,"UPLOAD 1")==0) {Serial.println("ERROR,UPLOAD,restore_verified_resident_first");return true;}
    if (strcasecmp(line,"CORE 0")==0||strcasecmp(line,"CORE 1")==0) {
        const bool dual=line[5]=='1';
        if (dual&&!enableRetroWorker()) { Serial.println("ERROR,CORE,worker_unavailable");return true; }
        retro_dual=dual;Serial.printf("CORE,dual_rows=%u,loop_core=%d\n",unsigned(retro_dual),xPortGetCoreID());return true;
    }
    if (strcasecmp(line,"RESIDENT CHECK")==0||strcasecmp(line,"RESIDENT RESTORE")==0) {
        retro_clock.restore();retroSetClock(trial::kReferenceHz);
        const auto* other=verifiedResidentReturn();
        if (!other) {Serial.println("ERROR,RESIDENT,valid_exact_return_image_not_found");return true;}
        if (strcasecmp(line,"RESIDENT CHECK")==0) {
            Serial.printf("RESIDENT,exact=1,offset=%u,size=%u\n",other->address,unsigned(kReturnAppSize));return true;
        }
        if (esp_ota_set_boot_partition(other)!=ESP_OK) {Serial.println("ERROR,RESIDENT,boot_select_failed");return true;}
        Serial.println("RESIDENT,exact=1,software_restart=1");Serial.flush();delay(30);ESP.restart();return true;
    }
    if (strcasecmp(line,"LCD STATUS")==0) {
        Serial.printf("LCD_STATUS,write_hz=%u,qualified=%u,lease_ms=%u,dual_rows=%u,rows=%d,pipe=%u,transfer=%s\n",
            lcd.writeClock(),unsigned(retro_clock.qualified(millis())),retro_clock.remaining(millis()),
            unsigned(retro_dual),g_rows,unsigned(g_pipe),transferName(g_transfer));
        return true;
    }
    if (strncasecmp(line,"BENCHONE ",9)==0) {
        unsigned scene=0;
        if (!parseSceneToken(line+9,&scene)) {Serial.println("ERROR,BENCHONE,unknown_scene");return true;}
        g_live=false;g_gallery=false;
        Serial.printf("BENCH_CLOCK,write_hz=%u,dual_rows=%u\n",lcd.writeClock(),unsigned(retro_dual));
        benchGroup(scene,1);
        flushPipeline();
        if(g_tile_count==2) {
            const auto original=hashScene(scene,17), measured=retroRuntimeHash(scene,17);
            Serial.printf("RETRO_EXACTNESS,scene=%u,serial4=%08lx,runtime=%08lx,pass=%u\n",
                scene,static_cast<unsigned long>(original),static_cast<unsigned long>(measured),unsigned(original==measured));
        }
        return true;
    }
    if (retro_clock.active()&&strncasecmp(line,"BENCH",5)==0) {
        Serial.println("ERROR,LCD,80MHz_requires_bounded_BENCHONE");return true;
    }
    return false;
}
