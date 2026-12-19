
#ifndef NETOS_MUTEX_H
#define NETOS_MUTEX_H

#include "spinlock.h"

#define MUTEX_UNLOCKED 0
#define MUTEX_LOCKED   1

typedef struct
{
    spinlock_t lock;
    atomic_u32_t state;
} mutex_t;

#define MUTEX_INIT \
{ \
    SPINLOCK_INIT, \
    ATOMIC_U32_INIT(MUTEX_UNLOCKED) \
}

/*
 * Initialize a mutex.
 */
static inline void mutex_init(mutex_t *mutex)
{
    spinlock_init(&mutex->lock);
    atomic_store_u32(&mutex->state, MUTEX_UNLOCKED);
}

/*
 * Check whether the mutex is locked.
 */
static inline bool mutex_is_locked(const mutex_t *mutex)
{
    return atomic_load_u32(&mutex->state) == MUTEX_LOCKED;
}

/*
 * Check whether the mutex is unlocked.
 */
static inline bool mutex_is_unlocked(const mutex_t *mutex)
{
    return atomic_load_u32(&mutex->state) == MUTEX_UNLOCKED;
}

/*
 * Attempt to acquire the mutex without waiting.
 *
 * Returns true if acquisition succeeds.
 * Returns false if another caller holds it.
 */
static inline bool mutex_try_lock(mutex_t *mutex)
{
    u64 flags = 0;

    spinlock_lock_irqsave(&mutex->lock, &flags);

    bool acquired = false;

    if (atomic_load_u32(&mutex->state) == MUTEX_UNLOCKED)
    {
        atomic_store_u32(&mutex->state, MUTEX_LOCKED);
        acquired = true;
    }

    spinlock_unlock_irqrestore(&mutex->lock, flags);

    return acquired;
}

/*
 * Release a held mutex.
 *
 * Returns false if the mutex was already unlocked.
 */
static inline bool mutex_unlock(mutex_t *mutex)
{
    u64 flags = 0;

    spinlock_lock_irqsave(&mutex->lock, &flags);

    bool released = false;

    if (atomic_load_u32(&mutex->state) == MUTEX_LOCKED)
    {
        atomic_store_u32(&mutex->state, MUTEX_UNLOCKED);
        released = true;
    }

    spinlock_unlock_irqrestore(&mutex->lock, flags);

    return released;
}

#endif
