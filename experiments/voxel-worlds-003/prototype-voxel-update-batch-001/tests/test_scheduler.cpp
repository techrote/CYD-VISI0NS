// Execute the generated actual firmware loop. Only hardware/RTOS resolve to
// the existing narrow doubles; elapsed time is supplied deterministically.
#include "../candidate/src/platform/esp32/main.cpp"
#include "model.h"
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstring>
namespace visions { namespace population {
uint64_t gBatchProjectionCallsL=0,gBatchProjectionCallsM=0,gBatchProjectionCallsN=0;
}}
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL scheduler mode%d line%d: %s\n",VISIONS_VOXEL_UPDATE_BATCH,__LINE__,#x);std::abort();}}while(0)
uint64_t projects(){using namespace population;return gBatchProjectionCallsL+gBatchProjectionCallsM+gBatchProjectionCallsN;}
void drainModel(){for(unsigned i=0;!telemetry.empty()&&i<8192;++i)telemetry.service();CHECK(telemetry.empty());Serial.take();}
void pixelsMatch(const App& expected){
  std::array<uint16_t,kWidth> row{};const auto context=expected.renderContext();
  for(int y=0;y<kHeight;++y){expected.scene()->renderSpan(0,y,kWidth,row.data(),context);
    for(int x=0;x<kWidth;++x)CHECK(row[x]==lcd.image[size_t(y*kWidth+x)]);}
}
unsigned loops=0;uint64_t update_projects=0,reference_projects=0;
unsigned step_cases[5]={},drop_cases=0,clamp_cases=0;
void interactive(){
  const char* ids[]={"stormglass-v2l","stormglass-v2m","stormglass-v2n","stormglass-v2n-interleaved","stormglass-v2n-grouped4","gate"};
  const uint64_t elapsed[]={0,16666,16667,33334,50001,66668,100000,150000};
  const uint64_t initial[]={0,16666,100000};
  for(const char* id:ids)for(unsigned preset=0;preset<3;++preset)for(bool paused:{false,true}){
    std::vector<uint8_t> memory(kSceneArenaCapacity);App expected(memory.data(),memory.size());
    for(uint64_t dt:elapsed)for(uint64_t accumulation:initial){
      CHECK(select(size_t(findScene(id)),preset));CHECK(expected.select(size_t(findScene(id)),preset));
      app->setParameters(.5f,.5f);expected.setParameters(.5f,.5f);app->setHud(false);expected.setHud(false);
      app->setPalette(2);expected.setPalette(2);app->setPaused(paused);expected.setPaused(paused);
      CHECK(app->setHorizonRow(-1)&&expected.setHorizonRow(-1));
      cap_fps=0;parallel=false;compute_enabled=false;app->setComputeExecutor(nullptr);
      stream_transport=false;damage_enabled=false;CHECK(configurePipeline(16,false));
      accumulator_us=accumulation;dropped_steps=0;clamped_simulation_us=0;
      previous_loop_us=esp_timer_get_time();last_present_us=0;bench=BenchState::Idle;
      const uint64_t available=accumulation+std::min<uint64_t>(dt,100000);
      const unsigned due=unsigned(std::min<uint64_t>(available/16667,4));
      const uint64_t remaining=available-due*16667u;
      ++step_cases[due];drop_cases+=remaining>=16667u;clamp_cases+=dt>100000;
      const auto before=projects();firmware_model::advance(dt);loop();const auto after=projects();
      CHECK(bench==BenchState::Idle&&ready&&app->healthy());
      CHECK(accumulator_us==remaining%16667u&&dropped_steps==remaining/16667u);
      CHECK(clamped_simulation_us==(dt>100000?dt-100000:0));
      const bool voxel=std::strcmp(id,"gate")!=0;
      const uint64_t actual_count=voxel&&!paused&&due?(VISIONS_VOXEL_UPDATE_BATCH?1u:due):0u;
      CHECK(after-before==actual_count);update_projects+=after-before;
      for(unsigned step=0;step<due;++step)expected.step();const auto reference_after=projects();
      reference_projects+=reference_after-after;
      CHECK(app->frame()==(paused?0u:due)&&app->frame()==expected.frame());
      CHECK(app->scene()->stateHash()==expected.scene()->stateHash());pixelsMatch(expected);
      CHECK(!lcd.active&&!lcd.pending);drainModel();++loops;
    }
  }
}
void benchmark(){
  CHECK(select(size_t(findScene("stormglass-v2m")),0));app->setParameters(.5f,.5f);app->setPaused(true);
  cap_fps=0;request_id=9001;startBench(4);CHECK(bench==BenchState::Warmup&&app->frame()==0);drainModel();
  for(unsigned step=0;step<34;++step){
    const auto before=projects();firmware_model::advance(90000);loop();CHECK(projects()-before==1);
    CHECK(app->frame()==step+1);if(step<29)CHECK(bench==BenchState::Warmup);
    if(step==29)CHECK(bench==BenchState::Collect);
  }
  CHECK(bench==BenchState::Dump&&bench_count==4&&app->frame()==34);
  for(unsigned i=0;i<4;++i)CHECK(samples[i].steps==1);
  unsigned turns=0;while(bench!=BenchState::Idle){firmware_model::advance(16667);loop();drainModel();CHECK(++turns<100);}
  CHECK(app->frame()==34&&app->paused());
  std::vector<uint8_t> memory(kSceneArenaCapacity);App expected(memory.data(),memory.size());
  CHECK(expected.select(size_t(findScene("stormglass-v2m")),0));expected.setParameters(.5f,.5f);expected.setPalette(2);
  for(unsigned i=0;i<34;++i)expected.step();
  CHECK(app->scene()->stateHash()==expected.scene()->stateHash());pixelsMatch(expected);
}
int main(){
  setup();CHECK(ready&&app);drainModel();interactive();benchmark();
  for(unsigned count:step_cases)CHECK(count>0);CHECK(drop_cases>0&&clamp_cases>0);
  std::printf("PASS actual firmware loop mode=%d interactive_cases=%u elapsed=0..150000 accumulator=0/16666/100000 pause0/1 all3presets actual_update_projections=%llu sequential_reference=%llu; bench30+4single_steps+dump/pause_restore PASS; software model only, hardware NOT-RUN\n",VISIONS_VOXEL_UPDATE_BATCH,loops,(unsigned long long)update_projects,(unsigned long long)reference_projects);
  std::printf("coverage due_steps0..4=%u/%u/%u/%u/%u dropped_time_cases=%u clamped_elapsed_cases=%u\n",step_cases[0],step_cases[1],step_cases[2],step_cases[3],step_cases[4],drop_cases,clamp_cases);
}
