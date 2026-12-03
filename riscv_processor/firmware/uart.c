#include "uart.h"

#define UART_TX_DATA_OFFSET 0x00u
#define UART_RX_DATA_OFFSET 0x04u
#define UART_STATUS_OFFSET  0x08u

#define UART_TX_READY     (1u << 0)
#define UART_RX_AVAILABLE (1u << 1)

int uart_get(uintptr_t base_addr)
{
    const volatile uint32_t *status = (const volatile uint32_t *)(base_addr + UART_STATUS_OFFSET);
    if ((*status & UART_RX_AVAILABLE) == 0)
        return -1;

    // Reading the data register consumes the byte.
    return *(const volatile uint8_t *)(base_addr + UART_RX_DATA_OFFSET);
}

void uart_put(uintptr_t base_addr, uint8_t byte)
{
    const volatile uint32_t *status = (const volatile uint32_t *)(base_addr + UART_STATUS_OFFSET);
    // A write while the transmitter is busy would lose the byte.
    while ((*status & UART_TX_READY) == 0) {
    }
    *(volatile uint8_t *)(base_addr + UART_TX_DATA_OFFSET) = byte;
}
