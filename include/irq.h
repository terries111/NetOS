
#ifndef NETOS_IRQ_H
#define NETOS_IRQ_H

#include "types.h"

/*
 * AArch64 DAIF.I is bit 7.
 * A set bit means IRQ exceptions are masked.
 */
#define IRQ_DAIF_MASK (1ULL << 7)

/*
 * Return true if local IRQ exceptions are enabled.
 */
static inline bool irq_is_enabled(void)
{
    u64 daif;

    __asm__ volatile(
        "mrs %0, daif"
        : "=r"(daif)
        :
        : "memory"
    );

    return (daif & IRQ_DAIF_MASK) == 0;
}

/*
 * Save the previous IRQ mask state and disable local IRQs.
 *
 * Only the previous IRQ mask bit is returned.
 * Other DAIF mask bits are deliberately ignored.
 */
static inline u64 irq_save(void)
{
    u64 daif;

    __asm__ volatile(
        "mrs %0, daif\n"
        "msr daifset, #2"
        : "=r"(daif)
        :
        : "memory"
    );

    return daif & IRQ_DAIF_MASK;
}

/*
 * Restore the previous local IRQ mask state.
 *
 * This does not modify FIQ, SError, or debug masks.
 */
static inline void irq_restore(u64 flags)
{
    if (flags & IRQ_DAIF_MASK)
    {
        __asm__ volatile(
            "msr daifset, #2"
            ::: "memory"
        );
    }
    else
    {
        __asm__ volatile(
            "msr daifclr, #2"
            ::: "memory"
        );
    }
}

#endif
