ENTRY(_start)


MEMORY
{
   BRAM (rwx) : ORIGIN = 0x00000000, LENGTH = 256K /* 256kB BRAM */
}

SECTIONS
{
    .text : {
        KEEP(*(.text.start))
        *(.text*)
    } > BRAM

    .rodata : {
        *(.rodata*)
        *(.srodata*)
    } > BRAM

    .data : {
        *(.data*)
        *(.sdata*)
    } > BRAM

    .bss (NOLOAD) : {
        . = ALIGN(4);
        __bss_start = .;

        *(.bss*)
        *(.sbss*)
        *(COMMON)

        . = ALIGN(4);
        __bss_end = .;
    } > BRAM

    __stack_top = ORIGIN(BRAM) + LENGTH(BRAM);
}