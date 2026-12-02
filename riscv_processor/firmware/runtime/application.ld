INCLUDE memory.ld
ENTRY(_start)

SECTIONS
{
    .text : {
        KEEP(*(.text.start))
        *(.text .text.*)
    } > APP

    .rodata : {
        *(.rodata .rodata.* .srodata .srodata.*)
    } > APP

    .data : {
        *(.data .data.* .sdata .sdata.*)
    } > APP

    .bss (NOLOAD) : ALIGN(4) {
        __bss_start = .;
        *(.bss .bss.* .sbss .sbss.*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > APP

    .stack (NOLOAD) : {
        __stack_bottom = .;
        . += LENGTH(STACK);
        __stack_top = .;
    } > STACK
}
