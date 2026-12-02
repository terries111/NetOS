#include "timer.h"

#include "../interrupt/interrupt.h"

#define TIMER_FREQUENCY_HZ 10U

static volatile u64 timer_ticks;
static u32 timer_interval;

static inline u64 read_counter_frequency(void)
{
    u64 frequency;

    __asm__ volatile(
        "mrs %0, cntfrq_el0"
        : "=r"(frequency)
    );

    return frequency;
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
