
#include "../../include/kernel.h"
#include "../../include/atomic.h"

void atomic_test(void)
{
    /* ========================================================
       32-bit atomic tests
       ======================================================== */

    atomic_u32_t counter = ATOMIC_U32_INIT(0);

    if (atomic_load_u32(&counter) != 0)
        kernel_panic("Atomic 32-bit initial load failed");

    atomic_store_u32(&counter, 10);

    if (atomic_load_u32(&counter) != 10)
        kernel_panic("Atomic 32-bit store failed");

    if (atomic_fetch_add_u32(&counter, 5) != 10)
        kernel_panic("Atomic 32-bit fetch-add failed");

    if (atomic_load_u32(&counter) != 15)
        kernel_panic("Atomic 32-bit increment failed");

    if (atomic_exchange_u32(&counter, 20) != 15)
        kernel_panic("Atomic 32-bit exchange failed");

    u32 expected32 = 20;

    if (!atomic_compare_exchange_u32(
            &counter,
            &expected32,
            25))
    {
        kernel_panic("Atomic 32-bit compare-exchange failed");
    }

    if (atomic_load_u32(&counter) != 25)
        kernel_panic("Atomic 32-bit compare-exchange result failed");

    expected32 = 20;

    if (atomic_compare_exchange_u32(
            &counter,
            &expected32,
            30))
    {
        kernel_panic("Atomic 32-bit invalid comparison succeeded");
    }

    if (expected32 != 25)
        kernel_panic("Atomic 32-bit expected value update failed");


    /* ========================================================
       64-bit atomic tests
       ======================================================== */

    atomic_u64_t wide_counter =
        ATOMIC_U64_INIT(0x100000000ULL);

    if (atomic_load_u64(&wide_counter) != 0x100000000ULL)
        kernel_panic("Atomic 64-bit initial load failed");

    atomic_store_u64(&wide_counter, 100);

    if (atomic_fetch_add_u64(&wide_counter, 50) != 100)
        kernel_panic("Atomic 64-bit fetch-add failed");

    if (atomic_load_u64(&wide_counter) != 150)
        kernel_panic("Atomic 64-bit increment failed");

    if (atomic_exchange_u64(&wide_counter, 200) != 150)
        kernel_panic("Atomic 64-bit exchange failed");

    u64 expected64 = 200;

    if (!atomic_compare_exchange_u64(
            &wide_counter,
            &expected64,
            250))
    {
        kernel_panic("Atomic 64-bit compare-exchange failed");
    }

    if (atomic_load_u64(&wide_counter) != 250)
        kernel_panic("Atomic 64-bit comparison result failed");

    expected64 = 200;

    if (atomic_compare_exchange_u64(
            &wide_counter,
            &expected64,
            300))
    {
        kernel_panic("Atomic 64-bit invalid comparison succeeded");
    }

    if (expected64 != 250)
        kernel_panic("Atomic 64-bit expected value update failed");

log_info("Atomic operation tests passed");

}
