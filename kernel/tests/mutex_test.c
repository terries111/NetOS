
#include "../../include/kernel.h"
#include "../../include/mutex.h"

void mutex_test(void)
{
    mutex_t mutex = MUTEX_INIT;

    /* Initial state. */

    if (!mutex_is_unlocked(&mutex))
        kernel_panic("Mutex initial state failed");

    if (mutex_is_locked(&mutex))
        kernel_panic("Mutex incorrectly initialized as locked");

    /* Initialization. */

    mutex_init(&mutex);

    if (!mutex_is_unlocked(&mutex))
        kernel_panic("Mutex initialization failed");

    /* Successful acquisition. */

    if (!mutex_try_lock(&mutex))
        kernel_panic("Mutex acquisition failed");

    if (!mutex_is_locked(&mutex))
        kernel_panic("Mutex locked-state check failed");

    if (mutex_is_unlocked(&mutex))
        kernel_panic("Mutex incorrectly reported unlocked");

    /* Reject repeated acquisition. */

    if (mutex_try_lock(&mutex))
        kernel_panic("Mutex allowed double acquisition");

    if (!mutex_is_locked(&mutex))
        kernel_panic("Mutex state changed after failed acquisition");

    /* Successful release. */

    if (!mutex_unlock(&mutex))
        kernel_panic("Mutex release failed");

    if (!mutex_is_unlocked(&mutex))
        kernel_panic("Mutex release state failed");

    /* Reject repeated release. */

    if (mutex_unlock(&mutex))
        kernel_panic("Mutex allowed release while unlocked");

    if (!mutex_is_unlocked(&mutex))
        kernel_panic("Mutex state changed after invalid release");

    /* Verify acquisition works again. */

    if (!mutex_try_lock(&mutex))
        kernel_panic("Mutex reacquisition failed");

    if (!mutex_unlock(&mutex))
        kernel_panic("Mutex final release failed");

    if (!mutex_is_unlocked(&mutex))
        kernel_panic("Mutex final state failed");

    uart_puts("[TEST] Mutex foundation tests passed\n");
}
