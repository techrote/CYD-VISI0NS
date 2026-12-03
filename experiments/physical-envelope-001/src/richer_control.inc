// Included inside the isolated shell namespace, after its PFX command helpers.
// Timing buffers are fixed BSS; no serial writes or allocations in timed loops.
constexpr unsigned kRichSamples = 600;
uint32_t g_rich_render[kRichSamples], g_rich_interval[kRichSamples], g_rich_sort[kRichSamples];

uint32_t richPercentile(const uint32_t* values, unsigned n, unsigned pct) {
    std::copy(values,values+n,g_rich_sort);
    std::sort(g_rich_sort,g_rich_sort+n);
    return g_rich_sort[(n*pct+99)/100-1];
}

void startRicherGallery(unsigned first=0,unsigned count=vl::kRetroShowcaseCount) {
    g_gallery = g_live = true;
    g_gallery_first = first; g_gallery_count = count;
    g_live_scene = first; g_live_tick = 0;
    g_gallery_start = esp_timer_get_time();
    Serial.printf("OK,RICH_GALLERY,first=%u,scenes=%u,seconds=%u\n",first,count,g_gallery_seconds);
}

void chooseTouchScene(bool forward) {
    const unsigned current = g_live_scene < vl::kRetroShowcaseCount ? g_live_scene : 0U;
    g_live_scene = forward ? (current + 1U) % vl::kRetroShowcaseCount
                           : (current + vl::kRetroShowcaseCount - 1U) % vl::kRetroShowcaseCount;
    g_live_tick = 0;
    g_gallery = false;
    g_gallery_first = g_gallery_count = 0;
    g_live = true;
}

void toggleTouchAutochange() {
    if (!g_live) return;
    if (g_gallery) {
        g_gallery = false;
        return;
    }
    g_gallery = true;
    g_gallery_first = g_live_scene < vl::kRetroShowcaseCount ? g_live_scene : 0U;
    g_gallery_count = vl::kRetroShowcaseCount;
    g_gallery_start = esp_timer_get_time();
}

void pollRicherTouch() {
    const uint32_t now_ms = static_cast<uint32_t>(esp_timer_get_time() / 1000);
    if (static_cast<uint32_t>(now_ms - g_touch_poll_ms) < 20U) return;
    g_touch_poll_ms = now_ms;

    lgfx::touch_point_t point{};
    const bool pressed = lcd.getTouch(&point, 1) != 0;
    const auto action = g_touch_gesture.update(pressed, point.x, point.y, now_ms);
    if (action == vl::RichTouchAction::Previous) chooseTouchScene(false);
    else if (action == vl::RichTouchAction::Next) chooseTouchScene(true);
    else if (action == vl::RichTouchAction::ToggleAutochange) toggleTouchAutochange();
}

void richStatus() {
    const auto& p = vl::richerParams();
    Serial.printf("RICH_STATUS,active=%u,gallery=%u,scene=%u,tick=%lu,kernel=%u,phase=%u,speed=%u,hue=%u,scale_q8=%u,amount=%u,quality=%u,transfer=%s,rows=%d,pipe=%u,touch=three-zone,polar_sram=%u,polar_bytes=%u\n",
        g_live,g_gallery,g_live_scene,static_cast<unsigned long>(g_live_tick),g_pfx_kernel,
        p.phase,p.speed,p.hue,p.scale_q8,p.amount,p.quality,transferName(g_transfer),g_rows,g_pipe,
        vl::richerPolarLutEnabled()?1U:0U,static_cast<unsigned>(vl::richerPolarLutMemoryBytes()));
}

