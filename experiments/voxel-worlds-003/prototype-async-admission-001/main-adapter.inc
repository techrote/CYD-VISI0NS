// Included only by the explicitly gated main.cpp overlay, after drainTelemetry.
// No display or App callback executes from the producer; it never owns SPI.
void runAsyncAdmission() {
  namespace aa=visions::async_admission;
  if(!ready||!app||!app->healthy()||bench!=BenchState::Idle){
    telemetry.line("{\"type\":\"async_probe_reject\",\"request_id\":%u,\"reason\":\"application-not-idle-ready\"}",request_id);return;
  }
#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)
  const auto* running=esp_ota_get_running_partition();const auto* selected=esp_ota_get_boot_partition();
  esp_ota_img_states_t state=ESP_OTA_IMG_UNDEFINED;
  if(serial_ota_mode||!first_frame_presented||!touch_ready||!running||!selected||running->address!=selected->address||
     esp_ota_get_state_partition(running,&state)!=ESP_OK||state!=ESP_OTA_IMG_VALID){
    telemetry.line("{\"type\":\"async_probe_reject\",\"request_id\":%u,\"reason\":\"normal-selected-VALID-first-frame-required\"}",request_id);return;
  }
#endif
  if(!drainTelemetry())return;
  const auto sizes=aa::targetDriver().sizes();const auto drops_before=telemetry.dropped();
  if(!telemetry.tryLine("{\"type\":\"async_probe_begin\",\"request_id\":%u,\"source\":\"%s\",\"build_identity\":\"%s\",\"scope\":\"admission-lifecycle-no-display-no-FPS\",\"scene\":\"%s\",\"prior_step\":%u,\"primary_bytes\":%u,\"back_request_bytes\":%u,\"engine_static_bytes\":%u,\"driver_static_bytes\":%u,\"control_request_bytes\":%u,\"control_alignment\":%u,\"producer_stack_request_bytes\":%u,\"tcb_api_bytes\":%u,\"producer_core\":0,\"owner_core\":1,\"contexts\":3,\"strategy\":\"batched-final-only\",\"hash_audit\":false}",
    request_id,VISIONS_SOURCE_SHA,kBuildIdentity,app->scene()->info().id,app->frame(),unsigned(aa::kPrimaryBytes),unsigned(aa::kBackBytes),unsigned(sizes.engine),unsigned(sizes.driver_static),unsigned(sizes.control),unsigned(sizes.alignment),unsigned(sizes.stack_request),unsigned(sizes.tcb_api))||!drainTelemetry())return;
  cancelGestures();
  aa::Hooks hooks;
  hooks.drain_display_and_uart=[](void*){return sink.wait()&&stream_sink.wait()&&drainTelemetry();};
  hooks.allocate_back=[](void*,size_t n)->void*{return heap_caps_malloc(n,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);};
  hooks.free_back=[](void*,void* p){heap_caps_free(p);};
  hooks.observe=[](void*,aa::Stage phase){
    const bool queued=telemetry.tryLine("{\"type\":\"async_probe_resource\",\"request_id\":%u,\"phase\":\"%s\",\"free_internal8\":%u,\"largest_internal8\":%u,\"minimum_internal8\":%u,\"owner_stack_hwm_bytes\":%u,\"rx_pending_bytes\":%u,\"rtos_reclamation\":\"not-proven\"}",
      request_id,aa::stageName(phase),heapFree(),heapLargest(),unsigned(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),unsigned(uxTaskGetStackHighWaterMark(nullptr)),unsigned(Serial.available()));
    return queued&&drainTelemetry();
  };
  // A bounded observation opportunity, not proof that both idle tasks reclaimed
  // all deferred RTOS resources. Compare actual snapshots across repeated probes.
  hooks.idle_grace=[](void*){delay(20);};
  hooks.invalidate=[](void*){invalidateDisplay();cancelGestures();accumulator_us=0;previous_loop_us=esp_timer_get_time();last_present_us=0;};
  struct ClockReset {~ClockReset(){cancelGestures();accumulator_us=0;previous_loop_us=esp_timer_get_time();last_present_us=0;}} clock_reset;
  auto result=aa::run(*app,arena_memory,arena_capacity,compute_enabled?static_cast<ComputeExecutor*>(&parallel_rows):nullptr,aa::targetDriver(),hooks);
  const unsigned rx_pending=Serial.available();
  result.pass=result.pass&&rx_pending==0&&telemetry.dropped()==drops_before;
  // Closure is queued only after the complete loan/cleanup/restore boundary.
  // Serial input is not serviced anywhere inside it. Existing UART/OTA behavior
  // resumes after return; operator must wait for this end and correlated quartet.
  if(result.released&&!result.restored){ready=false;failure_reason="Async probe synchronous scene restoration failed";}
  if(!drainTelemetry())return;
  if(!telemetry.tryLine("{\"type\":\"async_probe_end\",\"request_id\":%u,\"pass\":%s,\"outcome\":\"%s\",\"released\":%s,\"back_allocated\":%s,\"started\":%s,\"submitted\":%s,\"stopped\":%s,\"restored\":%s,\"arena_quarantined\":%s,\"telemetry_ok\":%s,\"telemetry_drops_before\":%u,\"telemetry_drops_end\":%u,\"rx_pending_bytes\":%u,\"job_info_valid\":%s,\"job_counter_scope\":\"after-joined-stop-or-pre-stop-quarantine\",\"accepted_jobs\":%llu,\"completed_jobs\":%llu,\"completed_contexts\":%llu,\"promoted_jobs\":%llu,\"front_sequence\":%llu,\"prepared_frame\":%u,\"prepared_not_displayed\":true,\"producer_stack_hwm_bytes\":%u,\"sync_errors\":%u,\"scene\":\"%s\",\"saved_model_enum\":%u,\"saved_paused\":%s,\"saved_hud\":%s,\"preset\":%u,\"palette\":%u,\"seed\":%u,\"x\":%.6f,\"y\":%.6f,\"horizon_override_row\":%d,\"prior_step\":%u,\"restored_step\":%u,\"history\":\"restart-frame0-force-horizon-refresh\",\"rtos_reclamation\":\"not-proven\"}",
    request_id,result.pass?"true":"false",result.outcome,result.released?"true":"false",result.back_allocated?"true":"false",result.started?"true":"false",result.submitted?"true":"false",result.stopped?"true":"false",result.restored?"true":"false",result.arena_owned?"true":"false",result.telemetry_ok?"true":"false",drops_before,telemetry.dropped(),rx_pending,result.job_info_valid?"true":"false",
    static_cast<unsigned long long>(result.job.accepted),static_cast<unsigned long long>(result.job.completed),static_cast<unsigned long long>(result.job.contexts),static_cast<unsigned long long>(result.job.promoted),static_cast<unsigned long long>(result.job.sequence),result.job.prepared_frame,unsigned(result.job.worker_stack_hwm_bytes),result.job.sync_errors,result.saved.scene,unsigned(result.saved.model),result.saved.paused?"true":"false",result.saved.hud?"true":"false",result.saved.preset,result.saved.palette,result.saved.seed,result.saved.params.x,result.saved.params.y,result.saved.horizon,result.saved.prior_step,app?app->frame():0))return;
  // Drain closure before the existing quartet so output ring bounds remain
  // independent; no normal input is parsed until both have been queued/drained.
  if(!drainTelemetry())return;status();drainTelemetry();
}
