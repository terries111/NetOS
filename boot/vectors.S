.section .vectors, "ax"
.balign 2048

.global exception_vectors
.type exception_vectors, %object

.macro VECTOR_ENTRY
    b exception_vector_common
    .space 124
.endm
.macro VECTOR_IRQ_ENTRY
    b irq_vector_entry
    .space 124
.endm

exception_vectors:

    /* Current EL, SP0 */
    VECTOR_ENTRY
    VECTOR_ENTRY
    VECTOR_ENTRY
    VECTOR_ENTRY

    /* Current EL, SPx */
    VECTOR_ENTRY
    VECTOR_IRQ_ENTRY
    VECTOR_ENTRY
    VECTOR_ENTRY

    /* Lower EL, AArch64 */
    VECTOR_ENTRY
    VECTOR_ENTRY
    VECTOR_ENTRY
    VECTOR_ENTRY

    /* Lower EL, AArch32 */
    VECTOR_ENTRY
    VECTOR_ENTRY
    VECTOR_ENTRY
    VECTOR_ENTRY

.size exception_vectors, . - exception_vectors

.section .text, "ax"

.global exception_vector_common
.type exception_vector_common, %function

exception_vector_common:

    mrs x0, esr_el1
    mrs x1, elr_el1
    mrs x2, far_el1

    bl exception_report

1:
    wfi
    b 1b

.size exception_vector_common, . - exception_vector_common

.global irq_vector_entry
.type irq_vector_entry, %function

irq_vector_entry:

    /* Reserve a 256-byte, 16-byte-aligned stack frame. */

    sub sp, sp, #256

    /* Save general-purpose registers. */

    stp x0,  x1,  [sp, #0]
    stp x2,  x3,  [sp, #16]
    stp x4,  x5,  [sp, #32]
    stp x6,  x7,  [sp, #48]
    stp x8,  x9,  [sp, #64]
    stp x10, x11, [sp, #80]
    stp x12, x13, [sp, #96]
    stp x14, x15, [sp, #112]
    stp x16, x17, [sp, #128]
    stp x18, x19, [sp, #144]
    stp x20, x21, [sp, #160]
    stp x22, x23, [sp, #176]
    stp x24, x25, [sp, #192]
    stp x26, x27, [sp, #208]
    stp x28, x29, [sp, #224]
    str x30, [sp, #240]

    /* Call the C-level interrupt handler. */

    bl irq_handler

    /* Restore general-purpose registers. */

    ldp x0,  x1,  [sp, #0]
    ldp x2,  x3,  [sp, #16]
    ldp x4,  x5,  [sp, #32]
    ldp x6,  x7,  [sp, #48]
    ldp x8,  x9,  [sp, #64]
    ldp x10, x11, [sp, #80]
    ldp x12, x13, [sp, #96]
    ldp x14, x15, [sp, #112]
    ldp x16, x17, [sp, #128]
    ldp x18, x19, [sp, #144]
    ldp x20, x21, [sp, #160]
    ldp x22, x23, [sp, #176]
    ldp x24, x25, [sp, #192]
    ldp x26, x27, [sp, #208]
    ldp x28, x29, [sp, #224]
    ldr x30, [sp, #240]

    add sp, sp, #256

    eret

.size irq_vector_entry, . - irq_vector_entry
