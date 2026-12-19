
#ifndef NETOS_SPINLOCK_H
#define NETOS_SPINLOCK_H

#include "atomic.h"
#include "irq.h"

#define SPINLOCK_UNLOCKED 0
#define SPINLOCK_LOCKED   1

typedef struct
{
    atomic_u32_t state;
} spinlock_t;

#define SPINLOCK_INIT { ATOMIC_U32_INIT(SPINLOCK_UNLOCKED) }

static inline void spinlock_init(spinlock_t *lock)
{
    atomic_store_u32(&lock->state, SPINLOCK_UNLOCKED);
}

static inline bool spinlock_is_locked(const spinlock_t *lock)
{
    return atomic_load_u32(&lock->state) == SPINLOCK_LOCKED;
}

static inline bool spinlock_is_unlocked(const spinlock_t *lock)
{
    return atomic_load_u32(&lock->state) == SPINLOCK_UNLOCKED;
}

static inline void spinlock_lock(spinlock_t *lock)
{
    for (;;)
    {
        u32 expected = SPINLOCK_UNLOCKED;

        if (atomic_compare_exchange_u32(
                &lock->state,
                &expected,
                SPINLOCK_LOCKED))
        {
            return;
        }

        while (atomic_load_u32(&lock->state) == SPINLOCK_LOCKED)
        {
            __asm__ volatile("yield" ::: "memory");
        }
    }
}

static inline bool spinlock_try_lock(spinlock_t *lock)
{
    u32 expected = SPINLOCK_UNLOCKED;

    return atomic_compare_exchange_u32(
        &lock->state,
        &expected,
        SPINLOCK_LOCKED
    );
}

static inline bool spinlock_unlock(spinlock_t *lock)
{
    u32 expected = SPINLOCK_LOCKED;

    return atomic_compare_exchange_u32(
        &lock->state,
        &expected,
        SPINLOCK_UNLOCKED
    );
}

/*
 * Disable local IRQs before acquiring the spinlock.
 *
 * flags must point to caller-owned storage.
 * Each acquisition needs its own flags variable.
 */
static inline void spinlock_lock_irqsave(
    spinlock_t *lock,
    u64 *flags)
{
    *flags = irq_save();

    spinlock_lock(lock);
}

/*
 * Release the spinlock before restoring local IRQs.
 *
 * Returns false if the lock was not held.
 * IRQ state is restored even if releasing the lock fails.
 */
static inline bool spinlock_unlock_irqrestore(
    spinlock_t *lock,
    u64 flags)
{
    bool released = spinlock_unlock(lock);

    irq_restore(flags);

    return released;
}

#endif
