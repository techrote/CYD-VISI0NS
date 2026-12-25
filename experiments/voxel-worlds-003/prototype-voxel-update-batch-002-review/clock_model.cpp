// Execute the existing narrow external model; interpose only the UART barrier.
#include "clock_hooks.h"
#define uart_wait_tx_done uncosted_uart_wait_tx_done
#include REVIEW_MODEL_FILE
#undef uart_wait_tx_done
int uart_wait_tx_done(int port,TickType_t ticks) {
  const int result=uncosted_uart_wait_tx_done(port,ticks);
  firmware_model::advance(review_clock::uart_barrier_us.load());
  return result;
}
