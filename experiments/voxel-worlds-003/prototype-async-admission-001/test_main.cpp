// Real proposed main/command/resource/cleanup adapter. Hardware doubles have
// deliberately synthetic heaps/timing; the producer uses the real host Engine.
#include "model.h"
inline void heap_caps_free(void* p){firmware_model::release(p);}
#include "overlay/src/platform/esp32/main.cpp"
#include <array>
#include <vector>
#include <string>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL adapter line%d: %s\n",__LINE__,#x);std::abort();}}while(0)
std::string take(){for(unsigned i=0;!telemetry.empty()&&i<8192;++i)telemetry.service();CHECK(telemetry.empty());return Serial.take();}
std::string issue(const char* s){CHECK(!Serial.available());Serial.inject(s);serialInput();CHECK(!Serial.available());return take();}
void has(const std::string& text,const char* s){CHECK(text.find(s)!=std::string::npos);}
int main(){
  setup();CHECK(ready&&app&&app->healthy());take();
  CHECK(select(findScene("stormglass-v2m"),2,0x12345678));app->setParameters(.13f,.87f);app->setPalette(7);CHECK(app->setHorizonRow(-1));app->stepBatch(3);app->setPaused(true);app->setHud(false);take();
  const auto generation=app->generation();const unsigned submissions=lcd.submissions;
  bench=BenchState::Collect;auto busy=issue("@31 asyncprobe 1\n");has(busy,"application-not-idle-ready");CHECK(app->generation()==generation&&lcd.submissions==submissions);bench=BenchState::Idle;
  auto text=issue("@32 asyncprobe 1\n");has(text,"\"type\":\"async_probe_end\"");has(text,"\"request_id\":32");has(text,"\"pass\":true");has(text,"\"prepared_frame\":3");has(text,"\"restored_step\":0");has(text,"\"type\":\"status\"");
  CHECK(app->healthy()&&app->frame()==0&&app->paletteIndex()==7&&app->parameters().x==.13f&&app->parameters().y==.87f&&app->paused()&&!app->hud());
  CHECK(!lcd.pending&&!lcd.active&&lcd.submissions==submissions);CHECK(previous_loop_us==uint64_t(esp_timer_get_time())&&accumulator_us==0&&last_present_us==0);
  // No loan/job error should leave modified arena bytes exposed to rendering.
  firmware_model::state().fail_heap_after=0;auto failed=issue("@33 asyncprobe 1\n");has(failed,"\"outcome\":\"back-allocation\"");has(failed,"\"restored\":true");has(failed,"\"pass\":false");CHECK(ready&&app->healthy()&&app->frame()==0);
  CHECK(telemetry.dropped()==0);
  // Inspect actual JSON emission. No line may exceed ring formatter's limit.
  size_t start=0;unsigned lines=0;while(start<text.size()){auto end=text.find('\n',start);CHECK(end!=std::string::npos&&end-start<1535);CHECK(text[start]=='{'&&text[end-1]=='}');++lines;start=end+1;}CHECK(lines==14); // begin+9 phases+end+3 non-OTA status
  std::puts("BEGIN_SYNTHETIC_ADAPTER_UART");std::fwrite(text.data(),1,text.size(),stdout);std::puts("END_SYNTHETIC_ADAPTER_UART");
  parallel_rows.end();delete app;app=nullptr;firmware_model::release(arena_memory);arena_memory=nullptr;
  for(auto& p:strips){firmware_model::release(p);p=nullptr;}CHECK(firmware_model::state().allocations.empty());CHECK(mock::live_tasks==0&&mock::live_semaphores==0);
  std::puts("PASS real-main gated admission/busy/resource/restore/closure model; no display submissions while loaned; clock anchors reset afterUART; target OTA guard not executed by this non-OTA host model");
}
