#pragma once
// Narrow host API model of actual main.cpp. No silicon/UART/SPI timing claim.
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <stdexcept>
#include <string>
#include <strings.h>
#include <thread>
#include <vector>
namespace model {
inline void require(bool b,const char *why){if(!b)throw std::runtime_error(why);}
inline std::atomic<uint64_t> delay_us{0};
inline std::atomic<bool> fail_task{false},touch{false};
inline std::atomic<unsigned> live_tasks{0};
inline int64_t now(){return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()+delay_us.load();}
struct Stopped{};
}
inline int64_t esp_timer_get_time(){return model::now();}
inline uint32_t millis(){return static_cast<uint32_t>(model::now()/1000);}
inline void delay(uint32_t ms){model::delay_us.fetch_add(static_cast<uint64_t>(ms)*1000);std::this_thread::yield();}
constexpr int OUTPUT=1,HIGH=1,SPI2_HOST=2,SPI3_HOST=3;
inline void pinMode(int,int){} inline void digitalWrite(int,int){}
class String {
 std::string text_;
public:
 String(const char *s=""):text_(s){}
 void trim(){auto a=text_.find_first_not_of(" \r\n\t"),b=text_.find_last_not_of(" \r\n\t");text_=a==std::string::npos?"":text_.substr(a,b-a+1);}
 bool equalsIgnoreCase(const char *s)const{return strcasecmp(text_.c_str(),s)==0;}
 const char *c_str()const{return text_.c_str();}
};
struct ModelSerial {
 std::string output;std::deque<char> input;
 void begin(unsigned){}void setTimeout(unsigned){}void flush(){}
 int available()const{return static_cast<int>(input.size());}
 int read(){if(input.empty())return -1;char c=input.front();input.pop_front();return c;}
 String readStringUntil(char){return String();}
 void println(){output+='\n';}void println(const char *s){output+=s;output+='\n';}
 void printf(const char *f,...){va_list a;va_start(a,f);va_list b;va_copy(b,a);int n=vsnprintf(nullptr,0,f,b);va_end(b);std::vector<char> v(static_cast<size_t>(n)+1);vsnprintf(v.data(),v.size(),f,a);va_end(a);output.append(v.data(),static_cast<size_t>(n));}
};
inline ModelSerial Serial;
struct ModelESP {
 const char *getChipModel()const{return "HOST-MODEL-NOT-ESP32";}
 unsigned getCpuFreqMHz()const{return 240;}unsigned getFlashChipSize()const{return 4194304;}
 unsigned getFlashChipSpeed()const{return 40000000;}unsigned getPsramSize()const{return 0;}
 uint64_t getEfuseMac()const{return UINT64_C(0x24b28211bbb8);}
 String getSketchMD5()const{return String("00000000000000000000000000000000");}
 void restart(){throw std::runtime_error("unexpected model restart");}
};
inline ModelESP ESP;
struct esp_chip_info_t{unsigned revision=0,cores=0;};
inline void esp_chip_info(esp_chip_info_t *p){p->revision=3;p->cores=2;}
inline const char *esp_get_idf_version(){return "host-api-model";}
constexpr uint32_t MALLOC_CAP_INTERNAL=1,MALLOC_CAP_8BIT=2,MALLOC_CAP_DMA=4,MALLOC_CAP_DEFAULT=8,MALLOC_CAP_32BIT=16,MALLOC_CAP_SPIRAM=32;
inline void *heap_caps_malloc(size_t n,uint32_t){return std::malloc(n);}
inline void heap_caps_free(void *p){std::free(p);}
inline uint32_t heap_caps_get_free_size(uint32_t){return 240000;}
inline uint32_t heap_caps_get_largest_free_block(uint32_t){return 110000;}
inline uint32_t heap_caps_get_minimum_free_size(uint32_t){return 220000;}
inline bool heap_caps_check_integrity_all(bool){return true;}
inline bool esp_ptr_dma_capable(const void *p){return p!=nullptr;}
inline bool esp_ptr_external_ram(const void *){return false;}
using BaseType_t=int;using UBaseType_t=unsigned;using TickType_t=uint32_t;
constexpr int pdTRUE=1,pdFALSE=0,pdPASS=1,pdFAIL=0;
constexpr TickType_t portMAX_DELAY=0xffffffffU;
struct ModelTask{std::mutex mutex;std::condition_variable cv;std::thread thread;unsigned notifications=0,stack=8192;bool deleted=false;};
using TaskHandle_t=ModelTask *;
namespace model {inline ModelTask main_task;inline thread_local ModelTask *self=nullptr;}
inline TaskHandle_t xTaskGetCurrentTaskHandle(){return model::self?model::self:&model::main_task;}
inline int xPortGetCoreID(){return model::self?0:1;}
inline BaseType_t xTaskCreatePinnedToCore(void(*fn)(void *),const char *,unsigned stack,void *arg,unsigned,TaskHandle_t *out,int){
 if(model::fail_task.exchange(false)){*out=nullptr;return pdFAIL;}
 auto *t=new ModelTask;t->stack=stack;
 t->thread=std::thread([=]{model::self=t;try{fn(arg);}catch(const model::Stopped&){}model::self=nullptr;});
 *out=t;++model::live_tasks;return pdPASS;
}
inline void xTaskNotifyGive(TaskHandle_t t){{std::lock_guard<std::mutex> l(t->mutex);++t->notifications;}t->cv.notify_one();}
inline uint32_t ulTaskNotifyTake(BaseType_t clear,TickType_t){
 auto *t=xTaskGetCurrentTaskHandle();std::unique_lock<std::mutex> l(t->mutex);t->cv.wait(l,[&]{return t->notifications||t->deleted;});
 if(t->deleted)throw model::Stopped{};
 unsigned n=t->notifications;if(clear)t->notifications=0;else --t->notifications;return n;
}
inline void vTaskDelete(TaskHandle_t t){
 if(!t)throw model::Stopped{};
 {std::lock_guard<std::mutex> l(t->mutex);t->deleted=true;}t->cv.notify_one();t->thread.join();delete t;--model::live_tasks;
}
inline unsigned uxTaskGetStackHighWaterMark(TaskHandle_t t){return (t?t->stack:8192)-512;}
namespace lgfx {
struct swap565_t{uint16_t raw;};
struct touch_point_t{int32_t x=0,y=0,size=0;};
struct Config{int spi_host=0,freq_write=0,freq_read=0,freq=0,pin_sclk=-1,pin_mosi=-1,pin_miso=-1,pin_dc=-1,pin_cs=-1,pin_rst=-1,pin_int=-1;bool spi_3wire=false,invert=false,bus_shared=false;};
struct Bus_SPI{Config value;Config config()const{return value;}void config(Config c){value=c;}};
struct Touch_XPT2046{Config value;Config config()const{return value;}void config(Config c){value=c;}};
struct Panel_ILI9341_2{Config value;Config config()const{return value;}void config(Config c){value=c;}void setBus(Bus_SPI *){}void setTouch(Touch_XPT2046 *){}};
class LGFX_Device {
 const uint16_t *borrow_=nullptr;std::vector<uint16_t> copy_;
 int px_=0,py_=0,pw_=0,ph_=0;bool wire_=false,active_=false,swap_bytes_=false;
 std::thread::id owner_=std::this_thread::get_id();
 void owner(){model::require(std::this_thread::get_id()==owner_,"LCD called by worker");}
 void submit(int x,int y,int w,int h,const uint16_t *p,bool wire){
  owner();model::require(active_&&!borrow_&&p&&x>=0&&y>=0&&w>0&&h>0&&x+w<=320&&y+h<=240,"LCD submit ownership/bounds");
  borrow_=p;copy_.assign(p,p+w*h);px_=x;py_=y;pw_=w;ph_=h;wire_=wire;++submissions;
 }
public:
 std::array<uint16_t,320*240> image{};unsigned submissions=0,touch_polls=0,labels=0;
 void setPanel(Panel_ILI9341_2 *){}void init(){}void initDMA(){}void setSwapBytes(bool swap){swap_bytes_=swap;}void setColorDepth(int){}void setRotation(int){}void setBrightness(int){}void setTextColor(int,int){}void setTextSize(int){}
 int width()const{return 320;}int height()const{return 240;}
 bool pending()const{return borrow_!=nullptr;}bool active()const{return active_;}
 void startWrite(){owner();model::require(!active_&&!borrow_,"LCD begin outstanding");active_=true;}
 void endWrite(){owner();model::require(active_&&!borrow_,"LCD end before drain");active_=false;}
 void pushImageDMA(int x,int y,int w,int h,const uint16_t *p){submit(x,y,w,h,p,!swap_bytes_);}
 void pushImageDMA(int x,int y,int w,int h,const swap565_t *p){submit(x,y,w,h,reinterpret_cast<const uint16_t *>(p),true);}
 void waitDMA(){
  owner();if(!borrow_)return;
  model::require(active_&&std::equal(copy_.begin(),copy_.end(),borrow_),"DMA borrowed buffer mutated");
  for(int y=0;y<ph_;++y)for(int x=0;x<pw_;++x){uint16_t p=borrow_[y*pw_+x];image[(py_+y)*320+px_+x]=wire_?static_cast<uint16_t>((p>>8)|(p<<8)):p;}
  borrow_=nullptr;
 }
 void pushImage(int x,int y,int w,int h,const uint16_t *p){submit(x,y,w,h,p,!swap_bytes_);waitDMA();}
 void fillScreen(uint16_t p){owner();model::require(!borrow_,"fill during DMA");image.fill(p);}
 void fillRect(int x,int y,int w,int h,uint16_t p){owner();model::require(!borrow_,"rect during DMA");for(int yy=y;yy<y+h;++yy)for(int xx=x;xx<x+w;++xx)if(xx>=0&&xx<320&&yy>=0&&yy<240)image[yy*320+xx]=p;}
 void drawString(const char *,int,int){owner();model::require(!borrow_,"label during DMA");++labels;}
 void drawPixel(int x,int y,uint16_t p){owner();model::require(!borrow_,"pixel during DMA");image[y*320+x]=p;}
 uint16_t readPixel(int x,int y){owner();model::require(!borrow_,"read during DMA");return image[y*320+x];}
 void readRect(int x,int y,int w,int h,uint16_t *p){owner();model::require(!borrow_,"readRect during DMA");for(int yy=0;yy<h;++yy)for(int xx=0;xx<w;++xx)p[yy*w+xx]=image[(y+yy)*320+x+xx];}
 void writeCommand(uint8_t){}void writeData(uint8_t){}
 unsigned getTouchRaw(touch_point_t *p){owner();model::require(!borrow_&&!active_,"touch outside frame boundary");++touch_polls;p->size=model::touch?1:0;return p->size;}
};
}
