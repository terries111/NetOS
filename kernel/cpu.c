#include "../include/kernel.h"

u64 cpu_read_mpidr(void)
{
    u64 value;

    __asm__ volatile (
        "mrs %0, mpidr_el1"
        : "=r"(value)
    );

    return value;
}

u64 cpu_read_currentel(void)
{
    u64 value;

    __asm__ volatile (
        "mrs %0, CurrentEL"
        : "=r"(value)
    );

    return value;
}

u64 cpu_read_daif(void)
{
    u64 value;

    __asm__ volatile (
        "mrs %0, daif"
        : "=r"(value)
    );

    return value;
}

u64 cpu_read_counter(void)
{
    u64 value;

    __asm__ volatile (
        "mrs %0, cntpct_el0"
        : "=r"(value)
    );

    return value;
}
