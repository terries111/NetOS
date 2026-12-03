
#include "../../include/kernel.h"

#include "timer.h"

#include "../interrupt/interrupt.h"

#define TIMER_FREQUENCY_HZ 10U

static volatile u64 timer_ticks;
static u32 timer_interval;

static u64 timer_frequency_hz;
static u64 timer_start_counter;

static inline u64 read_counter_frequency(void)
{
    u64 frequency;

    __asm__ volatile(
        "mrs %0, cntfrq_el0"
        : "=r"(frequency)
    );

    return frequency;
}

static inline u64 read_counter(void)
{
    u64 counter;

    __asm__ volatile(
        "mrs %0, cntvct_el0"
        : "=r"(counter)
    );

    return counter;
}

static inline void write_timer_value(u32 value)
{
    __asm__ volatile(
        "msr cntv_tval_el0, %0"
        :
        : "r"((u64)value)
        : "memory"
    );
}

static inline void write_timer_control(u32 value)
{
    __asm__ volatile(
        "msr cntv_ctl_el0, %0"
        :
        : "r"((u64)value)
        : "memory"
    );
}

bool timer_init(void)
{
    u64 frequency = read_counter_frequency();

    if (!frequency)
        return false;

    timer_interval = frequency / TIMER_FREQUENCY_HZ;

    if (!timer_interval)
        return false;

    timer_frequency_hz = frequency;
    timer_start_counter = read_counter();
    timer_ticks = 0;

    /* Disable the virtual timer during configuration. */

    write_timer_control(0);

    /* Register the timer interrupt handler. */

    if (!interrupt_register(
            TIMER_INTERRUPT_ID,
            timer_interrupt_handler))
    {
        return false;
    }

    /* Schedule the first timer interrupt. */

    write_timer_value(timer_interval);

    /* Enable the virtual timer. */

    write_timer_control(1);

    __asm__ volatile("isb" ::: "memory");

    return true;
}

void timer_interrupt_handler(u32 interrupt_id)
{
    if (interrupt_id != TIMER_INTERRUPT_ID)
        return;

    timer_ticks++;

    /* Schedule the next timer interrupt. */

    write_timer_value(timer_interval);
}

u64 timer_get_ticks(void)
{
    return timer_ticks;
}

u64 timer_get_frequency(void)
{
    return timer_frequency_hz;
}

u64 timer_get_uptime_ms(void)
{
    if (!timer_frequency_hz)
        return 0;

    u64 elapsed = read_counter() - timer_start_counter;

    u64 whole_seconds = elapsed / timer_frequency_hz;
    u64 remaining_ticks = elapsed % timer_frequency_hz;

    return (whole_seconds * 1000) +
           ((remaining_ticks * 1000) / timer_frequency_hz);
}

u64 timer_get_uptime_seconds(void)
{
    if (!timer_frequency_hz)
        return 0;

    u64 elapsed = read_counter() - timer_start_counter;

    return elapsed / timer_frequency_hz;
}

void timer_debug(void)
{
    u64 control;
    u64 remaining;
    u64 frequency;
    u64 counter;
    u64 start;

    __asm__ volatile("mrs %0, cntfrq_el0"
                     : "=r"(frequency));

    __asm__ volatile("mrs %0, cntvct_el0"
                     : "=r"(start));

    /* Wait for 250 milliseconds. */

    while (1)
    {
        __asm__ volatile("mrs %0, cntvct_el0"
                         : "=r"(counter));

        if (counter - start >= frequency / 4)
            break;
    }

    __asm__ volatile("mrs %0, cntv_ctl_el0"
                     : "=r"(control));

    __asm__ volatile("mrs %0, cntv_tval_el0"
                     : "=r"(remaining));

    kprintf("[TIMER DEBUG] Control: 0x%llx\n",
            (unsigned long long)control);

    kprintf("[TIMER DEBUG] Remaining: %lld\n",
            (long long)(i32)remaining);

    kprintf("[TIMER DEBUG] Frequency: %llu Hz\n",
            (unsigned long long)frequency);

    kprintf("[TIMER DEBUG] Counter: %llu\n",
            (unsigned long long)counter);

    kprintf("[TIMER DEBUG] Expired: %s\n",
            (control & 4) ? "YES" : "NO");

    kprintf("[TIMER DEBUG] Masked: %s\n",
            (control & 2) ? "YES" : "NO");

    kprintf("[TIMER DEBUG] Software ticks: %llu\n",
            (unsigned long long)timer_get_ticks());
}
