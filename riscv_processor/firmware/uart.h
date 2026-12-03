#ifndef UART_H
#define UART_H

#include <stdint.h>

/* Pop one received byte, or return -1 if the RX FIFO is empty. */
int uart_get(void);

/* Wait for the transmitter to be ready, then submit one byte. */
void uart_put(uint8_t byte);

#endif
