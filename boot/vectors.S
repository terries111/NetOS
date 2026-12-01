.section .vectors, "ax"
.balign 2048

.global exception_vectors
.type exception_vectors, %object

.macro VECTOR_ENTRY
    b exception_vector_common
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
    VECTOR_ENTRY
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
