ENTRY(_start)

PHDRS
{
    text PT_LOAD FLAGS(5);
    data PT_LOAD FLAGS(6);
}

SECTIONS
{
    . = 0x40200000;

    __kernel_start = .;

    /* Executable kernel code */

    .text.boot :
    {
        KEEP(*(.text.boot))
    } :text

    /* Exception vector table */

    .vectors ALIGN(2048) :
    {
        KEEP(*(.vectors))
    } :text

    .text :
    {
        *(.text*)
    } :text

    /* Read-only kernel data */

    .rodata :
    {
        *(.rodata*)
    } :text

    /* Writable sections begin on a page boundary */

    . = ALIGN(4096);

    __kernel_readonly_end = .;

    .data :
    {
        *(.data*)
    } :data

    /* Uninitialized kernel memory */

    .bss (NOLOAD) :
    {
        . = ALIGN(16);

        __bss_start = .;

        *(.bss.stack)
        *(.bss*)
        *(COMMON)

        . = ALIGN(16);

        __bss_end = .;
    } :data

    . = ALIGN(4096);

    __kernel_end = .;

    /DISCARD/ :
    {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
    }
}
