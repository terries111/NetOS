
#include "../../include/kernel.h"
#include "../../include/spinlock.h"

void spinlock_test(void)
{
    spinlock_t lock = SPINLOCK_INIT;

    /* ========================================================
       Initialization tests
       ========================================================
    */

    if (!spinlock_is_unlocked(&lock))
        kernel_panic("Spinlock initial state failed");

    if (spinlock_is_locked(&lock))
        kernel_panic("Spinlock incorrectly initialized as locked");

    spinlock_init(&lock);

    if (!spinlock_is_unlocked(&lock))
        kernel_panic("Spinlock initialization failed");

    /* ========================================================
       Acquisition tests
       ========================================================
    */

    if (!spinlock_try_lock(&lock))
        kernel_panic("Spinlock try-lock failed");

    if (!spinlock_is_locked(&lock))
        kernel_panic("Spinlock locked-state check failed");

    if (spinlock_is_unlocked(&lock))
        kernel_panic("Spinlock incorrectly reported unlocked");

    if (spinlock_try_lock(&lock))
        kernel_panic("Spinlock allowed double acquisition");

    /* ========================================================
       Valid release tests
       ========================================================
    */

    if (!spinlock_unlock(&lock))
        kernel_panic("Spinlock valid release failed");

    if (!spinlock_is_unlocked(&lock))
        kernel_panic("Spinlock release state failed");

    /* ========================================================
       Invalid release tests
       ========================================================
    */

    if (spinlock_unlock(&lock))
        kernel_panic("Spinlock allowed release of unlocked lock");

    if (!spinlock_is_unlocked(&lock))
        kernel_panic("Spinlock changed state after invalid release");

    /* ========================================================
       Blocking acquisition tests
       ========================================================
    */

    spinlock_lock(&lock);

    if (!spinlock_is_locked(&lock))
        kernel_panic("Spinlock blocking acquisition failed");

    if (spinlock_try_lock(&lock))
        kernel_panic("Spinlock try-lock ignored locked state");

    if (!spinlock_unlock(&lock))
        kernel_panic("Spinlock blocking release failed");

    if (!spinlock_is_unlocked(&lock))
        kernel_panic("Spinlock final state failed");

    /* ========================================================
       Repeated invalid release test
       ========================================================
    */

    if (spinlock_unlock(&lock))
        kernel_panic("Spinlock allowed repeated invalid release");

    /*
     * IRQ state preservation tests.
     */

    if (irq_is_enabled())
        kernel_panic("IRQ test expected IRQs to be initially disabled");

    u64 irq_flags = irq_save();

    if (irq_is_enabled())
        kernel_panic("IRQ save failed to disable IRQs");

    irq_restore(irq_flags);

    if (irq_is_enabled())
        kernel_panic("IRQ restore incorrectly enabled IRQs");

    /*
     * IRQ-safe spinlock tests.
     */

    u64 lock_flags = 0;

    spinlock_lock_irqsave(&lock, &lock_flags);

    if (irq_is_enabled())
        kernel_panic("IRQ-safe lock failed to disable IRQs");

    if (!spinlock_is_locked(&lock))
        kernel_panic("IRQ-safe lock acquisition failed");

    if (!spinlock_unlock_irqrestore(&lock, lock_flags))
        kernel_panic("IRQ-safe lock release failed");

    if (irq_is_enabled())
        kernel_panic("IRQ-safe lock incorrectly enabled IRQs");

    if (!spinlock_is_unlocked(&lock))
        kernel_panic("IRQ-safe lock final state failed");

    uart_puts("[TEST] Spinlock and IRQ-safe locking tests passed\n");}
