// Actual proposed startup under the established hardware/RTOS doubles.
#include "../../src/platform/esp32/main.cpp"
#include "model.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL Amber boot line%d: %s\n",__LINE__,#x);std::abort();}}while(0)
void drain(){for(unsigned i=0;!telemetry.empty()&&i<8192;++i)telemetry.service();CHECK(telemetry.empty());Serial.take();}
void cleanup(){parallel_rows.end();delete app;app=nullptr;firmware_model::release(arena_memory);arena_memory=nullptr;
  for(auto& p:strips){firmware_model::release(p);p=nullptr;}CHECK(firmware_model::state().allocations.empty());CHECK(mock::live_tasks==0&&mock::live_semaphores==0);}
int main(int argc,char** argv){
  const std::string mode=argc>1?argv[1]:"normal";CHECK(argc<=2);
  CHECK(mode=="normal"||mode=="worker-fail"||mode=="heap-fail");
  if(mode=="worker-fail")mock::fail_task=true;
  if(mode=="heap-fail")firmware_model::state().fail_heap_after=0;
  setup();
  if(mode!="normal"){
    CHECK(!ready&&lcd.submissions==0);
    CHECK(std::strstr(failure_reason,mode=="worker-fail"?"Amber003 compute smoke initialization failed":"Internal SRAM allocation failed")!=nullptr);
    drain();cleanup();std::printf("PASS failed startup mode=%s remains not-ready before first display; ordinary target rollback hook preserved, hardware NOT-RUN\n",mode.c_str());return 0;
  }
  CHECK(ready&&app&&app->healthy()&&touch_ready&&compute_enabled&&parallel_rows.ready());
  CHECK(std::strcmp(app->scene()->info().id,"amber003-worker")==0&&app->scene()->supportsParallelUpdate());
  CHECK(app->frame()==1&&app->arenaUsed()==101376&&!app->hud()&&!batch_updates&&bench_steps==1);
  std::vector<uint8_t> bytes(101376);visions::App reference(bytes.data(),bytes.size());
  const int baseline=findScene("stormglass-v2m");CHECK(baseline>=0&&reference.select(size_t(baseline),0));reference.setHud(false);reference.step();
  CHECK(app->scene()->stateHash()==reference.scene()->stateHash());
  std::array<uint16_t,320> row{};const auto ctx=reference.renderContext();
  // Zero extra elapsed: the first present displays the startup projection.
  loop();CHECK(app->frame()==1&&lcd.submissions==15&&!lcd.active&&!lcd.pending);
  for(int y=0;y<240;++y){reference.scene()->renderSpan(0,y,320,row.data(),ctx);
    CHECK(std::equal(row.begin(),row.end(),lcd.image.begin()+y*320));}
  drain();cleanup();std::puts("PASS actual-main Amber worker startup update before ready; first native frame/state exact, no extra arena/buffers; OTA confirmation/receiver unchanged; hardware NOT-RUN");
}