void richerBenchmark(unsigned scene,unsigned n,uint32_t first_tick,bool cpu_only) {
    if (g_tile_count != 2 || n < 10 || n > kRichSamples) {
        Serial.println("ERROR,SMOOTH,frames=10..600"); Serial.println("END,SMOOTH"); return;
    }
    g_live = g_gallery = false;
    flushPipeline();
    const uint32_t heap_before = heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    const auto* info = scene == kPfxScene ? nullptr : vl::retroShowcaseInfo(scene);
    Serial.printf("BEGIN,SMOOTH,scene=%s,id=%lu,kind=%s,n=%u,tick=%lu,kernel=%u,transfer=%s,rows=%d,pipe=%u\n",
        info ? info->name : "pfx",static_cast<unsigned long>(scene),cpu_only ? "kernel" : "service",n,
        static_cast<unsigned long>(first_tick),g_pfx_kernel,transferName(g_transfer),g_rows,g_pipe);
    richStatus(); printPfxTupleFields(); Serial.println(); Serial.flush();
    auto frame = [&](uint32_t tick) {
        if (!cpu_only) return renderDisplayedFrame(scene,tick);
        for (int y=0;y<kHeight;y+=g_rows)
            if (!renderTile(g_tiles[0],0,y,kWidth,g_rows,tick,scene)) return false;
        return true;
    };
    uint32_t tick = first_tick;
    for (unsigned warm=0;warm<8;++warm) { if(!frame(tick++)) {
        flushPipeline(); Serial.println("ERROR,SMOOTH,render_failure"); Serial.println("END,SMOOTH"); return;
    } yield(); }
    int64_t previous=esp_timer_get_time();
    unsigned completed=0;
    for (;completed<n;++completed) {
        const int64_t begin=esp_timer_get_time();
        if(!frame(tick++)) break;
        const int64_t rendered=esp_timer_get_time();
        g_rich_render[completed]=static_cast<uint32_t>(rendered-begin);
        yield();
        const int64_t done=esp_timer_get_time();
        g_rich_interval[completed]=static_cast<uint32_t>(done-previous); previous=done;
    }
    const int64_t drain_begin=esp_timer_get_time(); flushPipeline();
    const uint32_t tail=static_cast<uint32_t>(esp_timer_get_time()-drain_begin);
    const uint32_t heap_after=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    const uint32_t heap_largest=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    if(completed!=n) {Serial.println("ERROR,SMOOTH,render_failure");Serial.println("END,SMOOTH");return;}
    uint32_t worst=0; unsigned over30=0,over24=0,run=0,longest=0;
    uint64_t total=0;
    for(unsigned i=0;i<n;++i) {
        const uint32_t value=g_rich_interval[i]; total+=value;
        worst=std::max(worst,value);
        if(static_cast<uint64_t>(value)*30>1000000ULL) {++over30;longest=std::max(longest,++run);} else run=0;
        if(static_cast<uint64_t>(value)*24>1000000ULL) ++over24;
    }
    const uint32_t p50=richPercentile(g_rich_interval,n,50),p95=richPercentile(g_rich_interval,n,95),p99=richPercentile(g_rich_interval,n,99);
    const uint32_t render95=richPercentile(g_rich_render,n,95);
    // Print raw samples only after the measured sequence and final DMA drain.
    for(unsigned i=0;i<n;++i) Serial.printf("SMOOTH_SAMPLE,index=%u,tick=%lu,render_us=%lu,interval_us=%lu\n",
        i,static_cast<unsigned long>(first_tick+8+i),static_cast<unsigned long>(g_rich_render[i]),static_cast<unsigned long>(g_rich_interval[i]));
    const uint32_t hash=scene==kPfxScene ? hashPfxFrame(tick-1) : hashScene(scene,tick-1);
    Serial.printf("SMOOTH_RESULT,scene=%s,kind=%s,frames=%u,start_tick=%lu,end_tick=%lu,p50_us=%lu,p95_us=%lu,p99_us=%lu,max_us=%lu,render_p95_us=%lu,total_us=%llu,over30=%u,over24=%u,max_consecutive_over30=%u,drain_us=%lu,frame_hash=%08lx,heap_before=%lu,heap_after=%lu,heap_largest=%lu,heap_integrity=%u,target_fps=%u\n",
        info?info->name:"pfx",cpu_only?"kernel":"service",n,static_cast<unsigned long>(first_tick+8),static_cast<unsigned long>(tick-1),
        static_cast<unsigned long>(p50),static_cast<unsigned long>(p95),static_cast<unsigned long>(p99),static_cast<unsigned long>(worst),static_cast<unsigned long>(render95),
        static_cast<unsigned long long>(total),over30,over24,longest,static_cast<unsigned long>(tail),static_cast<unsigned long>(hash),
        static_cast<unsigned long>(heap_before),static_cast<unsigned long>(heap_after),
        static_cast<unsigned long>(heap_largest),heap_caps_check_integrity_all(false)?1U:0U,info?info->target_fps:30);
    g_live_scene=scene; g_live_tick=tick; g_live=true;
    Serial.printf("SMOOTH_TARGET,target_fps=%u,target_pass_p95=%u,target_pass_all=%u\n",
        info?info->target_fps:30,static_cast<uint64_t>(p95)*(info?info->target_fps:30)<=1000000ULL,
        static_cast<uint64_t>(worst)*(info?info->target_fps:30)<=1000000ULL);
    Serial.println("END,SMOOTH");
}

