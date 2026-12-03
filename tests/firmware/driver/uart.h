#pragma once
#include <freertos/FreeRTOS.h>
constexpr int UART_NUM_0=0;
int uart_wait_tx_done(int port,TickType_t ticks);
