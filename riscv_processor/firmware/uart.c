#include "uart.h"

#define UART_TX_DATA (*(volatile uint8_t *)0x40000u)
#define UART_RX_DATA (*(volatile uint8_t *)0x40004u)
#define UART_STATUS  (*(volatile uint32_t *)0x40008u)

#define UART_TX_READY     (1u << 0)
#define UART_RX_AVAILABLE (1u << 1)

int uart_get(void)
{
    if ((UART_STATUS & UART_RX_AVAILABLE) == 0)
        return -1;

    // Reading the data register consumes the byte.
    return UART_RX_DATA;
}

void uart_put(uint8_t byte)
{
    // A write while the transmitter is busy would lose the byte.
    while ((UART_STATUS & UART_TX_READY) == 0) {
    }
    UART_TX_DATA = byte;
}