bool handleRicherCommand(char* line) {
    if(!strncasecmp(line,"SMOOTH ",7)||!strncasecmp(line,"KERNBENCH ",10)) {
        const bool cpu_only=!strncasecmp(line,"KERNBENCH ",10);
        char* cursor=line+(cpu_only?10:7);
        char* scene_token=nextPfxToken(&cursor); char* count_token=nextPfxToken(&cursor); char* tick_token=nextPfxToken(&cursor);
        unsigned scene=0; unsigned long count=0,tick=0;
        bool ok=scene_token && count_token && parsePfxUnsigned(count_token,&count) && count>=10 && count<=600;
        if(scene_token&&!strcasecmp(scene_token,"pfx")) scene=kPfxScene;
        else ok=ok&&parseSceneToken(scene_token,&scene);
        if(tick_token) ok=ok&&parsePfxUnsigned(tick_token,&tick)&&tick<=UINT32_MAX;
        if(nextPfxToken(&cursor)) ok=false;
        if(ok) richerBenchmark(scene,static_cast<unsigned>(count),static_cast<uint32_t>(tick),cpu_only);
        else {Serial.println("ERROR,SMOOTH,expected=scene_frames_optional_tick");Serial.println("END,SMOOTH");}
        return true;
    }
    if(strncasecmp(line,"RICH",4)||(line[4] && line[4]!=' ')) return false;
    char* cursor=line+4; char* op=nextPfxToken(&cursor);
    char* name=nextPfxToken(&cursor); char* val=nextPfxToken(&cursor);
    unsigned long value=0;
    if(!op||!strcasecmp(op,"STATUS")) { if(name) Serial.println("ERROR,RICH,unexpected_argument"); else richStatus(); }
    else if(!strcasecmp(op,"SET")&&name&&val&&!nextPfxToken(&cursor)&&parsePfxUnsigned(val,&value)) {
        auto& p=vl::richerParams(); bool ok=true;
        if(!strcasecmp(name,"phase")&&value<=65535) p.phase=value;
        else if(!strcasecmp(name,"scale_q8")&&value>=64&&value<=1024) p.scale_q8=value;
        else if(!strcasecmp(name,"speed")&&value<=8) p.speed=value;
        else if(!strcasecmp(name,"hue")&&value<=255) p.hue=value;
        else if(!strcasecmp(name,"amount")&&value<=255) p.amount=value;
        else if(!strcasecmp(name,"quality")&&value<=1) p.quality=value;
        else ok=false;
        Serial.printf("%s,RICH_SET,name=%s,value=%lu\n",ok?"OK":"ERROR",name,value);
        if(ok) richStatus();
    } else if(!strcasecmp(op,"KERNEL")&&name&&!val&&parsePfxUnsigned(name,&value)&&value<=2) {
        g_pfx_kernel=value; Serial.printf("OK,RICH_KERNEL,kernel=%u\n",g_pfx_kernel);
    } else if(!strcasecmp(op,"LUT")&&name&&!val&&parsePfxUnsigned(name,&value)&&value<=1) {
        const bool ok=vl::selectRicherPolarLut(value!=0);
        Serial.printf("%s,RICH_LUT,polar_sram=%u\n",ok?"OK":"ERROR",vl::richerPolarLutEnabled()?1U:0U);
        richStatus();
    } else if(!strcasecmp(op,"GALLERY")&&(!name||(parsePfxUnsigned(name,&value)&&value>=3&&value<=120))&&!val) {
        if(name) g_gallery_seconds=value; startRicherGallery();
    } else if(!strcasecmp(op,"GROUP")&&name&&!val) {
        if(!strcasecmp(name,"new")) startRicherGallery(0,36);
        else if(!strcasecmp(name,"claude")) startRicherGallery(36,78);
        else if(!strcasecmp(name,"derivatives")) startRicherGallery(108,6);
        else if(!strcasecmp(name,"all")) startRicherGallery();
        else Serial.println("ERROR,RICH_GROUP,expected=new|claude|derivatives|all");
    } else Serial.println("ERROR,RICH,expected=STATUS|SET_name_value|KERNEL_0..2|LUT_0..1|GALLERY_seconds|GROUP_new|claude|derivatives|all");
    Serial.println("END,RICH"); return true;
}
