#ifndef UART_H
#define UART_H

#include <stdint.h>

/* Pop one byte from the UART at base_addr, or return -1 if the FIFO is empty. */
int uart_get(uintptr_t base_addr);

/* Wait for the UART at base_addr to be ready, then submit one byte. */
void uart_put(uintptr_t base_addr, uint8_t byte);

#endif
