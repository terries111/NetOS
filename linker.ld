ENTRY(_start)

SECTIONS
{
    . = 0x40080000;

    __kernel_start = .;

    .text.boot :
    {
        KEEP(*(.text.boot))
    }

    .vectors ALIGN(2048) :
    {
        KEEP(*(.vectors))
    }

    .text :
    {
        *(.text*)
    }

    .rodata :
    {
        *(.rodata*)
    }

    .data :
    {
        *(.data*)
    }

    .bss (NOLOAD) :
    {
        . = ALIGN(16);

        __bss_start = .;

        *(.bss.stack)
        *(.bss*)
        *(COMMON)

        . = ALIGN(16);

        __bss_end = .;
    }

    . = ALIGN(4096);

    __kernel_end = .;

    /DISCARD/ :
    {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
    }
}
