// Actual generated loop. Only UART/RTOS boundary costs are synthetic.
#include REVIEW_MAIN_FILE
#include "clock_hooks.h"
#include "model.h"
#include <vector>
#include <cstdio>
#include <cstdlib>
namespace visions::population {
uint64_t gBatchProjectionCallsL=0,gBatchProjectionCallsM=0,gBatchProjectionCallsN=0;
}
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"FAIL clock continuity line %d: %s\n",__LINE__,#x);std::abort();}}while(0)
struct Snapshot {
  uint64_t frame,accumulator,dropped,clamped,previous,present,now,state,pixels;
  bool operator==(const Snapshot& b)const {
    return frame==b.frame&&accumulator==b.accumulator&&dropped==b.dropped&&clamped==b.clamped&&
      previous==b.previous&&present==b.present&&now==b.now&&state==b.state&&pixels==b.pixels;
  }
};
void drainModel() {
  for(unsigned n=0;!telemetry.empty()&&n<8192;++n)telemetry.service();CHECK(telemetry.empty());Serial.take();
}
Snapshot snapshot(uint64_t origin,uint64_t excluded) {
  return {app->frame(),accumulator_us,dropped_steps,clamped_simulation_us,
    previous_loop_us-origin-excluded,last_present_us-origin-excluded,
    uint64_t(esp_timer_get_time())-origin-excluded,app->scene()->stateHash(),
    hashBytes(lcd.image.data(),lcd.image.size()*sizeof(uint16_t))};
}
std::vector<Snapshot> scenario(bool trace,bool batching,unsigned cap,uint64_t cost,uint64_t barrier) {
  bench=BenchState::Idle;review_clock::semaphore_us=0;review_clock::uart_barrier_us=0;
  drainModel();CHECK(select(size_t(findScene("stormglass-v2l")),0));
  CHECK(parallel_rows.ready()||parallel_rows.begin());parallel=true;compute_enabled=true;
  app->setComputeExecutor(&parallel_rows);app->setParameters(.5f,.5f);app->setHud(false);app->setPaused(false);
  batch_updates=batching;bench_steps=4;cap_fps=cap;stream_transport=true;damage_enabled=false;
  CHECK(configurePipeline(16,false));dropped_steps=0;clamped_simulation_us=0;
  request_id=701;startBench(128,true);CHECK(bench==BenchState::Warmup&&bench_trace);
  drainModel();const uint64_t origin=esp_timer_get_time();review_clock::semaphore_us=cost;
  while(bench_warmup>1){firmware_model::advance(40000);loop();CHECK(bench==BenchState::Warmup);}
  if(!trace)bench=BenchState::Idle; // Same actual loop; ordinary control, no copied scheduler.
  firmware_model::advance(40000);const uint64_t entry=esp_timer_get_time();
  review_clock::uart_barrier_us=trace?barrier:0;loop();
  CHECK(review_clock::last_semaphore_completed_us.load()>entry);
  const uint64_t excluded=trace?barrier:0;
  CHECK(previous_loop_us==entry+excluded&&last_present_us==entry+excluded);
  CHECK(!lcd.active&&!lcd.pending);
  if(trace){CHECK(bench==BenchState::Collect&&bench_count==0);CHECK(trace_app_step_collect_begin==app->frame());}
  std::vector<Snapshot> result{snapshot(origin,excluded)};
  for(uint64_t us:{0ull,0ull,1000ull,16000ull,60000ull,150000ull,0ull}){
    firmware_model::advance(us);loop();CHECK(!lcd.active&&!lcd.pending);
    if(trace)CHECK(bench==BenchState::Collect);result.push_back(snapshot(origin,excluded));
  }
  return result;
}
bool closure_trace=false,closure_observed=false;std::string closure_wire;
void hostWrite(const uint8_t* bytes,size_t count) {
  if(closure_observed)return;
  closure_wire.append(reinterpret_cast<const char*>(bytes),count);
  for(size_t end=closure_wire.find('\n');end!=std::string::npos;end=closure_wire.find('\n')){
    const auto line=closure_wire.substr(0,end);closure_wire.erase(0,end+1);
    if(line.find(closure_trace?"\"type\":\"trace_end\"":"\"type\":\"bench_end\"")!=std::string::npos){
      closure_observed=true;CHECK(bench==BenchState::Idle);
      // Earliest host reaction: RX is available before serialInput runs in
      // this very loop, not after the rest of the firmware loop completes.
      Serial.inject("@987 batch 1\n");return;
    }
  }
}
void closure(bool trace,unsigned limit) {
  bench=BenchState::Idle;review_clock::semaphore_us=0;review_clock::uart_barrier_us=0;
  Serial.write_limit=128;drainModel();CHECK(select(size_t(findScene("gate")),0));
  parallel=false;compute_enabled=false;app->setComputeExecutor(nullptr);app->setPaused(false);
  batch_updates=false;bench_steps=2;cap_fps=0;request_id=702;startBench(1,trace);drainModel();
  while(bench==BenchState::Warmup){firmware_model::advance(16667);loop();}
  CHECK(bench==BenchState::Collect);firmware_model::advance(16667);loop();CHECK(bench==BenchState::Dump);
  Serial.take();Serial.write_limit=int(limit);closure_trace=trace;closure_observed=false;closure_wire.clear();
  review_clock::uart_write_hook=hostWrite;
  for(unsigned turn=0;!closure_observed&&turn<4000;++turn){
    firmware_model::advance(1000);loop();Serial.take();
  }
  review_clock::uart_write_hook=nullptr;CHECK(closure_observed&&bench==BenchState::Idle);
  loop();CHECK(batch_updates&&bench==BenchState::Idle);
  CHECK(!lcd.active&&!lcd.pending);Serial.write_limit=128;drainModel();
}
int main() {
  setup();CHECK(ready&&app);drainModel();unsigned comparisons=0;
  for(bool batching:{false,true})for(unsigned cap:{0u,30u})
    for(uint64_t cost:{250ull,2500ull,9000ull})for(uint64_t barrier:{0ull,45000ull,150000ull}){
      const auto reference=scenario(false,batching,cap,cost,0);
      const auto captured=scenario(true,batching,cap,cost,barrier);
      CHECK(reference.size()==captured.size());
      for(size_t i=0;i<reference.size();++i){
        if(!(reference[i]==captured[i]))std::fprintf(stderr,"case batch=%d cap=%u cost=%llu barrier=%llu snapshot=%zu frames=%llu/%llu acc=%llu/%llu prev=%llu/%llu last=%llu/%llu now=%llu/%llu\n",batching,cap,(unsigned long long)cost,(unsigned long long)barrier,i,(unsigned long long)reference[i].frame,(unsigned long long)captured[i].frame,(unsigned long long)reference[i].accumulator,(unsigned long long)captured[i].accumulator,(unsigned long long)reference[i].previous,(unsigned long long)captured[i].previous,(unsigned long long)reference[i].present,(unsigned long long)captured[i].present,(unsigned long long)reference[i].now,(unsigned long long)captured[i].now);
        CHECK(reference[i]==captured[i]);++comparisons;
      }
    }
  for(bool trace:{false,true})for(unsigned limit:{1u,17u,128u})closure(trace,limit);
  std::printf("PASS actual-main ordinary/trace continuity: %u exact frame/state/image/clock/accumulator/clamp/drop snapshots; batch0/1 cap0/30 synthetic completion costs250/2500/9000us and UART barriers0/45000/150000us; six immediate end-line/config FIFO cases; hardware NOT-RUN\n",comparisons);
}
