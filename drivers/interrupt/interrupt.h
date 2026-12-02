#ifndef NETOS_INTERRUPT_H
#define NETOS_INTERRUPT_H

#include "../../include/types.h"

#define INTERRUPT_MAX 1020U

typedef void (*interrupt_handler_t)(u32 interrupt_id);

bool interrupt_register(
    u32 interrupt_id,
    interrupt_handler_t handler
);

bool interrupt_unregister(u32 interrupt_id);

void interrupt_dispatch(u32 interrupt_id);

void interrupt_init(void);

#endif
