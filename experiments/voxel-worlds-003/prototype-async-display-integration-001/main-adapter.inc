// Gated finite transaction; no normal App/input/OTA service while Scene is lent.
visions::async_display::Session async_display_session;
void runAsyncDisplay(const visions::async_display::Request& request){
 namespace ad=visions::async_display;
 if(!ready||!app||!app->healthy()||bench!=BenchState::Idle||async_display_session.active()||async_display_session.quarantined()){
  telemetry.line("{\"type\":\"async_display_reject\",\"request_id\":%u,\"reason\":\"application-not-idle-ready\"}",request.id);return;
 }
#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)
 const auto* running=esp_ota_get_running_partition();const auto* selected=esp_ota_get_boot_partition();esp_ota_img_states_t state=ESP_OTA_IMG_UNDEFINED;
 if(serial_ota_mode||!first_frame_presented||!touch_ready||!running||!selected||running->address!=selected->address||esp_ota_get_state_partition(running,&state)!=ESP_OK||state!=ESP_OTA_IMG_VALID){
  telemetry.line("{\"type\":\"async_display_reject\",\"request_id\":%u,\"reason\":\"normal-selected-VALID-first-frame-required\"}",request.id);return;
 }
#endif
 if(!drainTelemetry())return;const auto drops_before=telemetry.dropped();
 if(!telemetry.tryLine("{\"type\":\"async_display_begin\",\"request_id\":%u,\"source\":\"%s\",\"build_identity\":\"%s\",\"scene\":\"async-amber002\",\"kernel\":\"frozen-Engine002-current-M-not-Amber003\",\"samples\":%u,\"warmup\":0,\"contexts_per_job\":%u,\"private_seed\":1095582290,\"preset\":%u,\"palette\":%u,\"x\":%.6f,\"y\":%.6f,\"horizon_override_row\":%d,\"strip_rows\":16,\"prepare_before_wait\":true,\"raster\":\"serial-owner-core1\",\"producer_core\":0,\"transport\":\"%s\",\"sample_storage_bytes\":%u,\"additional_sample_array\":false,\"clock\":\"esp_timer_get_time-us\",\"interval_scope\":\"owner-cycle;display-final-wait-interval-separate\",\"phase_scope\":\"overlapping;do-not-sum;no-projection-CPU-timer\",\"revision_scope\":\"per-job-fixed-controls\"}",
 request.id,VISIONS_SOURCE_SHA,kBuildIdentity,request.presents,request.steps,app->preset(),app->paletteIndex(),app->parameters().x,app->parameters().y,app->horizonRow(),stream_transport?"stream":"window",unsigned(sizeof(samples)))||!drainTelemetry())return;
 cancelGestures();
 struct ClockReset {~ClockReset(){cancelGestures();accumulator_us=0;previous_loop_us=esp_timer_get_time();last_present_us=0;}} clock_reset;
 ad::Hooks hooks;
 hooks.drain=[](void*){return sink.wait()&&stream_sink.wait()&&drainTelemetry();};
 hooks.allocate_back=[](void*,size_t bytes)->void*{return heap_caps_malloc(bytes,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);};
 hooks.free_back=[](void*,void* memory){heap_caps_free(memory);};
 hooks.observe=[](void*,ad::Stage phase){
  return telemetry.tryLine("{\"type\":\"async_display_resource\",\"request_id\":%u,\"phase\":\"%s\",\"free_internal8\":%u,\"largest_internal8\":%u,\"minimum_internal8\":%u,\"owner_stack_hwm_bytes\":%u,\"rx_pending_bytes\":%u,\"rtos_reclamation\":\"not-proven\"}",request_id,ad::stageName(phase),heapFree(),heapLargest(),unsigned(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),unsigned(uxTaskGetStackHighWaterMark(nullptr)),unsigned(Serial.available()))&&drainTelemetry();
 };
 hooks.sample=[](void*,unsigned i,const ad::Metric& metric){
  if(i>=kBenchMax)return false;const auto& f=metric.frame;const auto& p=f.pipeline;
  const uint64_t bounded[]={metric.queue_us,metric.advance_outside_present_us,metric.owner_cycle_us,metric.display_interval_us,p.raster_us,p.submit_us,p.wait_us,p.present_us,p.main_render_us,p.prepare_us,p.transfer_ownership_us,p.completion_observed_us,f.presented_sequence,f.prepared_sequence,f.presented_revision,f.prepared_revision};
  for(auto value:bounded)if(value>UINT32_MAX)return false;
  // FIELDWISE borrowed Sample, a distinct schema: serial-only/overlay-free
  // fields store explicit metadata, never labelled projection/worker CPU time.
  samples[i]={uint32_t(metric.queue_us),uint32_t(p.raster_us),uint32_t(metric.advance_outside_present_us),uint32_t(p.submit_us),uint32_t(p.wait_us),uint32_t(p.present_us),uint32_t(metric.owner_cycle_us),uint32_t(p.main_render_us),uint32_t(f.presented_sequence),uint32_t(f.prepared_sequence),f.presented_scene_frame,heapFree(),heapLargest(),uint32_t(f.prepared_revision),f.prepared_scene_frame,uint32_t(metric.display_interval_us),uint32_t(p.transfer_ownership_us),uint32_t(p.completion_observed_us),p.generated_pixels,p.transmitted_pixels,p.submissions,uint32_t(f.presented_revision),uint32_t(p.prepare_us)};
  return true;
 };
 hooks.yield_frame=[](void*){delay(1);};hooks.idle_grace=[](void*){delay(20);};
 hooks.invalidate=[](void*){invalidateDisplay();cancelGestures();accumulator_us=0;previous_loop_us=esp_timer_get_time();last_present_us=0;};
 auto& selected_sink=stream_transport?static_cast<display::Sink&>(stream_sink):static_cast<display::Sink&>(sink);
 const auto result=ad::run(*app,arena_memory,arena_capacity,compute_enabled?static_cast<ComputeExecutor*>(&parallel_rows):nullptr,async_display_session,selected_sink,strips[0],strips[1],kWidth*kMaxRows,request,hooks,{display::esp32Micros,nullptr});
 const unsigned rx_after_loan=Serial.available();
 if(result.released&&!result.restored){ready=false;failure_reason="Async display synchronous restoration failed";}
 // Rows emit only after stop/free/restore, or the explicit quarantine outcome.
 for(unsigned i=0;i<result.recorded;++i){const auto& s=samples[i];
  if(!telemetry.tryLine("{\"type\":\"async_display_sample\",\"request_id\":%u,\"i\":%u,\"queue_us\":%u,\"raster_us\":%u,\"advance_outside_present_us\":%u,\"submit_us\":%u,\"dma_wait_us\":%u,\"present_us\":%u,\"owner_cycle_us\":%u,\"owner_render_us\":%u,\"presented_sequence\":%u,\"prepared_sequence\":%u,\"presented_frame\":%u,\"prepared_frame\":%u,\"presented_revision\":%u,\"prepared_revision\":%u,\"prepared_valid\":%s,\"display_interval_us\":%u,\"submitted_contexts\":%u,\"heap_free\":%u,\"largest_block\":%u,\"transfer_ownership_us\":%u,\"completion_observed_us\":%u,\"generated_pixels\":%u,\"transmitted_pixels\":%u,\"submissions\":%u,\"prepare_us\":%u}",
   request.id,i,s.simulation,s.raster,s.compose,s.submit,s.wait,s.present,s.interval,s.main_render,s.worker_render,s.join,s.service_gap,s.service,s.skipped_tiles,s.steps,s.join?"true":"false",s.compare,request.steps,s.free_heap,s.largest_block,s.transfer_ownership,s.completion_observed,s.generated_pixels,s.transmitted_pixels,s.submissions,s.prepare)||!drainTelemetry())return;
 }
 const unsigned rx_pending=Serial.available();const bool passed=result.pass&&rx_after_loan==0&&rx_pending==0&&telemetry.dropped()==drops_before;
 if(!telemetry.tryLine("{\"type\":\"async_display_end\",\"request_id\":%u,\"pass\":%s,\"outcome\":\"%s\",\"displayed\":%u,\"recorded\":%u,\"queued\":%u,\"contexts_per_job\":%u,\"released\":%s,\"back_allocated\":%s,\"started\":%s,\"stopped\":%s,\"restored\":%s,\"arena_quarantined\":%s,\"metadata_ok\":%s,\"observations_ok\":%s,\"job_info_valid\":%s,\"accepted_jobs\":%llu,\"completed_jobs\":%llu,\"completed_contexts\":%llu,\"promoted_jobs\":%llu,\"sync_errors\":%u,\"producer_stack_hwm_bytes\":%u,\"last_displayed_sequence\":%llu,\"last_displayed_frame\":%u,\"last_displayed_revision\":%llu,\"final_prepared_sequence\":%llu,\"final_prepared_frame\":%u,\"final_unshown_verified\":%s,\"prepared_scope\":\"last-promoted-front\",\"saved_scene\":\"%s\",\"restored_step\":%u,\"history\":\"restart-frame0-force-horizon-refresh\",\"telemetry_drops_before\":%u,\"telemetry_drops_end\":%u,\"rx_after_loan\":%u,\"rx_pending_bytes\":%u,\"rtos_reclamation\":\"not-proven\"}",
  request.id,passed?"true":"false",result.outcome,result.displayed,result.recorded,result.queued,request.steps,result.released?"true":"false",result.back_allocated?"true":"false",result.started?"true":"false",result.stopped?"true":"false",result.restored?"true":"false",result.arena_quarantined?"true":"false",result.metadata_ok?"true":"false",result.observations_ok?"true":"false",result.job_info_valid?"true":"false",static_cast<unsigned long long>(result.actor.accepted_jobs),static_cast<unsigned long long>(result.actor.completed_jobs),static_cast<unsigned long long>(result.actor.completed_contexts),static_cast<unsigned long long>(result.actor.promoted_jobs),result.actor.sync_errors,unsigned(result.actor.worker_stack_hwm_bytes),static_cast<unsigned long long>(result.last_displayed_sequence),result.last_displayed_frame,static_cast<unsigned long long>(result.last_displayed_revision),static_cast<unsigned long long>(result.final_prepared_sequence),result.final_prepared_frame,result.pass?"true":"false",result.saved.scene,app?app->frame():0,drops_before,telemetry.dropped(),rx_after_loan,rx_pending)||!drainTelemetry())return;
 status();drainTelemetry();
}
