.section .text.start
.global _start

_start:
    # Initialise the stack pointer
    la sp, __stack_top

    # Initialise the BSS section
    la t0, __bss_start
    la t1, __bss_end

clear_bss:
    bgeu t0, t1, run_main
    sw zero, 0(t0)
    addi t0, t0, 4
    j clear_bss

run_main:
    call main

halt:
    // change to ebreak once having implemented breakpoint handler.
    j halt