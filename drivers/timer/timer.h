#ifndef NETOS_TIMER_H
#define NETOS_TIMER_H

#include "../../include/types.h"

#define TIMER_INTERRUPT_ID 27U

bool timer_init(void);

u64 timer_get_ticks(void);

u64 timer_get_frequency(void);

u64 timer_get_uptime_ms(void);

u64 timer_get_uptime_seconds(void);

void timer_interrupt_handler(u32 interrupt_id);

void timer_debug(void);

#endif
