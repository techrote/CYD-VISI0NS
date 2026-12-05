// Actual proposed adapter with synthetic clock/heap/UART and real host producer.
#include "model.h"
inline void heap_caps_free(void* p){firmware_model::release(p);}
#include "overlay/src/platform/esp32/main.cpp"
#include "async_display_kernel/app.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>
namespace async_display_kernel::population {Scene* makeDoubleIndexReferenceSlowInternal();}
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL actualadapter line%d: %s\n",__LINE__,#x);std::abort();}}while(0)
std::string take(){for(unsigned i=0;!telemetry.empty()&&i<8192;++i)telemetry.service();CHECK(telemetry.empty());return Serial.take();}
std::string issue(const std::string& line){CHECK(!Serial.available());Serial.inject(line);serialInput();CHECK(!Serial.available());return take();}
void has(const std::string& text,const std::string& piece){CHECK(text.find(piece)!=std::string::npos);}
std::vector<uint16_t> oracle(unsigned frame,unsigned preset){namespace k=async_display_kernel;std::vector<uint8_t> memory(101376);k::Arena arena(memory.data(),memory.size());std::unique_ptr<k::Scene> scene(k::population::makeDoubleIndexReferenceSlowInternal());CHECK(scene->init(arena,0x414d4252,preset));k::Parameters params{.13f,.87f};scene->setHorizonRow(144,params);for(unsigned i=0;i<frame;++i){k::FrameContext f;f.params=params;f.horizon_row=144;scene->update(f);}k::Palette colors;k::makePalette(7,colors);k::RenderContext rc{colors,params,144};std::vector<uint16_t> image(76800);for(int y=0;y<240;++y)scene->renderSpan(0,y,320,image.data()+y*320,rc);return image;}
int main(){
 std::setvbuf(stdout,nullptr,_IONBF,0);setup();CHECK(ready&&app&&app->healthy());take();
 CHECK(select(findScene("stormglass-v2m"),2,0x12345678));app->setParameters(.13f,.87f);app->setPalette(7);CHECK(app->setHorizonRow(144));app->stepBatch(3);app->setPaused(true);app->setHud(false);take();
 CHECK(parallel_rows.begin());parallel=true;compute_enabled=true;app->setComputeExecutor(&parallel_rows);
 const auto generation=app->generation();const auto initial_submits=lcd.submissions;
 bench=BenchState::Collect;const auto busy=issue("@31 asyncdisplay 2 1\n");has(busy,"application-not-idle-ready");CHECK(app->generation()==generation&&lcd.submissions==initial_submits);bench=BenchState::Idle;
 for(bool stream:{false,true})for(unsigned steps:{1u,4u}){
  stream_transport=stream;const unsigned before=lcd.submissions;const unsigned before_count=bench_count;const auto notifications_before=mock::notifications.load();
  const auto text=issue("@32 asyncdisplay 4 "+std::to_string(steps)+"\n");has(text,"\"type\":\"async_display_end\"");has(text,"\"pass\":true");has(text,"\"recorded\":4");has(text,"\"final_unshown_verified\":true");
  CHECK(lcd.submissions-before==60&&!lcd.pending&&!lcd.active);CHECK(app->healthy()&&app->frame()==0&&app->paused()&&!app->hud()&&app->paletteIndex()==7&&app->horizonRow()==144&&app->parameters().x==.13f&&app->parameters().y==.87f);CHECK(bench==BenchState::Idle&&bench_count==before_count&&!async_display_session.active());
  CHECK(previous_loop_us==uint64_t(esp_timer_get_time())&&accumulator_us==0&&last_present_us==0);
  CHECK(parallel_rows.ready()&&parallel&&compute_enabled&&mock::notifications.load()==notifications_before);
  const auto expected=oracle(3*steps,2);CHECK(std::equal(expected.begin(),expected.end(),lcd.image.begin()));
  for(unsigned i=0;i<4;++i){const auto& s=samples[i];CHECK(s.worker_render==i&&s.join==i+1&&s.service_gap==i*steps&&s.service==(i+1)*steps&&s.skipped_tiles==i&&s.steps==i+1&&s.generated_pixels==76800&&s.transmitted_pixels==76800&&s.submissions==15);CHECK((i==0)==(s.compare==0));}
  const auto restored=text.find("\"phase\":\"restored\"");const auto sample=text.find("\"type\":\"async_display_sample\"");const auto end=text.find("\"type\":\"async_display_end\"");const auto status=text.find("\"type\":\"status\"");CHECK(restored<sample&&sample<end&&end<status);
  unsigned lines=0;for(size_t first=0;first<text.size();){const auto last=text.find('\n',first);CHECK(last!=std::string::npos&&last-first<1535&&text[first]=='{'&&text[last-1]=='}');++lines;first=last+1;}CHECK(lines==18);
  if(!stream&&steps==4){std::puts("BEGIN_SYNTHETIC_DISPLAY_UART");std::fwrite(text.data(),1,text.size(),stdout);std::puts("END_SYNTHETIC_DISPLAY_UART");}
 }
 firmware_model::state().fail_heap_after=0;const auto failure=issue("@33 asyncdisplay 2 1\n");has(failure,"\"pass\":false");has(failure,"back-allocation");has(failure,"\"restored\":true");CHECK(ready&&app->healthy()&&app->frame()==0&&!async_display_session.active());
 const auto bad=issue("@34 asyncdisplay 129 4\n");has(bad,"expected @ID asyncdisplay");CHECK(app->healthy());
 const auto maximum=issue("@35 asyncdisplay 128 4\n");has(maximum,"\"pass\":true");has(maximum,"\"recorded\":128");has(maximum,"\"last_displayed_frame\":508");has(maximum,"\"final_prepared_frame\":512");CHECK(app->healthy()&&!async_display_session.active()&&telemetry.dropped()==0);
 const auto normal_begin=issue("@36 bench 1\n");has(normal_begin,"\"type\":\"bench_begin\"");for(unsigned i=0;bench!=BenchState::Idle&&i<10000;++i)loop();CHECK(bench==BenchState::Idle);const auto normal_end=take();has(normal_end,"\"type\":\"bench_end\"");CHECK(samples[0].steps==1&&samples[0].skipped_tiles==0&&samples[0].generated_pixels==76800&&samples[0].transmitted_pixels==76800&&app->paused());
 CHECK(sizeof(samples)==kBenchMax*sizeof(Sample));
 parallel_rows.end();delete app;app=nullptr;firmware_model::release(arena_memory);arena_memory=nullptr;for(auto& p:strips){firmware_model::release(p);p=nullptr;}CHECK(firmware_model::state().allocations.empty()&&mock::live_tasks==0&&mock::live_semaphores==0);
 std::puts("PASS actual main:window/streamN1,4 exactlastLCDmodelimages; samplefieldreuse/order/closure/clockreset; max128; busy/malformed/allocationrestore; targetOTA gate not executed in nonOTA model. Hardware NOT RUN");
}
