#include "uart.h"

int main(void)
{
    const uintptr_t uart_base = 0x40000u;

    uart_put(uart_base, 'A');
    for (;;) {
        int byte = uart_get(uart_base);
        if (byte >= 0)
            uart_put(uart_base, (uint8_t)byte);
    }
}
