#include "model.h"
#include "overlay/src/platform/esp32/main.cpp"
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do{if(!(x))std::abort();}while(0)
int main(){setup();CHECK(ready&&app&&app->healthy());while(!telemetry.empty())telemetry.service();Serial.take();const auto generation=app->generation();const auto submits=lcd.submissions;
 Serial.inject("@7 asyncdisplay 1 1\n");serialInput();while(!telemetry.empty())telemetry.service();const auto text=Serial.take();CHECK(text.find("invalid command")!=std::string::npos&&app->generation()==generation&&lcd.submissions==submits);
 parallel_rows.end();delete app;app=nullptr;firmware_model::release(arena_memory);for(auto p:strips)firmware_model::release(p);CHECK(firmware_model::state().allocations.empty()&&mock::live_tasks==0&&mock::live_semaphores==0);std::puts("PASS actual macro-off main rejects finite command; ordinary App/heap/task lifecycle unchanged; host model only");}
