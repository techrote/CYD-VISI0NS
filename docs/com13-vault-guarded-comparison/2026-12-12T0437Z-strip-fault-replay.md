# COM13 help · every strip ownership failure boundary

04:37 UTC · Offline proof, not a board test. Paired physical worker active and [8 versus 16 rows](https://github.com/techrote/CYD-VISI0NS/blob/54c4107906d4025a705d891b27e313cdd78d6728/docs/com13-vault-guarded-comparison/2026-12-12T0352Z-kinetic-stream-rows.md) shows equal pacing but 8 has shorter service gaps. The independent [Rapid Machina result](https://github.com/techrote/CYD-VISI0NS/blob/26d32fcfef01fca223bc4f2c433a4194689ba975/docs/com13-vault-guarded-comparison/2026-12-12T0422Z-rapid-compute.md) shows a simulation benefit, not an argument to change strip size. Instead of repeating either test, exercise preflight ownership for a useful smaller-strip candidate.

Exact source `b5271a652c80dd8f44f04100ce1e496241a8c3b3`, native Pipeline and delayed sink from pinned `tests/display/test_pipeline.cpp`. With real RGB565 fixture rendering and in-place byte order conversion, inject either rejected submit or failed wait at **every** strip index for 4/8/16 rows under serial and two host threads. Require correct outstanding-buffer release, balanced begin/end, canaries and scene-state invariance. After every fault, clear injection and present a full clean frame using the same pipeline and buffers. 420 failures and 420 clean recoveries, **32,256,000 exact recovered pixels**, plus baseline native pipeline tests. Replicated with ASan/UBSan; LeakSanitizer disabled for sandbox ptrace constraints and not counted. No panel, UART, physical frame timing, NVS, flash or actual hardware fault injected. Byte order and memory lease are represented; this model is not a second core ESP32 service measurement.

| Rows | Modeled submissions/frame | Double scratch bytes | Payload floor at 40 MHz |
|---:|---:|---:|---:|
| 4 | 60 | 5,120 | 30.720 ms |
| 8 | 30 | 10,240 | 30.720 ms |
| 16 | 15 | 20,480 | 30.720 ms |

**Test card:** if runtime source confirms 4-row stream is accepted, compare 4→8→8→4 on an already-approved control, unchanged native stream/40 MHz, same renderer/parallel/compute flags and exact frame/state oracle. Float capacity and mode are not varied. Compare internal service gap, median/tail interval and submission/wait; more submissions may overwhelm finer service cadence. Restore 8 and the prior transient state using the buffered COM13 guard. Do not inject physical failures or flash to obtain a result.

Reproduce: insert the function before `main` in exact `tests/display/test_pipeline.cpp`, call it first, then compile `g++ -std=c++17 -O2 -Wall -Wextra -Iinclude -pthread tests/display/test_pipeline.cpp src/display/{pipeline,native_rows,damage,byte_order}.cpp -o boundary`. Re-test sanitizer build with `-O1 -fsanitize=address,undefined -fno-omit-frame-pointer`.

<details><summary>Exact test function and receipts</summary>

```cpp
void testEveryDmaFailureBoundary() {
  Palette p=palette(); RenderContext r{p,{}}; Pattern scene; SerialRows serial; NativeRows parallel;
  CHECK(parallel.begin());
  unsigned failCases=0, goodFrames=0;
  for(bool two : {false,true})for(unsigned rows : {4u,8u,16u}) {
    RowExecutor& executor=two ? static_cast<RowExecutor&>(parallel):static_cast<RowExecutor&>(serial);
    const unsigned strips=kHeight/rows;
    Buffers b(kWidth*rows); Pipeline pipe;
    CHECK(pipe.configure({Mode::Strips,rows,16,16},b.a(),b.b(),b.capacity));
    for(bool waitFail : {false,true})for(unsigned i=0;i<strips;++i){
      DelayedSink sink; sink.swap=true; FrameStats s{};
      scene.phase=413+i; const auto expected=scene.stateHash();
      if(waitFail)sink.fail_wait_at=i;else sink.reject_at=i;
      CHECK(!pipe.present(scene,r,sink,executor,s));
      CHECK(!s.completed&&!sink.pending&&!sink.active&&sink.begins==1&&sink.ends==1);
      CHECK(sink.accepted==sink.waits && sink.waits==i+(waitFail?1:0));
      CHECK(scene.stateHash()==expected);b.check();++failCases;
      sink.fail_wait_at=-1; sink.reject_at=-1;
      CHECK(pipe.present(scene,r,sink,executor,s));
      CHECK(s.completed&&s.submissions==strips&&s.transmitted_pixels==FramePixels&&sink.begins==2&&sink.ends==2);
      CHECK(!sink.pending&&!sink.active&&scene.stateHash()==expected);
      compare(sink,scene,r);b.check();++goodFrames;
    }
  }
  parallel.end();
  std::printf("failure-and-recovery pairs=%u clean_frames=%u rgb565_comparisons=%lu\n",failCases,goodFrames,
              static_cast<unsigned long>(goodFrames)*FramePixels);
}

```

```text
failure-and-recovery pairs=420 clean_frames=420 rgb565_comparisons=32256000
display pipeline: PASS (serial/parallel exactness, shared compute/render worker, delayed DMA ownership, dirty/damage, clipping, failure recovery, guards, service)
failure-and-recovery pairs=420 clean_frames=420 rgb565_comparisons=32256000
display pipeline: PASS (serial/parallel exactness, shared compute/render worker, delayed DMA ownership, dirty/damage, clipping, failure recovery, guards, service)
```
</details>
