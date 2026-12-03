INCLUDE memory_map.ld
ENTRY(_start)

SECTIONS
{
    .text : {
        KEEP(*(.text.start))
        *(.text .text.*)
    } > boot

    .rodata : {
        *(.rodata .rodata.* .srodata .srodata.*)
    } > boot

    .data : {
        *(.data .data.* .sdata .sdata.*)
    } > boot

    .bss (NOLOAD) : ALIGN(4) {
        __bss_start = .;
        *(.bss .bss.* .sbss .sbss.*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > boot

    .stack (NOLOAD) : {
        __stack_bottom = .;
        . += LENGTH(stack);
        __stack_top = .;
    } > stack
}
