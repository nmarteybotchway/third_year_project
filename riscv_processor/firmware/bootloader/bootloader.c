#include <stdint.h>
#include "memory_map.h"

__attribute__((noreturn))
static void start_app(uint32_t pc) {
    __asm__ volatile (
        "jalr zero, 0(%0)"
        :
        : "r" (pc)
        : "memory"
    );

    __builtin_unreachable(); 
}

int main(void) {
    start_app(APP_START);
}