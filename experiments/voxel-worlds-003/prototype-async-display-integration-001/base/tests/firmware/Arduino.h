#pragma once
#include "model.h"
#include "esp_timer.h"
#include <algorithm>
#include <cstdint>
#include <freertos/task.h>
#if defined(_MSC_VER)
#define __attribute__(ignored)
#endif
constexpr int OUTPUT=1,INPUT_PULLUP=2,LOW=0,HIGH=1;
constexpr int VSPI=3,SPI2_HOST=2,SPI_DMA_CH_AUTO=3;
constexpr uint16_t TFT_BLACK=0,TFT_ORANGE=0xfd20;
inline int constrain(int value,int low,int high){return std::min(high,std::max(low,value));}
uint32_t millis();
void delay(unsigned milliseconds);
void pinMode(int,int);
void digitalWrite(int,int);
int digitalRead(int pin);
