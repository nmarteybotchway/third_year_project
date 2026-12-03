INCLUDE memory_map.ld
ENTRY(_start)

SECTIONS
{
    .text : {
        KEEP(*(.text.start))
        *(.text .text.*)
    } > app

    .rodata : {
        *(.rodata .rodata.* .srodata .srodata.*)
    } > app

    .data : {
        *(.data .data.* .sdata .sdata.*)
    } > app

    .bss (NOLOAD) : ALIGN(4) {
        __bss_start = .;
        *(.bss .bss.* .sbss .sbss.*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > app

    .stack (NOLOAD) : {
        __stack_bottom = .;
        . += LENGTH(stack);
        __stack_top = .;
    } > stack
}
