.section .text.boot, "ax"

.global _start
.type _start, %function

.extern kernel_main
.extern exception_vectors

_start:

    /* QEMU bare-metal ELF boot: DTB resides at RAM base */
    movz x20, #0x4010, lsl #16

    /* Mask interrupts during early initialization */
    msr daifset, #0xf

    /* Determine the current exception level */
    mrs x1, CurrentEL

    /* Already running at EL1? */
    cmp x1, #0x4
    b.eq el1_entry

    /* Running at EL2? Drop to EL1 */
    cmp x1, #0x8
    b.eq el2_transition

    /* Unsupported exception level */
    b boot_halt


el2_transition:

    /* Enable AArch64 execution at EL1 */
    mov x2, #0x80000000
    msr hcr_el2, x2

    /* Permit EL1 access to physical timer registers */
    mov x2, #3
    msr cnthctl_el2, x2
    msr cntvoff_el2, xzr

    /* Configure EL1h with interrupts masked */
    mov x2, #0x3c5
    msr spsr_el2, x2

    /* Set the EL1 entry address */
    adr x2, el1_entry
    msr elr_el2, x2

    isb
    eret


el1_entry:

    /* Select the privileged EL1 stack */
    msr spsel, #1

    /* Establish the kernel stack */
    ldr x1, =__stack_top
    mov sp, x1

    /* Clear the BSS section */
    ldr x1, =__bss_start
    ldr x2, =__bss_end

1:
    cmp x1, x2
    b.hs 2f

    str xzr, [x1], #8
    b 1b

2:

    /* Install the AArch64 exception vector table */
    adrp x1, exception_vectors
    add x1, x1, :lo12:exception_vectors

    msr vbar_el1, x1
    isb

    /* Restore device-tree argument and enter C */
    mov x0, x20
    bl kernel_main

boot_halt:

    msr daifset, #0xf

3:
    wfi
    b 3b

.size _start, . - _start


.section .bss.stack, "aw", %nobits
.balign 16

.global stack_bottom
stack_bottom:

    .skip 16384

.global __stack_top
__stack_top:
