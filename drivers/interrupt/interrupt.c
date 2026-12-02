#include "interrupt.h"
#include "../../include/kernel.h"

#define INTERRUPT_HANDLER_COUNT INTERRUPT_MAX

static interrupt_handler_t handlers[INTERRUPT_HANDLER_COUNT];

void interrupt_init(void)
{
    for (u32 i = 0; i < INTERRUPT_HANDLER_COUNT; i++)
        handlers[i] = 0;

    log_info("Interrupt dispatcher initialized");
}

bool interrupt_register(
    u32 interrupt_id,
    interrupt_handler_t handler
)
{
    if (interrupt_id >= INTERRUPT_MAX || !handler)
        return false;

    if (handlers[interrupt_id])
        return false;

    handlers[interrupt_id] = handler;

    return true;
}

bool interrupt_unregister(u32 interrupt_id)
{
    if (interrupt_id >= INTERRUPT_MAX)
        return false;

    if (!handlers[interrupt_id])
        return false;

    handlers[interrupt_id] = 0;

    return true;
}

void interrupt_dispatch(u32 interrupt_id)
{
    if (interrupt_id >= INTERRUPT_MAX)
        return;

    interrupt_handler_t handler = handlers[interrupt_id];

    if (handler)
        handler(interrupt_id);
}
