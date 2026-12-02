INCLUDE memory.ld
ENTRY(_start)

__app_start = ORIGIN(APP);
__app_end = ORIGIN(APP) + LENGTH(APP);

SECTIONS
{
    .text : {
        KEEP(*(.text.start))
        *(.text .text.*)
    } > BOOT

    .rodata : {
        *(.rodata .rodata.* .srodata .srodata.*)
    } > BOOT

    .data : {
        *(.data .data.* .sdata .sdata.*)
    } > BOOT

    .bss (NOLOAD) : ALIGN(4) {
        __bss_start = .;
        *(.bss .bss.* .sbss .sbss.*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > BOOT

    .stack (NOLOAD) : {
        __stack_bottom = .;
        . += LENGTH(STACK);
        __stack_top = .;
    } > STACK
}
